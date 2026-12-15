/* GooseHeap Shell
 * 基于 UART 的 Arduino Shell
 *
 * Author: storm1614.top
 * Date: 2026-10-05
 */

#include <avr/interrupt.h>
#include <avr/io.h>
#include <stdint.h>
#include <string.h>
#include <util/atomic.h>

#include "../task/task.h"
#include "../timer/timer.h"
#include "drivers/gpio/gpio.h"
#include "drivers/uart/uart.h"
#include "../kernel/reboot.h"
#include "shell.h"
#include <avr/pgmspace.h>
#ifdef GOOSE_SHELL
#include "console/console.h"
#endif

#define CMD_SIZE 32
#define MAX_ARG_SIZE 8

char cmd_buffer[CMD_SIZE];
uint8_t cmd_index = 0;

// 提示字符串放在 Flash，给其他任务留出 SRAM。
static void shell_print_flash(PGM_P text)
{
    char c;
    while ((c = pgm_read_byte(text++)))
        uart_putc(c);
}
#define shell_print(text) shell_print_flash(PSTR(text))

/* ps 用定宽字段
 */
#define PS_NAME_W 10
#define PS_STATE_W 11
#define PS_REMAIN_W 8

static void shell_pad_to(uint8_t used, uint8_t width)
{
    while (used < width)
    {
        uart_putc(' ');
        used++;
    }
}

/* 左对齐打印 RAM 字符串并补空格；超宽时至少留一个分隔空格。 */
static void shell_print_ram_field(const char *s, uint8_t width)
{
    uint8_t used = 0;
    while (*s)
    {
        uart_putc(*s++);
        used++;
    }
    if (used >= width)
        uart_putc(' ');
    else
        shell_pad_to(used, width);
}

/* 同上，但字符串在 Flash。 */
static void shell_print_flash_field(PGM_P s, uint8_t width)
{
    uint8_t used = 0;
    char c;
    while ((c = pgm_read_byte(s++)))
    {
        uart_putc(c);
        used++;
    }
    if (used >= width)
        uart_putc(' ');
    else
        shell_pad_to(used, width);
}

/* 左对齐打印无符号整数并补空格。 */
static void shell_print_u32_field(uint32_t n, uint8_t width)
{
    uint8_t used = 1;
    uint32_t v = n;
    while (v >= 10)
    {
        v /= 10;
        used++;
    }
    uart_put_u32(n);
    if (used >= width)
        uart_putc(' ');
    else
        shell_pad_to(used, width);
}

void shell_init()
{
    shell_print("Shell initing...\r\n");
    shell_print("GooseHeap Shell\r\n");
    shell_print("> ");
}

void cmd_help(void)
{
    shell_print("commands:\r\n");
    shell_print("help\r\n");
    shell_print("led on\r\n");
    shell_print("led off\r\n");
    shell_print("tick\r\n");
    shell_print("uptime\r\n");
    shell_print("sp\r\n");
    shell_print("stack\r\n");
    shell_print("ps\r\n");
    shell_print("reboot\r\n");
#ifdef GOOSE_SHELL
    shell_print("ent  (" APP_NAME ", Alt+E to exit)\r\n");
#endif
}

void cmd_led(uint8_t argc, char **argv)
{
    if (argc != 1)
    {
        shell_print("usage: led <on|off>\r\n");
        return;
    }

    if (strcmp(argv[0], "on") == 0)
    {
        gpio_write(13, GPIO_HIGH);
        shell_print("LED ON\r\n");
    }
    else if (strcmp(argv[0], "off") == 0)
    {
        gpio_write(13, GPIO_LOW);
        shell_print("LED OFF\r\n");
    }
    else
    {
        shell_print("unknown command\r\n");
        shell_print("usage: led <on|off>\r\n");
    }
}

void cmd_tick(void)
{
    uint32_t snapshot = timer_millis();
    shell_print("tick = ");
    uart_put_u32(snapshot);
    shell_print("\r\n");
}

void cmd_uptime(void)
{
    uint32_t snapshot = timer_millis();
    shell_print("uptime = ");
    uart_put_u32(snapshot);
    shell_print(" ms\r\n");
}

void cmd_sp(void)
{
    uint16_t sp = SP;

    shell_print("SP = ");
    uart_put_hex16(sp);
    shell_print("\r\n");
}

__attribute__((noinline)) void bar(void)
{
    uint16_t sp = SP;

    shell_print("bar:   ");
    uart_put_hex16(sp);
    shell_print("\r\n");
}

__attribute__((noinline)) void foo(void)
{
    uint16_t sp = SP;

    shell_print("foo:   ");
    uart_put_hex16(sp);
    shell_print("\r\n");

    bar();

    shell_print("bar returned\r\n");
}

