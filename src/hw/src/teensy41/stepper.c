#include "hw/stepper.h"

#include "fsl_pit.h"
#include "fsl_iomuxc.h"
#include "fsl_gpio.h"

#include <stdatomic.h>

// Driver Pin   Teensy4.1 Pin        Pad     GPIO   Pin
//     J1 PUL               0   AD_B0_03    GPIO1     3
//     J1 DIR               1   AD_B0_02    GPIO1     2
//     J2 PUL               2     EMC_04    GPIO4     4
//     J2 DIR               3     EMC_05    GPIO4     5
//     J3 PUL               4     EMC_06    GPIO4     6
//     J3 DIR               5     EMC_08    GPIO4     8
//     J4 PUL               6      B0_10    GPIO2    10
//     J4 DIR               7      B1_01    GPIO2    17
//     J5 PUL               8      B1_00    GPIO2    16
//     J5 DIR               9      B0_11    GPIO2    11
//     J6 PUL              10      B0_00    GPIO2     0
//     J6 DIR              11      B0_02    GPIO2     2

#define UPDATE_RATE_HZ 100000

static volatile atomic_uint stepper_pulse_reload[HW_STEPPER_COUNT] = {2, 3, 4, 5, 6, 7};
static volatile atomic_uint stepper_directions;
static uint32_t stepper_pulse_counter[HW_STEPPER_COUNT];

static GPIO_Type* const stepper_gpio[HW_STEPPER_COUNT] = {
    GPIO6,
    GPIO9,
    GPIO9,
    GPIO7,
    GPIO7,
    GPIO7,
};

static const uint32_t stepper_pul_pin[HW_STEPPER_COUNT] = {
    1ul << 3,
    1ul << 4,
    1ul << 6,
    1ul << 10,
    1ul << 16,
    1ul << 0,
};

static const uint32_t stepper_dir_pin[HW_STEPPER_COUNT] = {
    1ul << 2,
    1ul << 5,
    1ul << 8,
    1ul << 17,
    1ul << 11,
    1ul << 2,
};

void PIT_IRQHandler(void) {
    PIT_ClearStatusFlags(PIT, kPIT_Chnl_0, kPIT_TimerFlag);

    uint32_t reload_values[HW_STEPPER_COUNT];
    uint32_t directions;

    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        reload_values[i] = atomic_load(stepper_pulse_reload + i);
    }
    directions = atomic_load(&stepper_directions);

    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        GPIO_Type* const gpio = stepper_gpio[i];

        if (stepper_pulse_counter[i] >= 1) {
            if (directions & (1lu << i)) {
                gpio->DR_SET = stepper_dir_pin[i];
            } else {
                gpio->DR_CLEAR = stepper_dir_pin[i];
            }
        }

        if (stepper_pulse_counter[i] == 0) {
            stepper_pulse_counter[i] = reload_values[i];
            gpio->DR_SET = stepper_pul_pin[i];
        } else {
            gpio->DR_CLEAR = stepper_pul_pin[i];
        }
    }

    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        --stepper_pulse_counter[i];
    }
}

void hw_stepper_init(void) {
    NVIC_EnableIRQ(PIT_IRQn);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_03_GPIO1_IO03, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_03_GPIO1_IO03, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_02_GPIO1_IO02, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_02_GPIO1_IO02, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_EMC_04_GPIO4_IO04, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_EMC_04_GPIO4_IO04, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_EMC_05_GPIO4_IO05, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_EMC_05_GPIO4_IO05, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_EMC_06_GPIO4_IO06, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_EMC_06_GPIO4_IO06, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_EMC_08_GPIO4_IO08, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_EMC_08_GPIO4_IO08, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_10_GPIO2_IO10, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_10_GPIO2_IO10, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_01_GPIO2_IO17, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_01_GPIO2_IO17, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_00_GPIO2_IO16, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_00_GPIO2_IO16, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_11_GPIO2_IO11, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_11_GPIO2_IO11, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_00_GPIO2_IO00, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_00_GPIO2_IO00, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_02_GPIO2_IO02, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_02_GPIO2_IO02, 0x10B0U);

    // Use GPIO6 for nominally GPIO1 pins
    IOMUXC_GPR->GPR26 |= stepper_pul_pin[0] | stepper_dir_pin[0];
    // Use GPIO7 for nominally GPIO2 pins
    IOMUXC_GPR->GPR27 |= stepper_pul_pin[3] | stepper_dir_pin[3] | stepper_pul_pin[4] | stepper_dir_pin[4] | stepper_pul_pin[5] | stepper_dir_pin[5];
    // Use GPIO9 for nominally GPIO4 pins
    IOMUXC_GPR->GPR29 |= stepper_pul_pin[1] | stepper_dir_pin[1] | stepper_pul_pin[2] | stepper_dir_pin[2];

    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        stepper_gpio[i]->DR_CLEAR = stepper_pul_pin[i];
        stepper_gpio[i]->DR_CLEAR = stepper_dir_pin[i];
        stepper_gpio[i]->GDIR |= stepper_pul_pin[i];
        stepper_gpio[i]->GDIR |= stepper_dir_pin[i];
    }

    pit_config_t cfg;
    PIT_GetDefaultConfig(&cfg);
    PIT_Init(PIT, &cfg);

    PIT_SetTimerPeriod(PIT, kPIT_Chnl_0, CLOCK_GetPerClkFreq()/UPDATE_RATE_HZ);
    PIT_EnableInterrupts(PIT, kPIT_Chnl_0, kPIT_TimerInterruptEnable);
    PIT_StartTimer(PIT, kPIT_Chnl_0);
}

void hw_stepper_set_rate(unsigned int motor_idx, int rate) {
    const unsigned int motor_bit_mask = 1lu << motor_idx;

    if (rate > 0) {
        const unsigned int reload = UPDATE_RATE_HZ / ((unsigned int)rate);
        atomic_store(stepper_pulse_reload + motor_idx, reload);
        atomic_store(&stepper_directions, atomic_load(&stepper_directions) | motor_bit_mask);
    } else {
        const unsigned int reload = UPDATE_RATE_HZ / ((unsigned int)(-rate));
        atomic_store(stepper_pulse_reload + motor_idx, reload);
        atomic_store(&stepper_directions, atomic_load(&stepper_directions) & ~motor_bit_mask);
    }
}
