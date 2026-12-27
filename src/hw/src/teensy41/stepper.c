#include "hw/stepper.h"
#include "hw/led.h"

#include "fsl_pit.h"

void PIT_IRQHandler(void) {
    PIT_ClearStatusFlags(PIT, kPIT_Chnl_0, kPIT_TimerFlag);

    hw_led_toggle();
}

void hw_stepper_init(void) {
    EnableIRQ(PIT_IRQn);

    pit_config_t cfg;
    PIT_GetDefaultConfig(&cfg);
    PIT_Init(PIT, &cfg);

    PIT_SetTimerPeriod(PIT, kPIT_Chnl_0, CLOCK_GetPerClkFreq()/200000);
    PIT_EnableInterrupts(PIT, kPIT_Chnl_0, kPIT_TimerInterruptEnable);
    PIT_StartTimer(PIT, kPIT_Chnl_0);
}

void hw_stepper_set_rate(unsigned int motor_idx, int rate) {
}
