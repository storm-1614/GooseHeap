#include "Arduino.h"
#include "runtime.h"
#include "HardwareSerial.h"

void initVariant() __attribute__((weak));
void initVariant()
{
}
int atexit(void (*)())
{
    return 0;
}

extern "C" void arduino_task_init(void)
{
    initVariant();
    setup();
}

extern "C" void arduino_task_loop(void)
{
    loop();
    if (serialEventRun)
        serialEventRun();
}
