/*
 * Fatal-error handling: the single path for "stop safely".
 *
 * hal_panic() is what failed asserts (and, later, fault handlers such as
 * HardFault_Handler) funnel into. __assert_func replaces newlib's version,
 * which would print via stdio. That override is reliable only because hal
 * is linked whole-archive; see CMakeLists.txt.
 */
#include <assert.h>
#include <stdint.h>

#include "fsl_device_registers.h"
#include "hal.h"

void hal_panic(void)
{
    /* Mask interrupts so nothing (e.g. a stepper ISR) keeps driving hardware
     * once the firmware's invariants are broken. */
    __disable_irq();

    /* TODO: put outputs in a safe state (disable stepper drivers). */

    /* With a debugger attached, stop here. Without one, BKPT would escalate
     * to HardFault, so skip it. */
    if ((CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0U) {
        __BKPT(0);
    }

    /* Flicker the LED rapidly so a panic is visible without a debugger.
     * Interrupts are off, so this times itself with a busy loop. */
    for (;;) {
        hal_led_toggle();
        /* Roughly 0.1 s per toggle at 400-600 MHz: an obvious fast flicker. */
        for (volatile uint32_t i = 0; i < 10000000U; i++) {
        }
    }
}

void __assert_func(const char *file, int line, const char *func, const char *expr)
{
    /* Kept visible to a debugger in r0-r3 at entry; unused for now. */
    (void)file;
    (void)line;
    (void)func;
    (void)expr;

    hal_panic();
}
