#include "task/task.h"
#include "drivers/gpio/gpio.h"
#include "drivers/uart/uart.h"

void task1_func(void)
{
    uart_puts("task1 running\r\n");

    while (1)
    {
        gpio_write(13, GPIO_HIGH);

        os_sleep(500);
    }
}
void task2_func(void)
{
    uart_puts("task2 running\r\n");

    while (1)
    {
        gpio_write(13, GPIO_LOW);
        os_sleep(1000);
    }
}

