#pragma once

#include <stdint.h>

#define HW_STEPPER_COUNT 6

// Stops all pulses immediately, without a ramp. Safe to call from any context,
// including fault handlers and before hw_init().
void hw_stepper_stop(void);

typedef struct hw_stepper_BufferReadyContext hw_stepper_BufferReadyContext;

void hw_stepper_buffer_ready_isr(const hw_stepper_BufferReadyContext* ctx);

void hw_stepper_write_pulses(const hw_stepper_BufferReadyContext* ctx, int32_t rates[HW_STEPPER_COUNT]);
