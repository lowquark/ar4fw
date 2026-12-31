#include "hw/debug_uart.h"

#include "fsl_clock.h"
#include "fsl_iomuxc.h"
#include "fsl_lpuart.h"

// Signal Teensy4.1 Pin      Pad
// ------ ------------- --------
//     TX             1 AD_B0_02
//     RX             0 AD_B0_03

#define DEBUG_UART LPUART6

#define BAUD_RATE 115200

void hw_debug_uart_init(void) {
    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_02_LPUART6_TX, 0U);
    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_03_LPUART6_RX, 0U);

    // TODO: Write in terms of defined constants
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_02_LPUART6_TX, 0x10B0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_03_LPUART6_RX, 0x10B0U);

    lpuart_config_t cfg;
    LPUART_GetDefaultConfig(&cfg);
    cfg.baudRate_Bps = BAUD_RATE;
    cfg.enableTx = true;
    cfg.enableRx = true;

    LPUART_Init(DEBUG_UART, &cfg, CLOCK_GetClockRootFreq(kCLOCK_UartClkRoot));
}

void hw_debug_uart_write(const char* data, size_t length) {
    LPUART_WriteBlocking(DEBUG_UART, (const uint8_t*)data, length);
}
