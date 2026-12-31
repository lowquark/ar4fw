#pragma once

#include <stdbool.h>
#include <stdint.h>

void hw_init(void);

uint32_t hw_millis(void);

_Noreturn void hw_panic(void);
