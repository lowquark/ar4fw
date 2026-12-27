#include "hw/led.h"

#include "fsl_gpio.h"
#include "fsl_iomuxc.h"

#define LED_GPIO GPIO2
#define LED_PIN  3U

void hw_led_init(void) {
    // Use GPIO2 (not GPIO7)
    IOMUXC_GPR->GPR27 &= ~(1UL << LED_PIN);
    // Map this physical GPIO pin to to logical GPIO2
    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_03_GPIO2_IO03, 0U);

    // TODO: Write in terms of defined constants
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_03_GPIO2_IO03, 0x10B0U);

    const gpio_pin_config_t cfg = {
        .direction     = kGPIO_DigitalOutput,
        .outputLogic   = 0U,
        .interruptMode = kGPIO_NoIntmode,
    };

    GPIO_PinInit(LED_GPIO, LED_PIN, &cfg);
}

void hw_led_set(bool on) {
    GPIO_PinWrite(LED_GPIO, LED_PIN, on ? 1U : 0U);
}

void hw_led_toggle(void) {
    GPIO_PortToggle(LED_GPIO, 1UL << LED_PIN);
}
