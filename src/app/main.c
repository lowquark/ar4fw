#include "hw/hw.h"
#include "hw/led.h"
#include "hw/stepper.h"

#include <FreeRTOS.h>
#include <task.h>

#include <math.h>

static void command_task(void *arg) {
    TickType_t last = xTaskGetTickCount();

    float t = 0.0f;

    for (;;) {
        hw_led_toggle();

        static int scale = 1;
        scale = scale == 1 ? -100 : 1;

        static int rates[HW_STEPPER_COUNT];
        rates[0] = 0;
        rates[1] = 0;
        rates[2] = 0;
        rates[3] = lroundf(1e3f * sinf(t));
        rates[4] = lroundf(1e3f * sinf(t));
        rates[5] = lroundf(1e3f * sinf(t));

        hw_stepper_set_rates(rates);

        xTaskDelayUntil(&last, pdMS_TO_TICKS(25));

        t += 0.025f;
    }
}

void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName) {
    configASSERT(0);
}

int main() {
    hw_init();

    BaseType_t ok = xTaskCreate(command_task, "command", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);

    configASSERT(ok == pdPASS);

    vTaskStartScheduler();

    configASSERT(0);

    for (;;) {
    }
}
