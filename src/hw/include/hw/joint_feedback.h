#pragma once

#include <stdbool.h>
#include <stdint.h>

#define HW_JOINT_FEEDBACK_COUNT 6

typedef struct {
    const uint32_t* samples;
    bool limit_switch_triggered[HW_JOINT_FEEDBACK_COUNT];
} hw_joint_feedback_BufferReadyContext;

void hw_joint_feedback_start(void);

void hw_joint_feedback_buffer_ready_isr(const hw_joint_feedback_BufferReadyContext* ctx);
