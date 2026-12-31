#include "hw/hw.h"
#include "hw/led.h"
#include "hw/stepper.h"

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>

#include <math.h>
#include <string.h>

// Consecutive buffers without a new command for which the last rates are held
#define MAX_MISSED_COMMANDS 2

// Buffers over which to ramp to a stop once commands are lost
#define STOP_RAMP_BUFFERS 100

static TaskHandle_t command_task_handle;

static QueueHandle_t rate_command_queue;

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

void hw_stepper_buffer_ready_isr(const hw_stepper_BufferReadyContext* ctx) {
    BaseType_t woken = pdFALSE;

    static int32_t command[HW_STEPPER_COUNT];
    static int32_t missed = 0;
    static int32_t ramp_remaining = STOP_RAMP_BUFFERS;

    // Once the stop ramp begins, ignore new commands until reset: jumping back
    // to full rate could lose steps, and motion shouldn't resume by itself.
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

    // Scale all joints together so that they stop at the same time
    int32_t rates[HW_STEPPER_COUNT];
    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        rates[i] = (int32_t)((int64_t)command[i] * ramp_remaining / STOP_RAMP_BUFFERS);
    }

    vTaskNotifyGiveFromISR(command_task_handle, &woken);

    hw_stepper_write_pulses(ctx, rates);

    portYIELD_FROM_ISR(woken);
}

static void command_task(void *arg) {
    TickType_t last = xTaskGetTickCount();

    float t = 0.0f;
    int rate_command[HW_STEPPER_COUNT];

    for (;;) {
        hw_led_toggle();

        rate_command[0] = 0;
        rate_command[1] = 0;
        rate_command[2] = 0;
        rate_command[3] = lroundf(1e3f * sinf(t));
        rate_command[4] = lroundf(1e3f * sinf(t));
        rate_command[5] = lroundf(1e3f * sinf(t));

        xQueueOverwrite(rate_command_queue, rate_command);

        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        // TODO: Use a timer
        t += 0.001024f;
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *name) {
    panic();
}

int main() {
    hw_init();

    rate_command_queue = xQueueCreate(1, sizeof(int32_t) * HW_STEPPER_COUNT);

    configASSERT(rate_command_queue != NULL);

    BaseType_t ok = xTaskCreate(command_task, "command", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, &command_task_handle);

    configASSERT(ok == pdPASS);

    hw_stepper_start();

    vTaskStartScheduler();

    configASSERT(0);

    for (;;) {
    }
}
