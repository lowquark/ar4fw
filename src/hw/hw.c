#include "hw.h"

#include "fsl_clock.h"
#include "fsl_gpio.h"
#include "fsl_iomuxc.h"

/* Teensy 4.1 pin 13 (on-board LED): pad GPIO_B0_03, GPIO2 bit 3. */
#define LED_GPIO GPIO2
#define LED_PIN  3U

static volatile uint32_t s_millis;

/* 1 ms tick. A strong definition, replacing the startup file's weak default;
 * this only works because hw is linked whole-archive (see CMakeLists.txt). */
void SysTick_Handler(void);
void SysTick_Handler(void)
{
    s_millis++;
}

static void led_init(void)
{
    CLOCK_EnableClock(kCLOCK_Iomuxc);    /* pad mux/config registers */
    CLOCK_EnableClock(kCLOCK_IomuxcGpr); /* GPR27 below */
    CLOCK_EnableClock(kCLOCK_Gpio2);

    /* Each GPIO2 bit can be routed to either GPIO2 or the fast GPIO7 alias.
     * Use plain GPIO2 for the LED regardless of what ran before. */
    IOMUXC_GPR->GPR27 &= ~(1UL << LED_PIN);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_03_GPIO2_IO03, 0U);
    /* Keeper enabled, medium speed (100 MHz), drive strength R0/6, slow slew. */
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_03_GPIO2_IO03, 0x10B0U);

    const gpio_pin_config_t out = {
        .direction     = kGPIO_DigitalOutput,
        .outputLogic   = 0U,
        .interruptMode = kGPIO_NoIntmode,
    };
    GPIO_PinInit(LED_GPIO, LED_PIN, &out);
}

void hw_init(void)
{
    led_init();
    hw_led_set(true);

    CLOCK_SetMode(kCLOCK_ModeRun);

    SystemCoreClockUpdate();

    uint32_t clock_freq = SystemCoreClock;

    for (int i = 31; i >= 0; --i) {
      if (i == 7 || i == 15 || i == 23) {
        for (volatile uint32_t j = 0; j < 600000U; j++) {
        }
      }

      if (clock_freq & (1u << i)) {
        hw_led_set(true);
        for (volatile uint32_t j = 0; j < 300000U; j++) {
        }
        hw_led_set(false);
      } else {
        hw_led_set(true);
        for (volatile uint32_t j = 0; j < 600000U; j++) {
        }
        hw_led_set(false);
      }

      for (volatile uint32_t j = 0; j < 600000U; j++) {
      }
    }

    if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
        hw_panic();
    }
}

void hw_led_set(bool on)
{
    GPIO_PinWrite(LED_GPIO, LED_PIN, on ? 1U : 0U);
}

void hw_led_toggle(void)
{
    GPIO_PortToggle(LED_GPIO, 1UL << LED_PIN);
}

uint32_t hw_millis(void)
{
    return s_millis;
}

void hw_delay_ms(uint32_t ms)
{
    const uint32_t start = s_millis;

    /* Sleep between ticks. Relies on hw_init() having put the CCM in RUN
     * mode; otherwise WFI would never return. */
    while ((s_millis - start) < ms) {
        __WFI();
    }
}
