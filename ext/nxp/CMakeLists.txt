add_library(nxp_sdk STATIC
    ${CMAKE_CURRENT_LIST_DIR}/device/system_MIMXRT1062.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_cache.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_clock.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_common.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_common_arm.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_dmamux.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_edma.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_enc.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_flexpwm.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_gpio.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_gpt.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_lpi2c.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_lpspi.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_lpuart.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_pit.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_qtmr.c
    ${CMAKE_CURRENT_LIST_DIR}/drivers/fsl_xbara.c
)

target_include_directories(nxp_sdk SYSTEM PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/CMSIS/Include
    ${CMAKE_CURRENT_LIST_DIR}/device
    ${CMAKE_CURRENT_LIST_DIR}/device/periph
    ${CMAKE_CURRENT_LIST_DIR}/drivers
)

target_compile_definitions(nxp_sdk PUBLIC
    CPU_MIMXRT1062DVJ6A
)

target_compile_options(nxp_sdk PRIVATE -w)
