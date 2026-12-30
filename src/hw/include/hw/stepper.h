#pragma once

#include <stdint.h>

#define HW_STEPPER_COUNT 6

typedef struct hw_stepper_FillContext hw_stepper_FillContext;

void hw_stepper_fill_rates_isr(const hw_stepper_FillContext* ctx);

void hw_stepper_fill_rates(const hw_stepper_FillContext* ctx, int32_t rates[HW_STEPPER_COUNT]);
