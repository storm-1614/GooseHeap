#include <Arduino.h>
#include <Wire.h>
#include <SoftwareSerial.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_APDS9960.h>
#include <DFRobotDFPlayerMini.h>
#include "application/esp_bridge/esp_bridge.h"
#include "shell/shell.h"

/* ============ ① 引脚：按你的实际接线核对 ============ */
#define PIN_LED      5
#define PIN_LIGHT    A0
#define PIN_SU_RX    2      // SU-03T TXD
#define PIN_SU_TX    3      // SU-03T RXD
#define PIN_DF_RX    10     // DFPlayer TX
#define PIN_DF_TX    11     // DFPlayer RX（串 1k）
#define LED_COUNT    30
#define BRIGHTNESS   90

// 当前只用 D8 灯带（由 led_strip 任务驱动），关闭 EchoNest 的 D5 灯带输出。
#define ECHO_LED_ENABLED 0

// D2/D3 现在给 ESP8266 交互任务使用，SU-03T 暂时关闭。
#define ECHO_SU_ENABLED 0

#define DARK_WHEN_LOW  0    // 遮光后读数变小时设为 1
#define DARK_TH        450
#define DARK_HYST      70

#if ECHO_SU_ENABLED
SoftwareSerial su(PIN_SU_RX, PIN_SU_TX);
#endif
SoftwareSerial df(PIN_DF_RX, PIN_DF_TX);
#if ECHO_LED_ENABLED
Adafruit_NeoPixel strip(LED_COUNT, PIN_LED, NEO_GRB + NEO_KHZ800);
#endif
DFRobotDFPlayerMini player;
Adafruit_APDS9960 apds;

bool hasPlayer = false, hasGesture = false;
bool userOn = true;      // 用户意愿
bool night = false;      // 光敏判定
bool nightWake = false;  // 黑夜下被语音唤醒过
bool active = false;     // 实际工作状态

uint8_t colorIdx = 0;
const uint32_t COLORS[] = { 0xFFAA46, 0x00C8FF, 0xFF00C8, 0x00FF66, 0x8000FF };
const uint8_t COLOR_N = 5;

uint8_t volume = 20, fade = 0;
bool playing = false, firstPlay = true;
uint32_t tLed = 0, tLight = 0, tGest = 0;

int lightRaw, lightMin = 1023, lightMax;
bool darkWhenLow = DARK_WHEN_LOW;

void printLightLine() {
  Serial.print(F("A0=")); Serial.print(lightRaw);
  Serial.print(F(" min=")); Serial.print(lightMin);
  Serial.print(F(" max=")); Serial.print(lightMax);
  Serial.print(F(" thr=")); Serial.print(DARK_TH);
  Serial.print(F(" darkWhenLow=")); Serial.print(darkWhenLow);
  Serial.print(F(" night=")); Serial.print(night);
  Serial.print(F(" active=")); Serial.print(active);
  Serial.print(F(" playing=")); Serial.print(playing);
  Serial.print(F(" vol=")); Serial.print(volume);
  Serial.print(F(" color=")); Serial.println(colorIdx);
}

void renderLED() {
#if !ECHO_LED_ENABLED
  return;
#else
  if (millis() - tLed < 16) return;
  tLed = millis();
  uint8_t target = active ? BRIGHTNESS : 0;
  if (fade < target)      fade = (target - fade > 4) ? fade + 4 : target;
  else if (fade > target) fade = (fade - target > 4) ? fade - 4 : target;
  strip.setBrightness(fade);
  for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, COLORS[colorIdx]);
  strip.show();
#endif
}

void musicOn() {
  if (!hasPlayer || playing) return;
  if (firstPlay) { player.play(1); firstPlay = false; }
  else player.start();
  playing = true;
}
void musicOff() {
  if (!hasPlayer || !playing) return;
  player.pause();
  playing = false;
}
void setVolume(int v) {
  volume = (uint8_t)constrain(v, 0, 30);
  if (hasPlayer) player.volume(volume);
  Serial.print(F("vol=")); Serial.println(volume);
}

void applyState() {
  bool want = userOn && (!night || nightWake);
  if (want == active) return;          // 没变化不动，别反复打断音乐
  active = want;
  if (active) musicOn();
  else musicOff();
  Serial.println(active ? F("-> ON") : F("-> OFF"));
}

