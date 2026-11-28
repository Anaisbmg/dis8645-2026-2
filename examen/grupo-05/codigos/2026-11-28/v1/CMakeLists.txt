# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Board: Raspberry Pi Pico 2 W
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Copy pico_sdk_import.cmake from <pico-sdk>/external/ into this folder
# (the VS Code Raspberry Pi Pico extension does this for you when you create a project)
include(pico_sdk_import.cmake)

project(mpr121_led C CXX ASM)

pico_sdk_init()

add_executable(mpr121_led main.cpp)

target_link_libraries(mpr121_led
    pico_stdlib
    hardware_i2c
)

# Serial output over USB (use the Serial Monitor at any baud rate)
pico_enable_stdio_usb(mpr121_led 1)
pico_enable_stdio_uart(mpr121_led 0)

pico_add_extra_outputs(mpr121_led)
