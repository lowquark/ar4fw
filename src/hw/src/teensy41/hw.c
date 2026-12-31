#include "hw/hw.h"
#include "hw/led.h"

#include "fsl_clock.h"
#include "fsl_dmamux.h"
#include "fsl_gpio.h"
#include "fsl_iomuxc.h"
#include "fsl_pit.h"

extern void hw_debug_uart_init(void);
extern void hw_joint_feedback_init(void);
extern void hw_led_init(void);
extern void hw_stepper_init(void);

void hw_dump_word(uint32_t word) {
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

static void init_clocks(void) {
    CLOCK_InitExternalClk(false);
    CLOCK_SetXtalFreq(24000000);
    CLOCK_SetRtcXtalFreq(32768);

    CLOCK_SetMux(kCLOCK_PrePeriphMux, 0);
    CLOCK_SetMux(kCLOCK_PeriphMux, 0);
    CLOCK_SetMux(kCLOCK_PerclkMux, 0);

    CLOCK_SetDiv(kCLOCK_IpgDiv, 2);
    CLOCK_SetDiv(kCLOCK_PerclkDiv, 1);

    CLOCK_SetMode(kCLOCK_ModeRun);

    CLOCK_EnableClock(kCLOCK_Iomuxc);
    CLOCK_EnableClock(kCLOCK_IomuxcGpr);
    CLOCK_EnableClock(kCLOCK_Gpio1);
    CLOCK_EnableClock(kCLOCK_Gpio2);
    CLOCK_EnableClock(kCLOCK_Lpuart6);
    CLOCK_EnableClock(kCLOCK_Pit);

    SystemCoreClockUpdate();
}

static void init_nvic_priorities(void) {
    // Hmmm, these must be >= configMAX_SYSCALL_INTERRUPT_PRIORITY
    NVIC_SetPriority(DMA0_DMA16_IRQn, 6);
    NVIC_SetPriority(DMA1_DMA17_IRQn, 7);
}

static void init_dmamux(void) {
    DMAMUX_Init(DMAMUX);
}

static void init_pit(void) {
    pit_config_t cfg;
    PIT_GetDefaultConfig(&cfg);
    PIT_Init(PIT, &cfg);
}

void hw_disable_interrupts(void) {
    __disable_irq();
}

void hw_init(void) {
    init_clocks();
    init_nvic_priorities();
    init_dmamux();
    init_pit();

    hw_led_init();
    hw_led_set(true);

    hw_debug_uart_init();
    hw_joint_feedback_init();
    hw_stepper_init();
}