void handleCommand(uint8_t c) {
  switch (c) {
    case 'a': case 0x01: case 0x09: userOn = true; nightWake = true; break;  // 开机/开灯
    case 'b': case 0x02: case 0x0A: userOn = false; break;                   // 关机/关灯
    case 'c': case 0x03: if (hasPlayer) { player.next(); playing = true; } break;
    case 'd': case 0x04:
      if (playing) musicOff();
      else { userOn = true; nightWake = true; musicOn(); }
      break;
    case 'e': case 0x05: setVolume(volume + 2); break;
    case 'f': case 0x06: setVolume(volume - 2); break;
    case 'g': case 0x07: colorIdx = (colorIdx + 1) % COLOR_N; break;
    case 'l': printLightLine(); break;
    case 'r': lightMin = lightMax = lightRaw; printLightLine(); break;
    case 'i':
      darkWhenLow = !darkWhenLow;
      night = nightWake = false;
      printLightLine();
      break;
    case '?':
      Serial.println(F("a:on b:off c:next d:pause/resume e/f:volume g:color"));
      Serial.println(F("l:status r:reset min/max i:invert light Alt+E:exit"));
      return;
    default: return;
  }
  applyState();
  Serial.print(F("cmd 0x")); Serial.println(c, HEX);
}

void updateLight() {
  if (millis() - tLight < 80) return;
  tLight = millis();
  int v = analogRead(PIN_LIGHT);
  lightRaw = v;
  if (v < lightMin) lightMin = v;
  if (v > lightMax) lightMax = v;
  bool darkNow, brightNow;
  if (darkWhenLow) {
    darkNow   = (v < DARK_TH);
    brightNow = (v > DARK_TH + DARK_HYST);
  } else {
    darkNow   = (v > DARK_TH);
    brightNow = (v < DARK_TH - DARK_HYST);
  }
  static uint8_t cnt = 0;
  if (darkNow && !night) {
    if (++cnt >= 3) { night = true; cnt = 0; }
  } else if (brightNow && night) {
    if (++cnt >= 3) { night = false; nightWake = false; cnt = 0; }
  } else cnt = 0;
}

void updateGesture() {
  if (!hasGesture || millis() - tGest < 50) return;
  tGest = millis();
  uint8_t g = apds.readGesture();
  if (g == 0) return;
  if (g == APDS9960_LEFT || g == APDS9960_RIGHT) colorIdx = (colorIdx + 1) % COLOR_N;
  else if (g == APDS9960_UP)   setVolume(volume + 2);
  else if (g == APDS9960_DOWN) setVolume(volume - 2);
}

static uint8_t echo_esp_command(const char *line) {
  if (!line || !line[0] || line[1] != '\0') return 0;
  uint8_t c = (uint8_t)line[0];
  switch (c) {
    case 'a': case 'b': case 'c': case 'd':
    case 'e': case 'f': case 'g':
    case 'l': case 'r': case 'i': case '?':
      handleCommand(c);
      return 1;
    default:
      return 0;
  }
}

void setup() {
  esp_bridge_set_handler(echo_esp_command);
  shell_set_app_handler(echo_esp_command);
#if ECHO_SU_ENABLED
  su.begin(9600);
#endif
  df.begin(9600);
#if ECHO_LED_ENABLED
  strip.begin(); strip.setBrightness(0); strip.clear(); strip.show();
#endif
  Wire.begin();

  hasPlayer = player.begin(df, false, false);
  if (hasPlayer) player.volume(volume);

  if (apds.begin()) {
    apds.enableGesture(true);
    apds.setGestureGain(APDS9960_GGAIN_4);
    hasGesture = true;
  }
  delay(300);
}

void loop() {
#if ECHO_SU_ENABLED
  while (su.available()) handleCommand(su.read());
#endif
  // 每轮只处理一条调试命令，避免连续输入拖住传感器和灯带。
  if (Serial.available()) handleCommand(Serial.read());
  updateLight();
  updateGesture();
  applyState();
  renderLED();

  static uint32_t lastReport;
  if (Serial && millis() - lastReport >= 250) {
    lastReport = millis();
    printLightLine();
  }
  delay(2);
}
