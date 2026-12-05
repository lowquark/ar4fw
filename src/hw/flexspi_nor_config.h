/*
 * FlexSPI NOR configuration block: the 512-byte structure the i.MX RT1060 boot
 * ROM reads from the start of flash (see the "FlexSPI NOR Configuration Block"
 * section of the IMXRT1060 reference manual's System Boot chapter), plus the
 * FlexSPI LUT instruction encoding used to fill its lookup table.
 *
 * Derived from NXP's evkcmimxrt1060_flexspi_nor_config.h (MCUXpresso SDK
 * board examples), trimmed to what ar4fw uses. Owned by ar4fw. The LUT macro
 * is written out here so this header needs no NXP device headers.
 *
 * Copyright 2021 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef FLEXSPI_NOR_CONFIG_H
#define FLEXSPI_NOR_CONFIG_H

#include <stddef.h>
#include <stdint.h>

#define FLEXSPI_CFG_BLK_TAG     0x42464346UL /* "FCFB", big endian */
#define FLEXSPI_CFG_BLK_VERSION 0x56010400UL /* 'V' 1.4.0 */

/* ---- LUT instructions ----------------------------------------------------
 * Each 32-bit LUT word holds two instructions, each 16 bits:
 * operand [7:0], number of pads [9:8], opcode [15:10]. */

#define FLEXSPI_LUT_INSTR(opcode, pads, operand) \
    ((((uint32_t)(opcode) & 0x3FU) << 10) | (((uint32_t)(pads) & 0x3U) << 8) | ((uint32_t)(operand) & 0xFFU))

#define FLEXSPI_LUT_SEQ(cmd0, pad0, op0, cmd1, pad1, op1) \
    (FLEXSPI_LUT_INSTR(cmd0, pad0, op0) | (FLEXSPI_LUT_INSTR(cmd1, pad1, op1) << 16))

/* Opcodes */
#define CMD_SDR        0x01
#define CMD_DDR        0x21
#define RADDR_SDR      0x02
#define RADDR_DDR      0x22
#define CADDR_SDR      0x03
#define CADDR_DDR      0x23
#define MODE1_SDR      0x04
#define MODE1_DDR      0x24
#define MODE2_SDR      0x05
#define MODE2_DDR      0x25
#define MODE4_SDR      0x06
#define MODE4_DDR      0x26
#define MODE8_SDR      0x07
#define MODE8_DDR      0x27
#define WRITE_SDR      0x08
#define WRITE_DDR      0x28
#define READ_SDR       0x09
#define READ_DDR       0x29
#define LEARN_SDR      0x0A
#define LEARN_DDR      0x2A
#define DATSZ_SDR      0x0B
#define DATSZ_DDR      0x2B
#define DUMMY_SDR      0x0C
#define DUMMY_DDR      0x2C
#define DUMMY_RWDS_SDR 0x0D
#define DUMMY_RWDS_DDR 0x2D
#define JMP_ON_CS      0x1F
#define STOP           0x00

/* Pad counts, as encoded in a LUT instruction */
#define FLEXSPI_1PAD 0
#define FLEXSPI_2PAD 1
#define FLEXSPI_4PAD 2
#define FLEXSPI_8PAD 3

/* ---- Field values -------------------------------------------------------- */

/* serialClkFreq */
enum {
    kFlexSpiSerialClk_30MHz  = 1,
    kFlexSpiSerialClk_50MHz  = 2,
    kFlexSpiSerialClk_60MHz  = 3,
    kFlexSpiSerialClk_75MHz  = 4,
    kFlexSpiSerialClk_80MHz  = 5,
    kFlexSpiSerialClk_100MHz = 6,
    kFlexSpiSerialClk_120MHz = 7,
    kFlexSpiSerialClk_133MHz = 8,
    kFlexSpiSerialClk_166MHz = 9,
};

/* readSampleClkSrc */
enum {
    kFlexSPIReadSampleClk_LoopbackInternally      = 0,
    kFlexSPIReadSampleClk_LoopbackFromDqsPad      = 1,
    kFlexSPIReadSampleClk_LoopbackFromSckPad      = 2,
    kFlexSPIReadSampleClk_ExternalInputFromDqsPad = 3,
};

/* Bit numbers in controllerMiscOption */
enum {
    kFlexSpiMiscOffset_DiffClkEnable            = 0,
    kFlexSpiMiscOffset_Ck2Enable                = 1,
    kFlexSpiMiscOffset_ParallelEnable           = 2,
    kFlexSpiMiscOffset_WordAddressableEnable    = 3,
    kFlexSpiMiscOffset_SafeConfigFreqEnable     = 4,
    kFlexSpiMiscOffset_PadSettingOverrideEnable = 5,
    kFlexSpiMiscOffset_DdrModeEnable            = 6,
};

/* deviceType */
enum {
    kFlexSpiDeviceType_SerialNOR  = 1,
    kFlexSpiDeviceType_SerialNAND = 2,
    kFlexSpiDeviceType_SerialRAM  = 3,
};

