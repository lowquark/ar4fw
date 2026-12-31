#include "hw/joint_feedback.h"

#include "fsl_dmamux.h"
#include "fsl_edma.h"
#include "fsl_gpio.h"
#include "fsl_iomuxc.h"
#include "fsl_pit.h"

//   Signal Teensy4.1 Pin      Pad  GPIO Pin
// -------- ------------- -------- ----- ---
// J1 ENC A            14 AD_B1_02 GPIO1  18
// J1 ENC B            15 AD_B1_03 GPIO1  19
// J2 ENC A            17 AD_B1_06 GPIO1  22
// J2 ENC B            16 AD_B1_07 GPIO1  23
// J3 ENC A            19 AD_B1_00 GPIO1  16
// J3 ENC B            18 AD_B1_01 GPIO1  17
// J4 ENC A            20 AD_B1_10 GPIO1  26
// J4 ENC B            21 AD_B1_11 GPIO1  27
// J5 ENC A            23 AD_B1_09 GPIO1  25
// J5 ENC B            22 AD_B1_08 GPIO1  24
// J6 ENC A            24 AD_B0_12 GPIO1  12
// J6 ENC B            25 AD_B0_13 GPIO1  13
//   J1 LIM            26 AD_B1_14 GPIO1  30
//   J2 LIM            27 AD_B1_15 GPIO1  31
//   J3 LIM            38 AD_B1_12 GPIO1  28
//   J4 LIM            39 AD_B1_13 GPIO1  29
//   J5 LIM            40 AD_B1_04 GPIO1  20
//   J6 LIM            41 AD_B1_05 GPIO1  21
//
// All signals are on the same port, so that each sample captures them simultaneously

#define SAMPLE_RATE_HZ 1000000

#define SAMPLE_BUFFER_SIZE (1024)

// Hysteresis enabled, 22K pull-up so that a disconnected limit switch reads as triggered, output driver disabled
#define FEEDBACK_PAD_CONFIG         \
    (IOMUXC_SW_PAD_CTL_PAD_HYS(1) | \
     IOMUXC_SW_PAD_CTL_PAD_PUS(3) | \
     IOMUXC_SW_PAD_CTL_PAD_PUE(1) | \
     IOMUXC_SW_PAD_CTL_PAD_PKE(1))

static GPIO_Type* const feedback_gpio = GPIO1;

static const uint32_t encoder_pin_bits =
    (1ul << 18) | (1ul << 19) |
    (1ul << 22) | (1ul << 23) |
    (1ul << 16) | (1ul << 17) |
    (1ul << 26) | (1ul << 27) |
    (1ul << 25) | (1ul << 24) |
    (1ul << 12) | (1ul << 13);

static const uint32_t limit_switch_pin_bits[HW_JOINT_FEEDBACK_COUNT] = {
    1ul << 30,
    1ul << 31,
    1ul << 28,
    1ul << 29,
    1ul << 20,
    1ul << 21,
};

static uint32_t double_sample_buffer[2 * SAMPLE_BUFFER_SIZE] = {};

// A switch is triggered if its pin was high for most of the buffer, which rejects noise
static void read_limit_switches(const uint32_t* samples, bool triggered[HW_JOINT_FEEDBACK_COUNT]) {
    for (size_t i = 0; i < HW_JOINT_FEEDBACK_COUNT; ++i) {
        uint32_t high_count = 0;

        for (size_t j = 0; j < SAMPLE_BUFFER_SIZE; ++j) {
            high_count += (samples[j] & limit_switch_pin_bits[i]) != 0;
        }

        triggered[i] = high_count > SAMPLE_BUFFER_SIZE / 2;
    }
}

void DMA1_DMA17_IRQHandler(void) {
    EDMA_ClearChannelStatusFlags(DMA0, 1, kEDMA_InterruptFlag);

    hw_joint_feedback_BufferReadyContext ctx;

    if (DMA0->TCD[1].DADDR >= (uint32_t)(double_sample_buffer + SAMPLE_BUFFER_SIZE)) {
        ctx.samples = double_sample_buffer;
    } else {
        ctx.samples = double_sample_buffer + SAMPLE_BUFFER_SIZE;
    }

    __DSB();

    read_limit_switches(ctx.samples, ctx.limit_switch_triggered);

    hw_joint_feedback_buffer_ready_isr(&ctx);
}

void hw_joint_feedback_init(void) {
    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_02_GPIO1_IO18, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_02_GPIO1_IO18, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_03_GPIO1_IO19, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_03_GPIO1_IO19, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_06_GPIO1_IO22, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_06_GPIO1_IO22, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_07_GPIO1_IO23, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_07_GPIO1_IO23, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_00_GPIO1_IO16, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_00_GPIO1_IO16, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_01_GPIO1_IO17, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_01_GPIO1_IO17, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_10_GPIO1_IO26, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_10_GPIO1_IO26, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_11_GPIO1_IO27, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_11_GPIO1_IO27, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_09_GPIO1_IO25, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_09_GPIO1_IO25, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_08_GPIO1_IO24, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_08_GPIO1_IO24, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_12_GPIO1_IO12, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_12_GPIO1_IO12, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B0_13_GPIO1_IO13, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_13_GPIO1_IO13, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_14_GPIO1_IO30, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_14_GPIO1_IO30, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_15_GPIO1_IO31, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_15_GPIO1_IO31, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_12_GPIO1_IO28, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_12_GPIO1_IO28, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_13_GPIO1_IO29, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_13_GPIO1_IO29, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_04_GPIO1_IO20, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_04_GPIO1_IO20, FEEDBACK_PAD_CONFIG);

    IOMUXC_SetPinMux(IOMUXC_GPIO_AD_B1_05_GPIO1_IO21, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B1_05_GPIO1_IO21, FEEDBACK_PAD_CONFIG);

    feedback_gpio->GDIR &= ~encoder_pin_bits;

    for (size_t i = 0; i < HW_JOINT_FEEDBACK_COUNT; ++i) {
        feedback_gpio->GDIR &= ~limit_switch_pin_bits[i];
    }

    DMAMUX_EnableAlwaysOn(DMAMUX, 1, true);
    DMAMUX_EnablePeriodTrigger(DMAMUX, 1);
    DMAMUX_EnableChannel(DMAMUX, 1);

    edma_transfer_config_t xfer;
    EDMA_PrepareTransfer(&xfer,
                         (void *)&feedback_gpio->PSR, sizeof(uint32_t),
                         double_sample_buffer, sizeof(uint32_t),
                         sizeof(uint32_t),
                         sizeof(double_sample_buffer),
                         kEDMA_PeripheralToMemory);

    EDMA_ResetChannel(DMA0, 1);
    EDMA_SetTransferConfig(DMA0, 1, &xfer, NULL);
    EDMA_EnableAutoStopRequest(DMA0, 1, false);
    EDMA_SetMajorOffsetConfig(DMA0, 1, 0, -(int32_t)sizeof(double_sample_buffer));
    EDMA_EnableChannelInterrupts(DMA0, 1, kEDMA_HalfInterruptEnable | kEDMA_MajorInterruptEnable);

    PIT_SetTimerPeriod(PIT, kPIT_Chnl_1, CLOCK_GetPerClkFreq() / SAMPLE_RATE_HZ);
}

void hw_joint_feedback_start(void) {
    EnableIRQ(DMA1_DMA17_IRQn);
    EDMA_EnableChannelRequest(DMA0, 1);

    PIT_StartTimer(PIT, kPIT_Chnl_1);
}
