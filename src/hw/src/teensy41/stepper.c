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

#define PULSE_HIGH_TIME_TICKS 9
#define DIRECTION_LEAD_TIME_TICKS 7

#define PULSE_BUFFER_SIZE (1024)

typedef struct {
    uint32_t pulse_period_ticks;
    bool direction;
} StepperCommand;

typedef enum {
    EVENT_NONE,
    EVENT_PUL_LO,
    EVENT_PUL_HI,
} StepperIoEvent;

typedef struct {
    bool dir_state;
    StepperIoEvent next_event;
    uint32_t next_event_time;
    uint32_t step_count;
} StepperFsm;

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

static StepperFsm stepper_fsms[HW_STEPPER_COUNT];

static volatile StepperCommand stepper_commands[HW_STEPPER_COUNT];

static uint32_t double_pulse_buffer[2 * PULSE_BUFFER_SIZE] = {};

static void run_motor_fsm(uint32_t* single_buffer, size_t motor_idx) {
    StepperFsm* fsm = stepper_fsms + motor_idx;

    StepperCommand cmd = stepper_commands[motor_idx];

    switch (fsm->next_event) {
        case EVENT_NONE:
            if (cmd.pulse_period_ticks > 0) {
                fsm->next_event = EVENT_PUL_HI;
                if (fsm->dir_state != cmd.direction) {
                    single_buffer[0] |= stepper_dir_pin_bits[motor_idx];
                    fsm->dir_state = !fsm->dir_state;
                    fsm->next_event_time = DIRECTION_LEAD_TIME_TICKS;
                } else {
                    fsm->next_event_time = 0;
                }
            }
            break;

        case EVENT_PUL_LO:
            break;

        case EVENT_PUL_HI:
            if (cmd.pulse_period_ticks > 0) {
                if (cmd.pulse_period_ticks - PULSE_HIGH_TIME_TICKS < fsm->next_event_time) {
                    fsm->next_event_time = cmd.pulse_period_ticks - PULSE_HIGH_TIME_TICKS;
                }
                if (fsm->dir_state != cmd.direction) {
                    single_buffer[0] |= stepper_dir_pin_bits[motor_idx];
                    fsm->dir_state = !fsm->dir_state;
                    if (fsm->next_event_time < DIRECTION_LEAD_TIME_TICKS) {
                        fsm->next_event_time = DIRECTION_LEAD_TIME_TICKS;
                    }
                }
            } else {
                fsm->next_event = EVENT_NONE;
                fsm->next_event_time = 0;
            }
            break;
    }

    while (fsm->next_event_time < PULSE_BUFFER_SIZE) {
        switch (fsm->next_event) {
            case EVENT_NONE:
                return;

            case EVENT_PUL_LO:
                single_buffer[fsm->next_event_time] |= stepper_pul_pin_bits[motor_idx];

                if (fsm->dir_state) {
                    ++fsm->step_count;
                } else {
                    --fsm->step_count;
                }

                if (fsm->dir_state != cmd.direction) {
                    single_buffer[fsm->next_event_time] |= stepper_dir_pin_bits[motor_idx];
                    fsm->dir_state = !fsm->dir_state;
                }

                if (cmd.pulse_period_ticks == 0) {
                    fsm->next_event = EVENT_NONE;
                    fsm->next_event_time = 0;
                } else {
                    fsm->next_event = EVENT_PUL_HI;
                    fsm->next_event_time += cmd.pulse_period_ticks - PULSE_HIGH_TIME_TICKS;
                }

                break;

            case EVENT_PUL_HI:
                single_buffer[fsm->next_event_time] |= stepper_pul_pin_bits[motor_idx];

                fsm->next_event = EVENT_PUL_LO;
                fsm->next_event_time += PULSE_HIGH_TIME_TICKS;

                break;
        }
    }

    assert(fsm->next_event_time >= PULSE_BUFFER_SIZE);

    fsm->next_event_time -= PULSE_BUFFER_SIZE;
}

static void fill_pulse_stream(uint32_t* single_buffer) {
    memset(single_buffer, 0, sizeof(uint32_t) * PULSE_BUFFER_SIZE);

    for (size_t j = 0; j < HW_STEPPER_COUNT; ++j) {
        run_motor_fsm(single_buffer, j);
    }
}

void DMA0_DMA16_IRQHandler(void) {
    EDMA_ClearChannelStatusFlags(DMA0, 0, kEDMA_InterruptFlag);

    if (DMA0->TCD[0].SADDR >= (uint32_t)(double_pulse_buffer + PULSE_BUFFER_SIZE)) {
        fill_pulse_stream(double_pulse_buffer);
    } else {
        fill_pulse_stream(double_pulse_buffer + PULSE_BUFFER_SIZE);
    }

    __DSB();
}

void hw_stepper_init(void) {
    NVIC_EnableIRQ(PIT_IRQn);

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

    EnableIRQ(DMA0_DMA16_IRQn);
    EDMA_EnableChannelRequest(DMA0, 0);

    pit_config_t cfg;
    PIT_GetDefaultConfig(&cfg);
    PIT_Init(PIT, &cfg);

    PIT_SetTimerPeriod(PIT, kPIT_Chnl_0, CLOCK_GetPerClkFreq() / UPDATE_RATE_HZ);
    // PIT_EnableInterrupts(PIT, kPIT_Chnl_0, kPIT_TimerInterruptEnable);
    PIT_StartTimer(PIT, kPIT_Chnl_0);
}

void hw_stepper_set_rate(unsigned int motor_idx, int rate) {
    uint32_t primask = DisableGlobalIRQ();

    if (rate == 0) {
        stepper_commands[motor_idx].pulse_period_ticks = 0;
    } else if (rate > 0) {
        const unsigned int reload = UPDATE_RATE_HZ / ((unsigned int)rate);
        stepper_commands[motor_idx].pulse_period_ticks = reload - PULSE_HIGH_TIME_TICKS;
        stepper_commands[motor_idx].direction = true;
    } else {
        const unsigned int reload = UPDATE_RATE_HZ / ((unsigned int)(-rate));
        stepper_commands[motor_idx].pulse_period_ticks = reload - PULSE_HIGH_TIME_TICKS;
        stepper_commands[motor_idx].direction = false;
    }

    EnableGlobalIRQ(primask);
}

void hw_stepper_set_rates(int rates[HW_STEPPER_COUNT]) {
    uint32_t primask = DisableGlobalIRQ();

    for (size_t i = 0; i < HW_STEPPER_COUNT; ++i) {
        hw_stepper_set_rate(i, rates[i]);
    }

    EnableGlobalIRQ(primask);
}
