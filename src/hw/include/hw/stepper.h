#pragma once

#define HW_STEPPER_COUNT 6

void hw_stepper_set_rate(unsigned int motor_idx, int rate);

void hw_stepper_set_rates(int rates[HW_STEPPER_COUNT]);
