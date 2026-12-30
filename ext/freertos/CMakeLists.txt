add_library(freertos_mimxrt1062 STATIC
    ${CMAKE_CURRENT_LIST_DIR}/list.c
    ${CMAKE_CURRENT_LIST_DIR}/queue.c
    ${CMAKE_CURRENT_LIST_DIR}/tasks.c
    ${CMAKE_CURRENT_LIST_DIR}/portable/GCC/ARM_CM7/r0p1/port.c
    ${CMAKE_CURRENT_LIST_DIR}/portable/MemMang/heap_4.c
)

target_include_directories(freertos_mimxrt1062 SYSTEM PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/include
    ${CMAKE_CURRENT_LIST_DIR}/portable/GCC/ARM_CM7/r0p1
)

target_compile_options(freertos_mimxrt1062 PRIVATE -w)
