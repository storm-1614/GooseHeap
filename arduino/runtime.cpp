#include "Arduino.h"

void initVariant() __attribute__((weak));
void initVariant() {}
int atexit(void (*)()) { return 0; }

// C 内核只需要知道这个任务入口。setup 和 loop 由应用提供。
extern "C" void arduino_task(void)
{
    initVariant();
    setup();
    for (;;) {
        loop();
        if (serialEventRun) serialEventRun();
    }
}
