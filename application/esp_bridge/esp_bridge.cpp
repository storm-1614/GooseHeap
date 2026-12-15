#include "esp_bridge.h"
#include "drivers/soft_uart/soft_uart.h"
#include "task/task.h"
#include "timer/timer.h"
#include "shell/shell.h"

#define ESP_LINE_MAX 15
#define ESP_ACTIVE_MS 2000

static SoftUart esp(ESP_BRIDGE_RX_PIN, ESP_BRIDGE_TX_PIN);
static EspCommandHandler command_handler = 0;
static char line_buffer[ESP_LINE_MAX + 1];
static uint8_t line_length = 0;
static volatile uint8_t seen_activity = 0;
static volatile uint32_t last_activity_ms = 0;
static uint32_t last_rx_ms = 0;

static void esp_write_byte(uint8_t c)
{
    esp.write(c);
}

static void esp_reply(const char *text)
{
    while (*text)
        esp_write_byte((uint8_t)*text++);
}

static void esp_process_line(void)
{
    line_buffer[line_length] = '\0';
    if (line_length == 0)
        return;

    uint8_t ok = command_handler ? command_handler(line_buffer) : 0;
    if (!ok)
        ok = shell_execute_remote(line_buffer, esp_write_byte);
    line_length = 0;
    esp_reply(ok ? "OK\n" : "ERR\n");
}

extern "C" void esp_bridge_set_handler(EspCommandHandler handler)
{
    command_handler = handler;
}

extern "C" uint8_t esp_bridge_active(void)
{
    if (!seen_activity)
        return 0;
    return (uint32_t)(timer_millis() - last_activity_ms) < ESP_ACTIVE_MS;
}

extern "C" void esp_bridge_mark_activity(void)
{
    seen_activity = 1;
    last_activity_ms = timer_millis();
}

extern "C" void esp_bridge_init(void)
{
    esp.begin(4800);
    line_length = 0;
    line_buffer[0] = '\0';
    seen_activity = 0;
    last_activity_ms = 0;
    last_rx_ms = 0;
}

extern "C" void esp_bridge_loop(void)
{
    uint8_t got = 0;
    while (esp.available())
    {
        int c = esp.read();
        if (c < 0)
            break;
        got = 1;

        if (c == '\r')
            continue;

        if (c == '\n')
        {
            esp_process_line();
            continue;
        }

        if (line_length < ESP_LINE_MAX)
        {
            line_buffer[line_length++] = (char)c;
        }
        else
        {
            line_length = 0;
            esp_reply("ERR\n");
        }
    }

    uint32_t now = timer_millis();
    if (got)
    {
        seen_activity = 1;
        last_activity_ms = now;
        last_rx_ms = now;
    }
    else if (line_length > 0 && (uint32_t)(now - last_rx_ms) > 50)
    {
        line_length = 0;
    }

    os_sleep(2);
}
