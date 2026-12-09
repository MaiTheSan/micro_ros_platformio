#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void board_init(bool mirror_received_bytes);
void board_monitor_print(const char *text);
uint32_t board_ms(void);
size_t board_read(uint8_t *data, size_t size, int timeout_ms, uint8_t *error);
size_t board_write(const uint8_t *data, size_t size, uint8_t *error);
