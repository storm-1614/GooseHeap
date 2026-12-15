#include "reboot.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>

__attribute__((noreturn)) void os_reboot(void)
{
    cli();
    wdt_enable(WDTO_15MS);
    while(1)
    {
    }
}
