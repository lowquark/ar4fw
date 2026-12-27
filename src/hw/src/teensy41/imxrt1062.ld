/*
 * Linker script for the Teensy 4.1 (i.MX RT1062), running from TCM.
 *
 * Flash holds the boot headers, the boot vector table, Reset_Handler and the
 * load images of everything else. Reset_Handler copies:
 *   vector table      -> ITCM 0x0 (VTOR is pointed here)
 *   code              -> ITCM
 *   rodata + data     -> DTCM
 * so after startup nothing executes or reads from flash.
 *
 * Assumes the default FlexRAM fuse split: 128K ITCM / 128K DTCM / 256K OCRAM.
 */

ENTRY(Reset_Handler)

STACK_SIZE        = 0x1000;
VECTOR_TABLE_SIZE = 0x400;

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x60000000, LENGTH = 8M
  ITCM  (rwx) : ORIGIN = 0x00000000, LENGTH = 128K
  DTCM  (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
  /* ---- Flash: boot ROM structures at fixed offsets ---- */

  .boot_hdr :
  {
    FILL(0xFF)                        /* pad gaps like erased flash */
    KEEP(*(.boot_hdr.conf))           /* FlexSPI config block @ 0x60000000 */
    . = 0x1000;
    KEEP(*(.boot_hdr.ivt))            /* IVT + boot data @ 0x60001000 */
    KEEP(*(.boot_hdr.boot_data))
    . = 0x2000;
  } > FLASH

  /* Boot vector table @ 0x60002000: the ROM takes SP and the reset vector from here. */
  .isr_vector :
  {
    __VECTOR_TABLE = .;
    KEEP(*(.isr_vector))
  } > FLASH

  /* The only code that runs from flash: copies everything below into TCM. */
  .startup :
  {
    KEEP(*(.startup))
  } > FLASH

  /* ---- ITCM ---- */

  .vectors_ram (NOLOAD) :
  {
    __VECTOR_RAM = .;
    . += VECTOR_TABLE_SIZE;
    __VECTOR_RAM_END = .;
  } > ITCM

  .text :
  {
    . = ALIGN(4);
    __itcm_text_start__ = .;
    *(.text .text.*)
    . = ALIGN(4);
    __itcm_text_end__ = .;
  } > ITCM AT> FLASH

  __itcm_text_load__ = LOADADDR(.text);

  /* ---- DTCM ---- */

  .data :
  {
    . = ALIGN(4);
    __data_start__ = .;
    *(.rodata .rodata.*)
    *(.data .data.*)
    . = ALIGN(4);
    __data_end__ = .;
  } > DTCM AT> FLASH

  __data_load__ = LOADADDR(.data);

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    __bss_start__ = .;
    *(.bss .bss.* COMMON)
    . = ALIGN(4);
    __bss_end__ = .;
  } > DTCM

  /* Stack grows down from the top of DTCM; reserving it here makes the link
   * fail if data + bss + stack no longer fit. */
  .stack (NOLOAD) :
  {
    . = ALIGN(8);
    . += STACK_SIZE;
  } > DTCM

  __StackTop = ORIGIN(DTCM) + LENGTH(DTCM);

  /* No C++ and no unwinding: drop exception tables (they also can't reach
   * ITCM code from flash with their 31-bit relative offsets). */
  /DISCARD/ :
  {
    *(.ARM.exidx* .ARM.extab* .eh_frame)
    *(.init .fini .init_array* .fini_array* .preinit_array* .ctors* .dtors*)
  }

  ASSERT(ADDR(.isr_vector) == 0x60002000, "boot vector table must be at 0x60002000")
  ASSERT(SIZEOF(.isr_vector) == VECTOR_TABLE_SIZE, "vector table size != VECTOR_TABLE_SIZE")
  ASSERT(__VECTOR_RAM == ORIGIN(ITCM), "ITCM vector table must be at the start of ITCM")
}