/* sflashPadType */
enum {
    kSerialFlash_1Pad  = 1,
    kSerialFlash_2Pads = 2,
    kSerialFlash_4Pads = 4,
    kSerialFlash_8Pads = 8,
};

/* ---- Block layout -------------------------------------------------------- */

typedef struct {
    uint8_t seqNum; /* number of sequences, 1-16 */
    uint8_t seqId;  /* first sequence index, 0-15 */
    uint16_t reserved;
} flexspi_lut_seq_t;

typedef struct {
    uint32_t tag;                        /* 0x000 FLEXSPI_CFG_BLK_TAG */
    uint32_t version;                    /* 0x004 FLEXSPI_CFG_BLK_VERSION */
    uint32_t reserved0;                  /* 0x008 */
    uint8_t readSampleClkSrc;            /* 0x00c */
    uint8_t csHoldTime;                  /* 0x00d */
    uint8_t csSetupTime;                 /* 0x00e */
    uint8_t columnAddressWidth;          /* 0x00f */
    uint8_t deviceModeCfgEnable;         /* 0x010 */
    uint8_t deviceModeType;              /* 0x011 */
    uint16_t waitTimeCfgCommands;        /* 0x012 unit: 100 us */
    flexspi_lut_seq_t deviceModeSeq;     /* 0x014 */
    uint32_t deviceModeArg;              /* 0x018 */
    uint8_t configCmdEnable;             /* 0x01c */
    uint8_t configModeType[3];           /* 0x01d */
    flexspi_lut_seq_t configCmdSeqs[3];  /* 0x020 */
    uint32_t reserved1;                  /* 0x02c */
    uint32_t configCmdArgs[3];           /* 0x030 */
    uint32_t reserved2;                  /* 0x03c */
    uint32_t controllerMiscOption;       /* 0x040 */
    uint8_t deviceType;                  /* 0x044 */
    uint8_t sflashPadType;               /* 0x045 */
    uint8_t serialClkFreq;               /* 0x046 */
    uint8_t lutCustomSeqEnable;          /* 0x047 */
    uint32_t reserved3[2];               /* 0x048 */
    uint32_t sflashA1Size;               /* 0x050 */
    uint32_t sflashA2Size;               /* 0x054 */
    uint32_t sflashB1Size;               /* 0x058 */
    uint32_t sflashB2Size;               /* 0x05c */
    uint32_t csPadSettingOverride;       /* 0x060 */
    uint32_t sclkPadSettingOverride;     /* 0x064 */
    uint32_t dataPadSettingOverride;     /* 0x068 */
    uint32_t dqsPadSettingOverride;      /* 0x06c */
    uint32_t timeoutInMs;                /* 0x070 */
    uint32_t commandInterval;            /* 0x074 */
    uint16_t dataValidTime[2];           /* 0x078 unit: 0.1 ns */
    uint16_t busyOffset;                 /* 0x07c */
    uint16_t busyBitPolarity;            /* 0x07e */
    uint32_t lookupTable[64];            /* 0x080 16 sequences x 4 words */
    flexspi_lut_seq_t lutCustomSeq[12];  /* 0x180 */
    uint32_t reserved4[4];               /* 0x1b0 */
} flexspi_mem_config_t;

typedef struct {
    flexspi_mem_config_t memConfig;      /* 0x000 */
    uint32_t pageSize;                   /* 0x1c0 */
    uint32_t sectorSize;                 /* 0x1c4 */
    uint8_t ipcmdSerialClkFreq;          /* 0x1c8 */
    uint8_t isUniformBlockSize;          /* 0x1c9 */
    uint8_t reserved0[2];                /* 0x1ca */
    uint8_t serialNorType;               /* 0x1cc */
    uint8_t needExitNoCmdMode;           /* 0x1cd */
    uint8_t halfClkForNonReadCmd;        /* 0x1ce */
    uint8_t needRestoreNoCmdMode;        /* 0x1cf */
    uint32_t blockSize;                  /* 0x1d0 */
    uint32_t reserve2[11];               /* 0x1d4 */
} flexspi_nor_config_t;

/* The boot ROM reads fixed offsets: a layout mistake must not compile. */
_Static_assert(offsetof(flexspi_mem_config_t, controllerMiscOption) == 0x040, "FlexSPI config layout");
_Static_assert(offsetof(flexspi_mem_config_t, sflashA1Size) == 0x050, "FlexSPI config layout");
_Static_assert(offsetof(flexspi_mem_config_t, lookupTable) == 0x080, "FlexSPI config layout");
_Static_assert(sizeof(flexspi_mem_config_t) == 0x1c0, "FlexSPI config layout");
_Static_assert(offsetof(flexspi_nor_config_t, blockSize) == 0x1d0, "FlexSPI NOR config layout");
_Static_assert(sizeof(flexspi_nor_config_t) == 512, "FlexSPI NOR config block must be 512 bytes");

#endif /* FLEXSPI_NOR_CONFIG_H */
