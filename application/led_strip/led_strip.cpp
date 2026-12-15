#include "Arduino.h"
#include "task/task.h"
#include "application/esp_bridge/esp_bridge.h"
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

#define LED_PIN 8
#define NUM_LEDS 60
#define FRAME_MS 33

static Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
static uint16_t hueBase = 0;
static uint32_t lastFrame = 0;

extern "C" void led_strip_init(void)
{
    strip.begin();
    strip.setBrightness(64);
    strip.clear();
    strip.show();
}

extern "C" void led_strip_loop(void)
{
    uint32_t now = millis();
    if (now - lastFrame < FRAME_MS)
    {
        os_sleep(FRAME_MS - (now - lastFrame));
        return;
    }

    lastFrame = now;
    if (esp_bridge_active())
    {
        os_sleep(FRAME_MS);
        return;
    }

    hueBase += 96;

    for (uint16_t i = 0; i < NUM_LEDS; i++)
    {
        uint16_t hue = hueBase + (uint32_t)i * 65536UL / NUM_LEDS;

        uint8_t breath = Adafruit_NeoPixel::sine8((uint8_t)(i * 3 + (hueBase >> 5)));
        uint8_t ripple = Adafruit_NeoPixel::sine8((uint8_t)(i * 11 - (hueBase >> 7)));

        uint8_t value = 140 + (((uint16_t)breath * 70) >> 8) + (((uint16_t)ripple * 45) >> 8);

        uint8_t sat = 230 + (((uint16_t)ripple * 25) >> 8);

        strip.setPixelColor(i, Adafruit_NeoPixel::ColorHSV(hue, sat, value));
    }

    strip.show();
}
