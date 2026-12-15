# 🪿 GooseHeap OS

GooseHeap(鹅堆) OS 一个运行在 Arduino UNO (ATmega328P ) 上的抢占式调度最简 RTOS。  
使用裸机 C + avr-libc 开发。  

> 最开始：  
> 在 Arduino UNO(ATmega328P) 拿裸机 C 语言在 avr-libc 的基础上，基于 UART 做了个串口 Shell。  
> 未来可能慢慢做成类似 FreeRTOS 那样的吧，最大憧憬。  

慢慢有了 RTOS 雏形。初步实现抢占式调度。  
## 🛠️ 开发环境
我是用的 ArchLinux，其他发行版我让 chatGPT 写的……  

ArchLinux:  
```
sudo pacman -S avr-gcc avr-libc avrdude make picocom
```

Debian / Ubuntu:  
```
sudo apt update
sudo apt install gcc-avr avr-libc binutils-avr avrdude make
```

Windows 下感觉很麻烦，没探索。  

## ✅ 已完成
- AVR 裸机 C 开发
    * 不依赖 Arduino Framework
    * 直接通过 avr-libc 写寄存器操作硬件
    * 实现 GPIO 初始化控制
- UART 驱动
    * 9600 baud, 8N1
    * 基于 USART_RX 和 USART_UDRE 中断的收发
    * RX/TX 环形缓冲区
- 系统定时器
    * 使用 Timer1
    * 每 1 ms 产生一次定时器中断
    * 维护 32 位全局系统 tick
- UART 交互式 Shell
    * 支持基于行的命令输入与回显
    * 支持命令参数解析
    * 打印 SP 寄存器
    * 函数调用栈实验
- 任务切换
    * 独立任务栈
    * 初始化、保存、恢复 CPU context
    * 最简的 `os_start_first`, `os_yield()`  
    * ~~三任务协作式时间片轮转调度(已废弃)~~
    * 可用的抢占式调度
    * os_sleep
    * 实现 ps 指令，查看所有任务状态
    * 任务 init, loop 钩子
    * trapoline 实现 Task 生命周期部分

- Arduino API
    - 运行入口
        - `init` `initVariant` `setup` `loop` `yield` `serialEvent`
    - 数字 IO
        - `pinMode` `digitalWrite` `digitalRead`
    - 模拟 IO
        - `analogRead` `analogWrite` `analogReference`
    - 时间
        - `millis` `micros` `delay` `delayMicroseconds`
        - `clockCyclesPerMicrosecond` `clockCyclesToMicroseconds` `microsecondsToClockCycles`
    - 中断
        - `interrupts` `noInterrupts` `attachInterrupt` `detachInterrupt` `digitalPinToInterrupt`
    - 脉宽、移位与音调
        - `pulseIn` `pulseInLong` `shiftIn` `shiftOut` `tone` `noTone`
    - 引脚映射
        - `analogInputToDigitalPin` `analogInPinToBit` `digitalPinHasPWM`
        - `digitalPinToPort` `digitalPinToBitMask` `digitalPinToTimer`
        - `digitalPinToPCICR` `digitalPinToPCICRbit` `digitalPinToPCMSK` `digitalPinToPCMSKbit`
        - `portInputRegister` `portOutputRegister` `portModeRegister`
    - 数学与随机数
        - `abs` `min` `max` `constrain` `map` `round` `sq` `radians` `degrees`
        - `random` `randomSeed`
    - 位与字节
        - `bit` `bitRead` `bitWrite` `bitSet` `bitClear` `bitToggle`
        - `lowByte` `highByte` `word` `makeWord`
    - 字符
        - `isAlpha` `isAlphaNumeric` `isAscii` `isDigit` `isHexadecimalDigit`
        - `isControl` `isGraph` `isPrintable` `isPunct` `isSpace` `isWhitespace`
        - `isLowerCase` `isUpperCase` `toLowerCase` `toUpperCase` `toAscii`
    - String
        - `String` `F` `reserve` `length` `begin` `end` `concat`
        - `compareTo` `equals` `equalsIgnoreCase` `startsWith` `endsWith`
        - `charAt` `setCharAt` `indexOf` `lastIndexOf` `substring`
        - `replace` `remove` `trim` `toLowerCase` `toUpperCase`
        - `getBytes` `toCharArray` `c_str` `toInt` `toFloat` `toDouble`
    - Serial
        - `begin` `end` `available` `availableForWrite` `peek` `read` `write` `flush`
        - `print` `println` `getWriteError` `clearWriteError`
        - `setTimeout` `getTimeout` `find` `findUntil` `parseInt` `parseFloat`
        - `readBytes` `readBytesUntil` `readString` `readStringUntil`
    - IPAddress
        - `IPAddress` `fromString` `printTo`
    - Wire
        - `begin` `beginTransmission` `write` `endTransmission` `requestFrom` `available` `read`
    - SoftwareSerial
        - `SoftwareSerial` `begin` `ready` `available` `read` `write`
    - Adafruit_NeoPixel
        - `Adafruit_NeoPixel` `begin` `clear` `setBrightness` `setPixelColor` `show`
    - Adafruit_APDS9960
        - `begin` `enableGesture` `setGestureGain` `readGesture`
    - DFRobotDFPlayerMini
        - `begin` `volume` `play` `start` `pause` `next`

