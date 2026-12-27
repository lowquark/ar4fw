/*
 * FlexSPI NOR configuration block for the Teensy 4.1's boot flash.
 *
 * The i.MX RT boot ROM reads this block from 0x60000000 (the .boot_hdr.conf
 * section, placed by the linker script) to learn how to talk to the flash before
 * it can read the IVT at 0x60001000 and execute in place.
 *
 * Flash: Winbond W25Q64JV, 8 MiB QSPI NOR. Adapted from NXP's
 * MIMXRT1060-EVKC config (evkcmimxrt1060_flexspi_nor_config.c, BSD-3-Clause,
 * Copyright 2021 NXP), whose ISSI IS25WP064 uses the same JEDEC command set as
 * the W25Q64JV. Changes: flash size, and a lower serial clock for bring-up.
 *
 * Assumes the flash's Quad Enable (QE) bit is already set, as the EVKC config
 * does; the quad read below fails otherwise. PJRC's Teensy 4 core also boots
 * with a quad (0xEB) read and does not set QE in its boot header.
 */
#include <stdbool.h>

#include "flexspi_nor_config.h"

__attribute__((section(".boot_hdr.conf"), used))
const flexspi_nor_config_t qspiflash_config = {
    .memConfig =
        {
            .tag                  = FLEXSPI_CFG_BLK_TAG,
            .version              = FLEXSPI_CFG_BLK_VERSION,
            .readSampleClkSrc     = kFlexSPIReadSampleClk_LoopbackFromDqsPad,
            .csHoldTime           = 3u,
            .csSetupTime          = 3u,
            /* ROM reads this block at a safe low frequency first. */
            .controllerMiscOption = (1u << kFlexSpiMiscOffset_SafeConfigFreqEnable),
            .deviceType           = kFlexSpiDeviceType_SerialNOR,
            .sflashPadType        = kSerialFlash_4Pads,
            /* W25Q64JV is rated to 133 MHz and the EVKC runs at 120 MHz. 100 MHz
             * leaves margin while bringing up a new board; raise it once it boots. */
            .serialClkFreq        = kFlexSpiSerialClk_100MHz,
            .sflashA1Size         = 8u * 1024u * 1024u,
            .lookupTable =
                {
                    /* Read: Fast Read Quad I/O (0xEB). 24-bit address on 4 pads, then
                     * 6 clocks (2 mode-bit clocks + 4 dummy clocks), data on 4 pads. */
                    [0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0xEB, RADDR_SDR, FLEXSPI_4PAD, 0x18),
                    [1] = FLEXSPI_LUT_SEQ(DUMMY_SDR, FLEXSPI_4PAD, 0x06, READ_SDR, FLEXSPI_4PAD, 0x04),

                    /* Read Status Register-1 (0x05) */
                    [4 * 1 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x05, READ_SDR, FLEXSPI_1PAD, 0x04),

                    /* Write Enable (0x06) */
                    [4 * 3 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x06, STOP, FLEXSPI_1PAD, 0x0),

                    /* Sector Erase, 4 KiB (0x20) */
                    [4 * 5 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x20, RADDR_SDR, FLEXSPI_1PAD, 0x18),

                    /* Block Erase, 64 KiB (0xD8) */
                    [4 * 8 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0xD8, RADDR_SDR, FLEXSPI_1PAD, 0x18),

                    /* Page Program (0x02) */
                    [4 * 9 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x02, RADDR_SDR, FLEXSPI_1PAD, 0x18),
                    [4 * 9 + 1] = FLEXSPI_LUT_SEQ(WRITE_SDR, FLEXSPI_1PAD, 0x04, STOP, FLEXSPI_1PAD, 0x0),

                    /* Chip Erase (0x60) */
                    [4 * 11 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x60, STOP, FLEXSPI_1PAD, 0x0),
                },
        },
    .pageSize           = 256u,
    .sectorSize         = 4u * 1024u,
    .ipcmdSerialClkFreq = 1u,
    .blockSize          = 64u * 1024u,
    .isUniformBlockSize = false,
};
