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
# nxp_device: NXP peripheral drivers

add_library(nxp_device
    ${NXP}/device/system_MIMXRT1062.c
    ${NXP}/xip/fsl_flexspi_nor_boot.c
)
target_include_directories(nxp_device SYSTEM PUBLIC
    ${NXP}/xip
    ${CMAKE_CURRENT_LIST_DIR}/src/init/imxrt1062
)
target_compile_definitions(nxp_device PUBLIC
    XIP_EXTERNAL_FLASH=1
    XIP_BOOT_HEADER_ENABLE=1
)
target_compile_options(nxp_device PRIVATE -w)
target_link_libraries(nxp_device PUBLIC nxp_sdk)

# ------------------------------------------------------------------------------

set(AR4FW_WARNINGS -Wall -Wextra -Wshadow -Wundef -Wdouble-promotion -Wconversion)
set(LINKER_SCRIPT ${CMAKE_CURRENT_LIST_DIR}/src/init/imxrt1062/imxrt1062.ld)

# --------------------------------------------------------------------------
# hal: hardware abstraction layer

add_library(hal
    src/hal/hal.c
    src/hal/panic.c
)
target_include_directories(hal PUBLIC src/hal)
target_link_libraries(hal PRIVATE nxp_sdk)
target_compile_options(hal PRIVATE ${AR4FW_WARNINGS})

# --------------------------------------------------------------------------
# ar4fw: output binary

add_executable(ar4fw
    src/init/imxrt1062/startup_imxrt1062.s
    src/init/imxrt1062/flexspi_nor_config.c
    src/app/app.c
    src/app/main.c
)
target_link_libraries(ar4fw PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,hal,nxp_device>")
target_compile_options(ar4fw PRIVATE $<$<COMPILE_LANGUAGE:C>:${AR4FW_WARNINGS}>)
target_link_options(ar4fw PRIVATE
    -T${LINKER_SCRIPT}
    -Wl,-Map=$<TARGET_FILE_DIR:ar4fw>/ar4fw.map
    -Wl,--print-memory-usage
)
set_target_properties(ar4fw PROPERTIES
    SUFFIX .elf
    LINK_DEPENDS ${LINKER_SCRIPT}
)
add_custom_command(TARGET ar4fw POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:ar4fw> $<TARGET_FILE_DIR:ar4fw>/ar4fw.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:ar4fw>
    COMMENT "Generating ar4fw.hex"
)
