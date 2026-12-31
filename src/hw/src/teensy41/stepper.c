#include "hw/stepper.h"

#include "fsl_dmamux.h"
#include "fsl_edma.h"
#include "fsl_gpio.h"
#include "fsl_iomuxc.h"
#include "fsl_pit.h"

#include <stdatomic.h>

// Driver Pin Teensy4.1 Pin   Pad  GPIO Pin
// ---------- ------------- ----- ----- ---
//     J1 PUL            12 B0_01 GPIO2   1
//     J1 DIR            32 B0_12 GPIO2  12
//     J2 PUL            34 B1_13 GPIO2  29
//     J2 DIR            35 B1_12 GPIO2  28
//     J3 PUL            36 B1_02 GPIO2  18
//     J3 DIR            37 B1_03 GPIO2  19
//     J4 PUL             6 B0_10 GPIO2  10
//     J4 DIR             7 B1_01 GPIO2  17
//     J5 PUL             8 B1_00 GPIO2  16
//     J5 DIR             9 B0_11 GPIO2  11
//     J6 PUL            10 B0_00 GPIO2   0
//     J6 DIR            11 B0_02 GPIO2   2

#define UPDATE_RATE_HZ 1000000

// Minimum duration for which pulse must be held high to signify a pulse
#define PULSE_HIGH_TIME_TICKS 9

// Minimum duration for which pulse must be held low
#define PULSE_LOW_TIME_TICKS 9

// Duration for which direction must be held before a rising edge on pulse may occur
#define DIRECTION_LEAD_TIME_TICKS 7

// Fastest rate at which the minimum high and low times can both be met
#define MAX_STEP_RATE_HZ (UPDATE_RATE_HZ / (PULSE_HIGH_TIME_TICKS + PULSE_LOW_TIME_TICKS))

#define PULSE_BUFFER_SIZE (1024)

struct hw_stepper_BufferReadyContext {
    uint32_t* buffer;
};

typedef struct {
    uint32_t inc;
    bool dir_state;
} StepperCommand;

typedef struct {
    uint32_t phase;
    uint32_t timer;
    bool pul_due;
    bool pul_state;
    bool dir_state;
} StepperState;

static GPIO_Type* const stepper_gpio = GPIO2;

static const uint32_t stepper_pul_pin_bits[HW_STEPPER_COUNT] = {
    1ul << 1,
    1ul << 29,
    1ul << 18,
    1ul << 10,
    1ul << 16,
    1ul << 0,
};

static const uint32_t stepper_dir_pin_bits[HW_STEPPER_COUNT] = {
    1ul << 12,
    1ul << 28,
    1ul << 19,
    1ul << 17,
    1ul << 11,
    1ul << 2,
};

static StepperState stepper_states[HW_STEPPER_COUNT];

static uint32_t double_pulse_buffer[2 * PULSE_BUFFER_SIZE] = {};

static void plan_step_signals(uint32_t* single_buffer, size_t motor_idx, StepperCommand cmd) {
    StepperState* state = stepper_states + motor_idx;

    for (size_t i = 0; i < PULSE_BUFFER_SIZE; ++i) {
        state->phase += cmd.inc;

        if (state->phase < cmd.inc) {
            state->pul_due = true;
        }

        if (state->timer > 0) {
            --state->timer;
        }

        if (state->timer == 0 && state->pul_state) {
            single_buffer[i] |= stepper_pul_pin_bits[motor_idx];
            state->pul_state = false;
            state->timer = PULSE_LOW_TIME_TICKS;
        }

        if (!state->pul_state && state->dir_state != cmd.dir_state) {
            single_buffer[i] |= stepper_dir_pin_bits[motor_idx];
            state->dir_state = !state->dir_state;
            state->timer = MAX(state->timer, DIRECTION_LEAD_TIME_TICKS);
        }

        if (state->timer == 0 && state->pul_due) {
            single_buffer[i] |= stepper_pul_pin_bits[motor_idx];
            state->pul_state = true;
            state->pul_due = false;
            state->timer = PULSE_HIGH_TIME_TICKS;
        }
    }
}

