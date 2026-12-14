#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 7 位地址，stop 为 false 时保留总线以便下一次操作发出重复 START。
void i2c_init(void);
// 成功返回 0，地址或数据无应答返回 2 或 3，其他总线错误返回 4。
uint8_t i2c_write(uint8_t address, const uint8_t *data, uint8_t count, bool stop);
// 返回实际读到的字节数。
uint8_t i2c_read(uint8_t address, uint8_t *data, uint8_t count, bool stop);

#ifdef __cplusplus
}
#endif
