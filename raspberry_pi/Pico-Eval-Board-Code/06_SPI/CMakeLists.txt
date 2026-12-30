cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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

include(pico_sdk_import.cmake)
project(Pico-ResTouch-X_X_code)
pico_sdk_init()

add_subdirectory(lib/config)
add_subdirectory(lib/lcd)
add_subdirectory(lib/font)
add_subdirectory(examples)

include_directories(examples)
include_directories(./lib/config)
include_directories(./lib/lcd)
include_directories(./lib/font)

add_executable(main
main.c
)

# enable usb output, disable uart output
pico_enable_stdio_usb(main 1)
pico_enable_stdio_uart(main 0)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(main)

target_link_libraries(main examples lcd font config pico_stdlib hardware_spi hardware_pwm)

find_program(PICOTOOL_EXECUTABLE NAMES picotool HINTS "${picotool_DIR}")
add_custom_target(flash
    COMMAND "${PICOTOOL_EXECUTABLE}" load "$<TARGET_FILE:main>" -fx
    DEPENDS main
    USES_TERMINAL
    VERBATIM
)