void hw_stepper_write_pulses(const hw_stepper_BufferReadyContext* ctx, int32_t rates[HW_STEPPER_COUNT]) {
    memset(ctx->buffer, 0, sizeof(uint32_t) * PULSE_BUFFER_SIZE);

    static StepperCommand commands[HW_STEPPER_COUNT];

    for (size_t j = 0; j < HW_STEPPER_COUNT; ++j) {
        const int32_t rate = rates[j];
        const uint32_t magnitude = rate < 0 ? 0u - (uint32_t)rate : (uint32_t)rate;
        const uint32_t step_rate = MIN(magnitude, (uint32_t)MAX_STEP_RATE_HZ);
        const uint32_t inc = (uint32_t)(((uint64_t)step_rate << 32) / UPDATE_RATE_HZ);

        commands[j].inc = inc;
        if (rate != 0) {
            commands[j].dir_state = rate > 0;
        }

        plan_step_signals(ctx->buffer, j, commands[j]);
    }

    __DSB();
}

void hw_stepper_stop(void) {
    // Make sure the DMA registers are accessible, even before hw_stepper_init()
    CLOCK_EnableClock(kCLOCK_Dma);

    EDMA_DisableChannelRequest(DMA0, 0);

    __DSB();
}

void DMA0_DMA16_IRQHandler(void) {
    EDMA_ClearChannelStatusFlags(DMA0, 0, kEDMA_InterruptFlag);

    hw_stepper_BufferReadyContext ctx;

    if (DMA0->TCD[0].SADDR >= (uint32_t)(double_pulse_buffer + PULSE_BUFFER_SIZE)) {
        ctx.buffer = double_pulse_buffer;
    } else {
        ctx.buffer = double_pulse_buffer + PULSE_BUFFER_SIZE;
    }

    hw_stepper_buffer_ready_isr(&ctx);
}

void hw_stepper_init(void) {
    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_01_GPIO2_IO01, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_01_GPIO2_IO01, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B0_12_GPIO2_IO12, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_12_GPIO2_IO12, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_13_GPIO2_IO29, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_13_GPIO2_IO29, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_12_GPIO2_IO28, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_12_GPIO2_IO28, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_02_GPIO2_IO18, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_02_GPIO2_IO18, 0x10B0U);

    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_03_GPIO2_IO19, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_03_GPIO2_IO19, 0x10B0U);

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

    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        stepper_gpio->DR_CLEAR = stepper_pul_pin_bits[i];
        stepper_gpio->DR_CLEAR = stepper_dir_pin_bits[i];
        stepper_gpio->GDIR |= stepper_pul_pin_bits[i];
        stepper_gpio->GDIR |= stepper_dir_pin_bits[i];
    }

    DMAMUX_Init(DMAMUX);
    DMAMUX_EnableAlwaysOn(DMAMUX, 0, true);
    DMAMUX_EnablePeriodTrigger(DMAMUX, 0);
    DMAMUX_EnableChannel(DMAMUX, 0);

    edma_transfer_config_t xfer;
    EDMA_PrepareTransfer(&xfer,
                         double_pulse_buffer, sizeof(uint32_t),
                         (void *)&GPIO2->DR_TOGGLE, sizeof(uint32_t),
                         sizeof(uint32_t),
                         sizeof(double_pulse_buffer),
                         kEDMA_MemoryToPeripheral);

    EDMA_ResetChannel(DMA0, 0);
    EDMA_SetTransferConfig(DMA0, 0, &xfer, NULL);
    EDMA_EnableAutoStopRequest(DMA0, 0, false);
    EDMA_SetMajorOffsetConfig(DMA0, 0, -(int32_t)sizeof(double_pulse_buffer), 0);
    EDMA_EnableChannelInterrupts(DMA0, 0, kEDMA_HalfInterruptEnable | kEDMA_MajorInterruptEnable);

    pit_config_t cfg;
    PIT_GetDefaultConfig(&cfg);
    PIT_Init(PIT, &cfg);

    PIT_SetTimerPeriod(PIT, kPIT_Chnl_0, CLOCK_GetPerClkFreq() / UPDATE_RATE_HZ);
}

void hw_stepper_start(void) {
    EnableIRQ(DMA0_DMA16_IRQn);
    EDMA_EnableChannelRequest(DMA0, 0);

    PIT_StartTimer(PIT, kPIT_Chnl_0);
}
