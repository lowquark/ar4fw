#pragma once

#include <stdbool.h>
#include <stdint.h>

#define HW_JOINT_FEEDBACK_COUNT 6

typedef struct {
    int32_t encoder_deltas[HW_JOINT_FEEDBACK_COUNT];
    uint32_t encoder_error_counts[HW_JOINT_FEEDBACK_COUNT];
    bool limit_switch_triggered[HW_JOINT_FEEDBACK_COUNT];
} hw_joint_feedback_BufferReadyContext;

void hw_joint_feedback_start(void);

void hw_joint_feedback_buffer_ready_isr(const hw_joint_feedback_BufferReadyContext* ctx);
