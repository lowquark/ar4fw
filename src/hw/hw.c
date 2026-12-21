#include "hw.h"

#include "fsl_clock.h"
#include "fsl_gpio.h"
#include "fsl_iomuxc.h"
#include "fsl_lpuart.h"

#define LED_GPIO GPIO2
#define LED_PIN  3U

static volatile uint32_t s_millis;

static void dump_word(uint32_t word) {
    for (int i = 31; i >= 0; --i) {
      if (word & (1u << i)) {
        hw_led_set(true);
        for (volatile uint32_t j = 0; j < 30000U; j++) {
        }
        hw_led_set(false);
      } else {
        hw_led_set(true);
        for (volatile uint32_t j = 0; j < 60000U; j++) {
        }
        hw_led_set(false);
      }

      for (volatile uint32_t j = 0; j < 60000U; j++) {
      }

      if (i == 24 || i == 16 || i == 8 || i == 0) {
        for (volatile uint32_t j = 0; j < 60000U; j++) {
        }
      }
    }
}

void SysTick_Handler(void);
void SysTick_Handler(void) {
    s_millis++;
}

static void init_clocks(void) {
    CLOCK_InitExternalClk(false);
    CLOCK_SetXtalFreq(24000000);
    CLOCK_SetRtcXtalFreq(32768);

    CLOCK_SetMux(kCLOCK_PrePeriphMux, 0);

    CLOCK_SetMode(kCLOCK_ModeRun);

    CLOCK_EnableClock(kCLOCK_Iomuxc);
    CLOCK_EnableClock(kCLOCK_IomuxcGpr);
    CLOCK_EnableClock(kCLOCK_Gpio2);
    CLOCK_EnableClock(kCLOCK_Lpuart6);

    SystemCoreClockUpdate();
}

static void init_led(void) {
    // Use GPIO2 (not GPIO7)
    IOMUXC_GPR->GPR27 &= ~(1UL << LED_PIN);
    // Map this GPIO pin to to GPIO2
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

static void init_uart(void) {
    // Alternate function
    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_02_LPUART6_TX, 0U);
    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_03_LPUART6_RX, 0U);

    // TODO: Write in terms of defined constants
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_02_LPUART6_TX, 0x10B0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_03_LPUART6_RX, 0x10B0U);

    lpuart_config_t cfg;
    LPUART_GetDefaultConfig(&cfg);
    cfg.enableTx = true;
    cfg.enableRx = true;

    uint32_t src_clock_freq = CLOCK_GetClockRootFreq(kCLOCK_UartClkRoot);

    const char* msg = "chicken\n";
    LPUART_Init(LPUART6, &cfg, src_clock_freq);
    LPUART_WriteBlocking(LPUART6, (const uint8_t*)msg, strlen(msg));
}

void hw_init(void) {
    init_clocks();

    init_led();

    if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
        hw_panic();
    }

    init_uart();
}

void hw_led_set(bool on) {
    GPIO_PinWrite(LED_GPIO, LED_PIN, on ? 1U : 0U);
}

void hw_led_toggle(void) {
    GPIO_PortToggle(LED_GPIO, 1UL << LED_PIN);
}

uint32_t hw_millis(void) {
    return s_millis;
}

void hw_delay_ms(uint32_t ms) {
    const uint32_t start = s_millis;

    while ((s_millis - start) < ms) {
        __WFI();
    }
}
