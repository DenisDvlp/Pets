# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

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
    # Sets the following variables:
    # - PICO_SDK_PATH
    # - PICO_TOOLCHAIN_PATH
    # - pioasm_DIR
    # - picotool_DIR
    include(${picoVscode})
endif()
# ====================================================================================
# PICO_PLATFORM can be inferred from PICO_BOARD if not explicitly set
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# Use the next configuration if you want to build for the host platform (PC)
# set(PICO_BOARD none CACHE STRING "Board type")
# set(PICO_PLATFORM host CACHE STRING "Build platform")

# Use fastest clock, if supported by the board
set(PICO_USE_FASTEST_SUPPORTED_CLOCK TRUE)

# Pull in Raspberry Pi Pico SDK (must be before project)
# Sets PICO_PLATFORM based on PICO_BOARD,
# specifically from the board header file from `pico_board_cmake_set` macro.
include(pico_sdk_import.cmake)

# Keep DWARF debug data out of Release ELF files; it does not reduce the flashed UF2 payload.
set(PICO_DEBUG_INFO_IN_RELEASE OFF CACHE BOOL "Include debug info in release builds" FORCE)
# Optimize Release code for size; disable C++ exceptions and RTTI when they are not used.
set(CMAKE_C_FLAGS_RELEASE "-Os -DNDEBUG" CACHE STRING "Release C flags" FORCE)
set(CMAKE_CXX_FLAGS_RELEASE "-Os -DNDEBUG -fno-exceptions -fno-rtti" CACHE STRING "Release C++ flags" FORCE)

project(sample C CXX ASM)

set(APP_NAME sample)

# FREERTOS: include FreeRTOS Kernel libraries
# The importing of FreeRTOS Kernel shall be done prior the `pico_sdk_init` call
# and before PICO_PLATFORM is set
set(FREERTOS_KERNEL_PATH D:/WORK/Projects/FreeRTOS-Kernel)
include(FreeRTOS_Kernel_import.cmake)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/src SRC_LIST)
add_executable(${APP_NAME} ${SRC_LIST})

pico_set_program_name(${APP_NAME} "${APP_NAME}")
pico_set_program_version(${APP_NAME} "0.1")

# Modify the below lines to enable/disable output over UART/USB
# This allows to see output over USB
pico_enable_stdio_uart(${APP_NAME} FALSE)
pico_enable_stdio_usb(${APP_NAME} TRUE)

# Add the standard library to the build
# pico_stdlib contains pico_runtime, hardware_gpio, hardware_uart and others
target_link_libraries(${APP_NAME}
    pico_stdlib
    hardware_spi
    hardware_pwm
    FreeRTOS-Kernel-Heap4
)


target_include_directories(${APP_NAME} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/src
)

# Produces .uf2, .hex, .bin, .map, .dis
pico_add_extra_outputs(${APP_NAME})

find_program(PICOTOOL_EXECUTABLE NAMES picotool HINTS "${picotool_DIR}")
add_custom_target(flash
    COMMAND "${PICOTOOL_EXECUTABLE}" load "$<TARGET_FILE:${APP_NAME}>" -fx
    DEPENDS ${APP_NAME}
    USES_TERMINAL
    VERBATIM
)
