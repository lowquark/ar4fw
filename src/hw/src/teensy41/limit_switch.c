#include "hw/limit_switch.h"

#include "fsl_gpio.h"
#include "fsl_iomuxc.h"

#include <assert.h>

// Switch Teensy4.1 Pin      Pad  GPIO Pin
// ------ ------------- -------- ----- ---
//     J1            26 AD_B1_14 GPIO1  30
//     J2            27 AD_B1_15 GPIO1  31
//     J3            38 AD_B1_12 GPIO1  28
//     J4            39 AD_B1_13 GPIO1  29
//     J5            40 AD_B1_04 GPIO1  20
//     J6            41 AD_B1_05 GPIO1  21

// Hysteresis enabled, 22K pull-up, output driver disabled
#define LIMIT_SWITCH_PAD_CONFIG     \
    (IOMUXC_SW_PAD_CTL_PAD_HYS(1) | \
     IOMUXC_SW_PAD_CTL_PAD_PUS(3) | \
     IOMUXC_SW_PAD_CTL_PAD_PUE(1) | \
     IOMUXC_SW_PAD_CTL_PAD_PKE(1))

static GPIO_Type* const limit_switch_gpio = GPIO1;

static const uint32_t limit_switch_pin_bits[HW_LIMIT_SWITCH_COUNT] = {
    1ul << 30,
    1ul << 31,
    1ul << 28,
    1ul << 29,
    1ul << 20,
    1ul << 21,
};

bool hw_limit_switch_is_triggered(size_t index) {
    assert(index < HW_LIMIT_SWITCH_COUNT);

    // Switches are active high
    return (limit_switch_gpio->PSR & limit_switch_pin_bits[index]) != 0;
}

void hw_limit_switch_init(void) {
    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_14_GPIO1_IO30, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_14_GPIO1_IO30, LIMIT_SWITCH_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_15_GPIO1_IO31, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_15_GPIO1_IO31, LIMIT_SWITCH_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_12_GPIO1_IO28, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_12_GPIO1_IO28, LIMIT_SWITCH_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_13_GPIO1_IO29, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_13_GPIO1_IO29, LIMIT_SWITCH_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_04_GPIO1_IO20, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_04_GPIO1_IO20, LIMIT_SWITCH_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_05_GPIO1_IO21, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_05_GPIO1_IO21, LIMIT_SWITCH_PAD_CONFIG);

    for (size_t i = 0; i < HW_LIMIT_SWITCH_COUNT; ++i) {
        limit_switch_gpio->GDIR &= ~limit_switch_pin_bits[i];
    }
}
