#include "hw/hw.h"
#include "hw/led.h"
#include "hw/stepper.h"

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>

#include <math.h>
#include <string.h>

static TaskHandle_t command_task_handle;

static QueueHandle_t rate_command_queue;

void hw_stepper_fill_rates_isr(const hw_stepper_FillContext* ctx) {
    BaseType_t woken = pdFALSE;

    static int32_t rates[HW_STEPPER_COUNT];

    xQueueReceiveFromISR(rate_command_queue, rates, &woken);

    vTaskNotifyGiveFromISR(command_task_handle, &woken);

    hw_stepper_fill_rates(ctx, rates);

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
    configASSERT(0);
}

int main() {
    rate_command_queue = xQueueCreate(1, sizeof(int32_t) * HW_STEPPER_COUNT);

    configASSERT(rate_command_queue != NULL);

    hw_init();

    BaseType_t ok = xTaskCreate(command_task, "command", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, &command_task_handle);

    configASSERT(ok == pdPASS);

    vTaskStartScheduler();

    configASSERT(0);

    for (;;) {
    }
}
