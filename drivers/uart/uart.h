/* uart.h
 *
 */

#ifndef UART_H
#define UART_H

#include <stdint.h>
#include "include/bool.h"

#include "kernel/mutex.h"

#define UART_RX_SIZE 64
#define UART_TX_SIZE 64

#ifdef __cplusplus
extern "C" {
#endif

void uart_begin(uint32_t baud, uint8_t config);
void uart_end(void);
void uart_flush(void);
void uart_discard_tx(void);
uint8_t uart_available(void);
uint8_t uart_available_for_write(void);
int uart_peek(void);

void uart_init(void);
BOOL uart_try_getc(char *c);
BOOL uart_try_putc(char c);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_u32(uint32_t n);
void uart_put_hex_digit(uint8_t n);
void uart_put_hex16(uint16_t n);

void uart_lock(void);
void uart_unlock(void);

#ifdef __cplusplus
}
#endif
#endif
