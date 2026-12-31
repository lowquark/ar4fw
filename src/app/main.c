#include "hw/debug_uart.h"
#include "hw/hw.h"
#include "hw/joint_feedback.h"
#include "hw/led.h"
#include "hw/stepper.h"

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>

#include <inttypes.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#define MAX_MISSED_COMMANDS 2
#define STOP_RAMP_BUFFERS 100

#define PRINT_PERIOD_MS 40

typedef struct {
    int32_t positions[HW_JOINT_FEEDBACK_COUNT];
    bool limit_switch_triggered[HW_JOINT_FEEDBACK_COUNT];
} JointFeedback;

static TaskHandle_t command_task_handle;

static QueueHandle_t rate_command_queue;

static QueueHandle_t joint_feedback_queue;

static volatile bool limit_switch_triggered[HW_JOINT_FEEDBACK_COUNT];

static volatile int32_t joint_positions[HW_JOINT_FEEDBACK_COUNT];

static _Noreturn void panic(void) {
    hw_disable_interrupts();

    // The DMA replays its buffers without the CPU, so it must be stopped explicitly
    hw_stepper_stop();

    for (;;) {
        hw_led_toggle();

        for (volatile uint32_t i = 0; i < 10000000U; i++) {
        }
    }
}

void __assert_func(const char* file, int line, const char* func, const char* expr) {
    (void)file;
    (void)line;
    (void)func;
    (void)expr;

    panic();
}

void HardFault_Handler(void) {
    panic();
}

void* _sbrk(ptrdiff_t increment) {
    (void)increment;

    panic();
}

void hw_stepper_buffer_ready_isr(const hw_stepper_BufferReadyContext* ctx) {
    BaseType_t woken = pdFALSE;

    static int32_t command[HW_STEPPER_COUNT];
    static int32_t missed = 0;
    static int32_t ramp_remaining = STOP_RAMP_BUFFERS;

    if (missed <= MAX_MISSED_COMMANDS) {
        if (xQueueReceiveFromISR(rate_command_queue, command, &woken) == pdTRUE) {
            missed = 0;
        } else {
            ++missed;
        }
    }

    if (missed > MAX_MISSED_COMMANDS && ramp_remaining > 0) {
        --ramp_remaining;
    }

    int32_t rates[HW_STEPPER_COUNT];
    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        rates[i] = (int32_t)((int64_t)command[i] * ramp_remaining / STOP_RAMP_BUFFERS);
    }

    vTaskNotifyGiveFromISR(command_task_handle, &woken);

    hw_stepper_write_pulses(ctx, rates);

    portYIELD_FROM_ISR(woken);
}

void hw_joint_feedback_buffer_ready_isr(const hw_joint_feedback_BufferReadyContext* ctx) {
    BaseType_t woken = pdFALSE;

    static JointFeedback feedback;

    for (size_t i = 0; i < HW_JOINT_FEEDBACK_COUNT; ++i) {
        feedback.positions[i] += ctx->encoder_deltas[i];
        feedback.limit_switch_triggered[i] = ctx->limit_switch_triggered[i];
        limit_switch_triggered[i] = ctx->limit_switch_triggered[i];
        joint_positions[i] = feedback.positions[i];
    }

    xQueueOverwriteFromISR(joint_feedback_queue, &feedback, &woken);

    portYIELD_FROM_ISR(woken);
}

static void command_task(void *arg) {
    float t = 0.0f;
    int32_t rate_command[HW_STEPPER_COUNT] = {};
    JointFeedback feedback;

    int32_t active_joint_idx = 5;

    bool original_limit_switch_state;
    bool original_limit_switch_state_set = false;

    static const int homing_rates[] = {
        300,
        300,
        -300,
        -300,
        300,
        300,
    };

    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        xQueueReceive(joint_feedback_queue, &feedback, portMAX_DELAY);

        if (active_joint_idx >= 0) {
            const bool current_limit_switch_state = feedback.limit_switch_triggered[active_joint_idx];

            if (!original_limit_switch_state_set) {
                original_limit_switch_state = current_limit_switch_state;
                original_limit_switch_state_set = true;
            }

            int32_t home_rate;

            if (current_limit_switch_state == original_limit_switch_state) {
                if (current_limit_switch_state) {
                    home_rate = homing_rates[active_joint_idx];
                } else {
                    home_rate = -homing_rates[active_joint_idx];
                }
            } else {
                home_rate = 0;

                // Homed

                original_limit_switch_state_set = false;
                --active_joint_idx;
            }

            for (size_t joint_idx = 0; joint_idx < HW_STEPPER_COUNT; ++joint_idx) {
                rate_command[joint_idx] = 0;
            }

            if (active_joint_idx >= 0) {
                rate_command[active_joint_idx] = home_rate;
            }
        } else {
            // All done

            for (size_t joint_idx = 0; joint_idx < HW_STEPPER_COUNT; ++joint_idx) {
                rate_command[joint_idx] = 0;
            }
        }

        xQueueOverwrite(rate_command_queue, rate_command);

        // TODO: Use a timer
        t += 0.001024f;
    }
}

static void status_task(void *arg) {
    (void)arg;

    for (;;) {
        for (size_t i = 0; i < HW_JOINT_FEEDBACK_COUNT; ++i) {
            const uint32_t pulse_ms = limit_switch_triggered[i] ? 10 : 5;

            hw_led_set(true);
            vTaskDelay(pdMS_TO_TICKS(pulse_ms));

            hw_led_set(false);
            vTaskDelay(pdMS_TO_TICKS(5));
        }

        vTaskDelay(pdMS_TO_TICKS(15));
    }
}

static void print_task(void *arg) {
    (void)arg;

    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        char line[96];

        const int length = snprintf(line, sizeof(line),
                                    "%" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 " %" PRId32 "\r\n",
                                    joint_positions[0], joint_positions[1], joint_positions[2],
                                    joint_positions[3], joint_positions[4], joint_positions[5]);

        configASSERT(length > 0 && (size_t)length < sizeof(line));

        hw_debug_uart_write(line, (size_t)length);

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(PRINT_PERIOD_MS));
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
    panic();
}

int main() {
    hw_init();

    rate_command_queue = xQueueCreate(1, sizeof(int32_t) * HW_STEPPER_COUNT);

    configASSERT(rate_command_queue != NULL);

    joint_feedback_queue = xQueueCreate(1, sizeof(JointFeedback));

    configASSERT(joint_feedback_queue != NULL);

    BaseType_t ok = xTaskCreate(command_task, "command", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, &command_task_handle);

    configASSERT(ok == pdPASS);

    ok = xTaskCreate(status_task, "status", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);

    configASSERT(ok == pdPASS);

    ok = xTaskCreate(print_task, "print", 2 * configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);

    configASSERT(ok == pdPASS);

    hw_joint_feedback_start();
    hw_stepper_start();

    vTaskStartScheduler();

    configASSERT(0);

    for (;;) {
    }
}
