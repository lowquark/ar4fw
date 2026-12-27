cmake_minimum_required(VERSION 3.25)

# Cross-compile by default
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi.cmake)
endif()

project(ar4fw LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ------------------------------------------------------------------------------
# nxp_sdk: NXP SDK subset (refresh with scripts/update_nxp_sdk.sh)

set(NXP ${CMAKE_CURRENT_LIST_DIR}/ext/nxp)

add_library(nxp_sdk STATIC
    ${NXP}/drivers/fsl_common.c
    ${NXP}/drivers/fsl_common_arm.c
    ${NXP}/drivers/fsl_clock.c
    ${NXP}/drivers/fsl_cache.c
    ${NXP}/drivers/fsl_gpio.c
    ${NXP}/drivers/fsl_lpuart.c
    ${NXP}/drivers/fsl_lpspi.c
    ${NXP}/drivers/fsl_lpi2c.c
    ${NXP}/drivers/fsl_pit.c
    ${NXP}/drivers/fsl_gpt.c
    ${NXP}/drivers/fsl_qtmr.c
    ${NXP}/drivers/fsl_flexpwm.c
    ${NXP}/drivers/fsl_enc.c
    ${NXP}/drivers/fsl_xbara.c
    ${NXP}/device/system_MIMXRT1062.c
)
target_include_directories(nxp_sdk SYSTEM PUBLIC
    ${NXP}/CMSIS/Include
    ${NXP}/device
    ${NXP}/device/periph
    ${NXP}/drivers
)
target_compile_definitions(nxp_sdk PUBLIC
    CPU_MIMXRT1062DVJ6A
)
target_compile_options(nxp_sdk PRIVATE -w)

# ------------------------------------------------------------------------------

set(AR4FW_WARNINGS -Wall -Wextra -Wshadow -Wundef -Wdouble-promotion -Wconversion)

# --------------------------------------------------------------------------
# hw: everything that touches the hardware. The boot image (FlexSPI config
# block, IVT, vector table, reset handler, linker script) and the drivers app
# calls through hw.h. Only hw may include NXP headers.

set(HW_DIR ${CMAKE_CURRENT_LIST_DIR}/src/hw)

add_library(hw STATIC
    ${HW_DIR}/src/teensy41/boot_header.c
    ${HW_DIR}/src/teensy41/flexspi_nor_config.c
    ${HW_DIR}/src/teensy41/hw.c
    ${HW_DIR}/src/teensy41/led.c
    ${HW_DIR}/src/teensy41/panic.c
    ${HW_DIR}/src/teensy41/startup_MIMXRT1062.S
    ${HW_DIR}/src/teensy41/stepper.c
)
target_include_directories(hw PUBLIC ${HW_DIR}/include PRIVATE ${HW_DIR}/src/teensy41)
target_link_libraries(hw PRIVATE nxp_sdk)
target_compile_options(hw PRIVATE $<$<COMPILE_LANGUAGE:C>:${AR4FW_WARNINGS}>)
target_link_options(hw INTERFACE -T${HW_DIR}/src/teensy41/imxrt1062.ld)
set_property(TARGET hw APPEND PROPERTY
    INTERFACE_LINK_DEPENDS ${HW_DIR}/src/teensy41/imxrt1062.ld)

# --------------------------------------------------------------------------
# ar4fw: output binary

add_executable(ar4fw
    src/app/app.c
    src/app/main.c
)
target_link_libraries(ar4fw PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,hw>")
target_compile_options(ar4fw PRIVATE $<$<COMPILE_LANGUAGE:C>:${AR4FW_WARNINGS}>)
target_link_options(ar4fw PRIVATE
    -Wl,-Map=$<TARGET_FILE_DIR:ar4fw>/ar4fw.map
    -Wl,--print-memory-usage
)
set_target_properties(ar4fw PROPERTIES
    SUFFIX .elf
)
add_custom_command(TARGET ar4fw POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:ar4fw> $<TARGET_FILE_DIR:ar4fw>/ar4fw.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:ar4fw>
    COMMENT "Generating ar4fw.hex"
)