void cmd_stack(void)
{
    uint16_t sp = SP;

    shell_print("cmd:  ");
    uart_put_hex16(sp);
    shell_print("\r\n");

    foo();

    shell_print("foo returned\r\n");
}

void cmd_ps(void)
{
    uart_lock();
    shell_print_flash_field(PSTR("NAME"), PS_NAME_W);
    shell_print_flash_field(PSTR("STATE"), PS_STATE_W);
    shell_print_flash_field(PSTR("REMAIN"), PS_REMAIN_W);
    shell_print("SP\r\n");
    for (uint8_t i = 0; i < MAX_TASK; i++)
    {
        Task snapshot;
        BOOL running;
        uint32_t remaining;
        if (task_get_snapshot(i, &snapshot, &running, &remaining) == FALSE)
        {
            break;
        }

        shell_print_ram_field(snapshot.name, PS_NAME_W);
        if (running)
        {
            shell_print_flash_field(PSTR("RUNNING"), PS_STATE_W);
        }
        else if (snapshot.state == TASK_READY)
        {
            shell_print_flash_field(PSTR("READY"), PS_STATE_W);
        }
        else if (snapshot.state == TASK_SLEEPING)
        {
            shell_print_flash_field(PSTR("SLEEPING"), PS_STATE_W);
        }
        else if (snapshot.state == TASK_WAITING)
        {
            shell_print_flash_field(PSTR("WAITING"), PS_STATE_W);
        }
        else
        {
            shell_print_flash_field(PSTR("FAIL"), PS_STATE_W);
        }
        shell_print_u32_field(remaining, PS_REMAIN_W);
        uart_put_hex16(snapshot.sp);
        shell_print("\r\n");
    }
    uart_unlock();
}

void cmd_reboot(void)
{
    os_reboot();
}

int parse_args(char *line, char **argv, int max_args)
{
    int count = 0;
    char *p = line;

    while (*p && count < max_args - 1)
    {
        // 跳过空格
        while (*p == ' ')
        {
            p++;
        }

        if (*p == '\0')
            break;

        // 参数
        argv[count++] = p;

        // 遍历参数到末尾
        while (*p != ' ' && *p != '\0')
        {
            p++;
        }

        // 切断
        if (*p == ' ')
        {
            *p = '\0';
            p++;
        }
    }

    argv[count] = NULL;

    return count;
}

// 解析命令并执行
void shell_execute(char *cmd)
{
    char *arg[MAX_ARG_SIZE];
    uint8_t argc = parse_args(cmd, arg, MAX_ARG_SIZE);

    if (argc == 0)
    {
        return;
    }

    if (strcmp(arg[0], "help") == 0)
    {
        cmd_help();
    }
#ifdef GOOSE_SHELL
    else if (strcmp(arg[0], "ent") == 0)
    {
        shell_print("[" APP_NAME "] Alt+E to exit\r\n");
        console_enter();
    }
#endif
    else if (strcmp(arg[0], "led") == 0)
    {
        cmd_led(argc - 1, arg + 1);
    }
    else if (strcmp(arg[0], "tick") == 0)
    {
        cmd_tick();
    }
    else if (strcmp(arg[0], "uptime") == 0)
    {
        cmd_uptime();
    }
    else if (strcmp(arg[0], "sp") == 0)
    {
        cmd_sp();
    }
    else if (strcmp(arg[0], "stack") == 0)
    {
        cmd_stack();
    }
    else if (strcmp(arg[0], "ps") == 0)
    {
        cmd_ps();
    }
    else if (strcmp(arg[0], "reboot") == 0)
    {
        cmd_reboot();
    }
    else
    {
        shell_print("unknown command\r\n");
    }
}

// 处理输入
void shell_input(char c)
{
    if (c == '\b' || c == 0x7F)
    {
        if (cmd_index > 0)
        {
            cmd_index--;
            shell_print("\b \b");
        }
    }
    else if (c == '\r' || (c == '\n' && cmd_index))
    {
        cmd_buffer[cmd_index] = '\0';

        shell_print("\r\n");
        shell_execute(cmd_buffer);

        cmd_index = 0;
#ifdef GOOSE_SHELL
        if (console_attached())
            return;
#endif
        shell_print("> ");
    }
    else if (c == '\n')
    {
    }
    else
    {
        if (cmd_index < CMD_SIZE - 1)
        {
            cmd_buffer[cmd_index] = c;
            cmd_index++;
            uart_putc(c);
        }
    }
}

void shell_task_func(void)
{
    while (1)
    {
        char c;

        if (uart_try_getc(&c))
        {
#ifdef GOOSE_SHELL
            if (console_attached())
            {
                if (!console_route(c))
                    shell_print("\r\n> ");
                continue;
            }
#endif
            shell_input(c);
        }
        else
            os_sleep(2);
    }
}
