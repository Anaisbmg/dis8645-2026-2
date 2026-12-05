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

# placa: Raspberry Pi Pico 2 W
# esto va ANTES de incluir pico_sdk_import.cmake
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# importa el Pico SDK (este archivo ya viene en el proyecto de wokwi)
include(pico_sdk_import.cmake)

# pico-extras es requerido para usar la biblioteca de audio (pico_audio_i2s)
# se necesita clona el repositorio en el home directory
if(NOT DEFINED PICO_EXTRAS_PATH)
    set(PICO_EXTRAS_PATH "$ENV{HOME}/pico-extras")
endif()

if(NOT EXISTS "${PICO_EXTRAS_PATH}/CMakeLists.txt")
    message(FATAL_ERROR
        "pico-extras not found at ${PICO_EXTRAS_PATH}. "
        "Please clone pico-extras or specify PICO_EXTRAS_PATH."
    )
endif()

include(${PICO_EXTRAS_PATH}/external/pico_extras_import.cmake)

project(proyecto3 C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

# main.cpp reemplaza al main.c (borrar main.c del proyecto)
# ili934x.cpp es la biblioteca de Darren Horrocks (sin modificar);
# sus fuentes FreeMono son solo .h y las incluye Pantallita.cpp
add_executable(proyecto3
  main.cpp
  BotonGrupo1.cpp
  Lucecita.cpp
  Pantallita.cpp
  ili934x.cpp
  Sonidito.cpp
)

# pico_stdlib trae printf y gpio; hardware_gpio por claridad
# hardware_spi es para la pantalla (spi0)
# pico_audio_i2s es para el audio (i2s)
target_link_libraries(proyecto3 pico_stdlib hardware_gpio hardware_spi pico_audio_i2s)

# monitor serial por UART0 (GP0 = TX, GP1 = RX), no por USB
pico_enable_stdio_uart(proyecto3 0)
pico_enable_stdio_usb(proyecto3 1)

pico_add_extra_outputs(proyecto3)
