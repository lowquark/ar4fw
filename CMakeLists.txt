cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi.cmake)
endif()

project(ar4fw LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(AR4FW_WARNINGS -Wall -Wextra -Wshadow -Wundef -Wdouble-promotion -Wconversion)

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/ext/nxp)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/ext/freertos)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/src/hw)
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/src/app)
