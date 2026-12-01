/*
 * Boot-image facts for the Teensy 4.1 (AR4 MK4 controller).
 *
 * This header exists because ext/nxp/xip/fsl_flexspi_nor_boot.h does
 * #include "board.h" and needs BOARD_FLASH_SIZE. Keep it limited to what the
 * boot header needs; pin assignments and other board wiring belong in hal.
 */
#ifndef BOARD_H
#define BOARD_H

/* Winbond W25Q64JV-DTR QSPI NOR, 8 MiB. */
#define BOARD_FLASH_SIZE (0x800000U)

#endif /* BOARD_H */
