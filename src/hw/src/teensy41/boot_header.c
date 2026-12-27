/*
 * Image Vector Table (IVT) and boot data for booting from FlexSPI NOR.
 *
 * After reading the FlexSPI config block (flexspi_nor_config.c) at 0x60000000,
 * the boot ROM reads the IVT at 0x60001000 (.boot_hdr.ivt, placed by the linker
 * script). The IVT points at the vector table as the entry, and at the boot
 * data, which says where the image lives and how big it is. No DCD, no CSF
 * (HAB is not used), no plugin.
 *
 * Derived from NXP's fsl_flexspi_nor_boot.{c,h} (MCUXpresso SDK, RT1050 xip,
 * driver version 2.0.3). Owned by ar4fw.
 *
 * Copyright 2017-2021 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdint.h>

/* Start of the FlexSPI1 memory-mapped window, where the flash is executed in place. */
#define FLASH_BASE 0x60000000U

/* Teensy 4.1 boot flash: Winbond W25Q64JV, 8 MiB. */
#define FLASH_SIZE 0x00800000U

/* IVT header: tag 0xD1, length 0x2000, HAB version 4.1, as the boot ROM expects. */
#define IVT_TAG    0xD1U
#define IVT_LENGTH 0x2000U
#define IVT_VER    0x41U
#define IVT_HEADER (IVT_TAG | (IVT_LENGTH << 8) | (IVT_VER << 24))

typedef struct {
    uint32_t hdr;       /* IVT_HEADER */
    uint32_t entry;     /* address of the vector table */
    uint32_t reserved1;
    uint32_t dcd;       /* device configuration data, or 0 */
    uint32_t boot_data; /* address of boot_data_t */
    uint32_t self;      /* address of this IVT */
    uint32_t csf;       /* HAB command sequence file, or 0 */
    uint32_t reserved2;
} ivt_t;

typedef struct {
    uint32_t start;  /* image start address */
    uint32_t size;   /* image size */
    uint32_t plugin; /* 1 if the image is a boot ROM plugin */
    uint32_t pad;    /* pads to 16 bytes */
} boot_data_t;

/* Defined by the linker script at the start of .interrupts. */
extern uint32_t __VECTOR_TABLE[];

__attribute__((section(".boot_hdr.boot_data"), used))
const boot_data_t g_boot_data = {
    .start  = FLASH_BASE,
    .size   = FLASH_SIZE,
    .plugin = 0U,
    .pad    = 0xFFFFFFFFU,
};

__attribute__((section(".boot_hdr.ivt"), used))
const ivt_t image_vector_table = {
    .hdr       = IVT_HEADER,
    .entry     = (uint32_t)__VECTOR_TABLE,
    .reserved1 = 0U,
    .dcd       = 0U,
    .boot_data = (uint32_t)&g_boot_data,
    .self      = (uint32_t)&image_vector_table,
    .csf       = 0U,
    .reserved2 = 0U,
};
