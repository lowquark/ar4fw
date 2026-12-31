#pragma once

#include <stdbool.h>
#include <stddef.h>

#define HW_LIMIT_SWITCH_COUNT 6

bool hw_limit_switch_is_triggered(size_t index);
