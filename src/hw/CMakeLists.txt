add_library(hw_teensy41 STATIC
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/boot_header.c
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/debug_uart.c
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/flexspi_nor_config.c
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/hw.c
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/joint_feedback.c
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/led.c
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/startup_MIMXRT1062.S
    ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/stepper.c
)

target_include_directories(hw_teensy41 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/teensy41)

target_link_libraries(hw_teensy41 PRIVATE nxp_sdk)

target_compile_options(hw_teensy41 PRIVATE $<$<COMPILE_LANGUAGE:C>:${AR4FW_WARNINGS}>)

target_link_options(hw_teensy41 INTERFACE -T${CMAKE_CURRENT_LIST_DIR}/src/teensy41/imxrt1062.ld)

set_property(TARGET hw_teensy41 APPEND PROPERTY INTERFACE_LINK_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/src/teensy41/imxrt1062.ld)
