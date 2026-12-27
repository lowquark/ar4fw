#pragma once

#include <stdbool.h>
#include <stdint.h>

void hw_init(void);

uint32_t hw_millis(void);

void hw_send_message(void);

void hw_delay_ms(uint32_t ms);

_Noreturn void hw_panic(void);
