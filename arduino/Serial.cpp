/*
  HardwareSerial.cpp - Hardware serial library for Wiring
  Copyright (c) 2006 Nicholas Zambetti.  All right reserved.

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
  
  Modified 23 November 2006 by David A. Mellis
  Modified 28 September 2010 by Mark Sproul
  Modified 14 August 2012 by Alarus
  Modified 3 December 2013 by Matthijs Kooijman
*/

#include "Arduino.h"
#include "HardwareSerial.h"

HardwareSerial Serial;

#ifdef GOOSE_SHELL
#include "console/console.h"
#include "drivers/uart/uart.h"

// 共享串口的波特率和生命周期由系统管理。
void HardwareSerial::begin(unsigned long, uint8_t) {}
void HardwareSerial::end() { flush(); }
void HardwareSerial::flush() { if (console_attached()) uart_flush(); }
HardwareSerial::operator bool() { return console_attached(); }
int HardwareSerial::available() { return console_available(); }
int HardwareSerial::availableForWrite() { return console_attached() ? uart_available_for_write() : 0; }
int HardwareSerial::peek() { return console_peek(); }
int HardwareSerial::read() { return console_read(); }
size_t HardwareSerial::write(uint8_t c)
{
    if (console_attached())
        return console_write(c) ? 1 : 0;
    uart_putc((char)c);
    return 1;
}
#else
HardwareSerial::operator bool() { return true; }
void HardwareSerial::begin(unsigned long baud, uint8_t config)
{
    uart_begin(baud, config);
}

void HardwareSerial::end() { uart_end(); }
void HardwareSerial::flush() { uart_flush(); }
int HardwareSerial::available() { return uart_available(); }
int HardwareSerial::availableForWrite() { return uart_available_for_write(); }
int HardwareSerial::peek() { return uart_peek(); }

int HardwareSerial::read()
{
    char c;
    return uart_try_getc(&c) ? (uint8_t)c : -1;
}

size_t HardwareSerial::write(uint8_t c)
{
    uart_putc(c);
    return 1;
}

#endif

void serialEvent() __attribute__((weak));

void serialEventRun()
{
    if (serialEvent && Serial.available()) serialEvent();
}
