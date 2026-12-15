#ifndef ESP_BRIDGE_H
#define ESP_BRIDGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ESP_BRIDGE_RX_PIN 2
#define ESP_BRIDGE_TX_PIN 3

typedef uint8_t (*EspCommandHandler)(const char *line);

void esp_bridge_init(void);
void esp_bridge_loop(void);
void esp_bridge_set_handler(EspCommandHandler handler);
uint8_t esp_bridge_active(void);
void esp_bridge_mark_activity(void);

#ifdef __cplusplus
}
#endif

#endif
