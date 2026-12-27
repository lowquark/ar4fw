#include "hw/led.h"

#include "fsl_device_registers.h"

#include <assert.h>
#include <stdint.h>

_Noreturn void hw_panic(void) {
    __disable_irq();

    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0U) {
        __BKPT(0);
    }

    for (;;) {
        hw_led_toggle();

        for (volatile uint32_t i = 0; i < 10000000U; i++) {
        }
    }
}

void __assert_func(const char *file, int line, const char *func, const char *expr) {
    (void)file;
    (void)line;
    (void)func;
    (void)expr;

    hw_panic();
}
