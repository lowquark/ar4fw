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

// TODO: Share these with stepper.c
#define SAMPLE_RATE_HZ 1000000
#define SAMPLE_BUFFER_SIZE (1024)

#define QUADRATURE_DELTA_INVALID (-2)

// Hysteresis enabled, 22K pull-up, output driver disabled
#define FEEDBACK_PAD_CONFIG         \
    (IOMUXC_SW_PAD_CTL_PAD_HYS(1) | \
     IOMUXC_SW_PAD_CTL_PAD_PUS(3) | \
     IOMUXC_SW_PAD_CTL_PAD_PUE(1) | \
     IOMUXC_SW_PAD_CTL_PAD_PKE(1))

static GPIO_Type* const feedback_gpio = GPIO1;

static const uint32_t encoder_a_pin_bits[HW_JOINT_FEEDBACK_COUNT] = {
    1ul << 18,
    1ul << 22,
    1ul << 16,
    1ul << 26,
    1ul << 25,
    1ul << 12,
};

static const uint32_t encoder_b_pin_bits[HW_JOINT_FEEDBACK_COUNT] = {
    1ul << 19,
    1ul << 23,
    1ul << 17,
    1ul << 27,
    1ul << 24,
    1ul << 13,
};

static const uint32_t limit_switch_pin_bits[HW_JOINT_FEEDBACK_COUNT] = {
    1ul << 30,
    1ul << 31,
    1ul << 28,
    1ul << 29,
    1ul << 20,
    1ul << 21,
};

// (0 1)  (0 0)
//                  (b/y, x/a)
// (1 1)  (1 0)
static const int32_t quadrature_delta_lookup[16] = {
    0,                         // 0 0 -> 0 0
    1,                         // 0 0 -> 0 1
    -1,                        // 0 0 -> 1 0
    QUADRATURE_DELTA_INVALID,  // 0 0 -> 1 1
    -1,                        // 0 1 -> 0 0
    0,                         // 0 1 -> 0 1
    QUADRATURE_DELTA_INVALID,  // 0 1 -> 1 0
    1,                         // 0 1 -> 1 1
    1,                         // 1 0 -> 0 0
    QUADRATURE_DELTA_INVALID,  // 1 0 -> 0 1
    0,                         // 1 0 -> 1 0
    -1,                        // 1 0 -> 1 1
    QUADRATURE_DELTA_INVALID,  // 1 1 -> 0 0
    -1,                        // 1 1 -> 0 1
    1,                         // 1 1 -> 1 0
    0,                         // 1 1 -> 1 1
};

static uint32_t double_sample_buffer[2 * SAMPLE_BUFFER_SIZE] = {};

static uint8_t quadrature_state[HW_JOINT_FEEDBACK_COUNT];
static bool quadrature_state_set = false;

static void read_encoders(const uint32_t* samples,
                          int32_t deltas[HW_JOINT_FEEDBACK_COUNT],
                          uint32_t error_counts[HW_JOINT_FEEDBACK_COUNT]) {
    if (!quadrature_state_set) {
        for (size_t joint_idx = 0; joint_idx < HW_JOINT_FEEDBACK_COUNT; ++joint_idx) {
            uint8_t a_state = !!(samples[0] & encoder_a_pin_bits[joint_idx]);
            uint8_t b_state = !!(samples[0] & encoder_b_pin_bits[joint_idx]);
            uint8_t q_state = (b_state << 1) | a_state;

            quadrature_state[joint_idx] = q_state;
        }

        quadrature_state_set = true;
    }

    for (size_t joint_idx = 0; joint_idx < HW_JOINT_FEEDBACK_COUNT; ++joint_idx) {
        deltas[joint_idx] = 0;
        error_counts[joint_idx] = 0;

        for (size_t k = 0; k < SAMPLE_BUFFER_SIZE; ++k) {
            uint8_t a_state = !!(samples[k] & encoder_a_pin_bits[joint_idx]);
            uint8_t b_state = !!(samples[k] & encoder_b_pin_bits[joint_idx]);
            uint8_t q_state = (b_state << 1) | a_state;

            size_t index = (quadrature_state[joint_idx] << 2) | q_state;
            int32_t delta = quadrature_delta_lookup[index];

            if (delta != QUADRATURE_DELTA_INVALID) {
                deltas[joint_idx] += delta;
                quadrature_state[joint_idx] = q_state;
            } else {
                ++error_counts[joint_idx];
            }
        }
    }
}

static void read_limit_switches(const uint32_t* samples, bool triggered[HW_JOINT_FEEDBACK_COUNT]) {
    for (size_t joint_idx = 0; joint_idx < HW_JOINT_FEEDBACK_COUNT; ++joint_idx) {
        uint32_t high_count = 0;

        for (size_t k = 0; k < SAMPLE_BUFFER_SIZE; ++k) {
            high_count += (samples[k] & limit_switch_pin_bits[joint_idx]) != 0;
        }

        triggered[joint_idx] = high_count > SAMPLE_BUFFER_SIZE / 2;
    }
}

void DMA1_DMA17_IRQHandler(void) {
    hw_joint_feedback_BufferReadyContext ctx;
    const uint32_t* samples;

    EDMA_ClearChannelStatusFlags(DMA0, 1, kEDMA_InterruptFlag);

    if (DMA0->TCD[1].DADDR >= (uint32_t)(double_sample_buffer + SAMPLE_BUFFER_SIZE)) {
        samples = double_sample_buffer;
    } else {
        samples = double_sample_buffer + SAMPLE_BUFFER_SIZE;
    }

    __DSB();

    read_encoders(samples, ctx.encoder_deltas, ctx.encoder_error_counts);
    read_limit_switches(samples, ctx.limit_switch_triggered);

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

    for (size_t joint_idx = 0; joint_idx < HW_JOINT_FEEDBACK_COUNT; ++joint_idx) {
        feedback_gpio->GDIR &= ~encoder_a_pin_bits[joint_idx];
        feedback_gpio->GDIR &= ~encoder_b_pin_bits[joint_idx];
        feedback_gpio->GDIR &= ~limit_switch_pin_bits[joint_idx];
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
