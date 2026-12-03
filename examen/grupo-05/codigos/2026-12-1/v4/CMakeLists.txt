cmake_minimum_required(VERSION 3.13)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode "${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake")
if(EXISTS "${picoVscode}")
    include("${picoVscode}")
endif()
# ====================================================================================

set(PICO_BOARD pico2_w CACHE STRING "Board type")
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(pico_sdk_import.cmake)
project(te_escucho_sonar_santiago LANGUAGES C CXX ASM)
pico_sdk_init()

add_executable(te_escucho_sonar_santiago
    main.cpp
    MPR121.cpp
    DFPlayer.cpp
    Sampler.cpp
)

target_link_libraries(te_escucho_sonar_santiago PRIVATE
    pico_stdlib
    hardware_adc
    hardware_i2c
    hardware_uart
)

target_compile_definitions(te_escucho_sonar_santiago PRIVATE
    PICO_STDIO_USB_CONNECTION_WITHOUT_DTR=1
)

pico_enable_stdio_usb(te_escucho_sonar_santiago 1)
pico_enable_stdio_uart(te_escucho_sonar_santiago 0)
pico_add_extra_outputs(te_escucho_sonar_santiago)
