
# Pico 2 W

Wireless version was released on 25 November 2024

## Specs

- CPU: RP2350, 150 MHz, Dual-core Arm Cortex-M33 and Hazard3 RISC-V processor.
- On-chip cache: 16 Kb
- SRAM: 520 kb
- Flash memory: 4 Mb
- Bluetooth 5.2 (LE, Classic)
- WiFI 4 (802.11n, 2.4 GHz)
- 3 PIO blocks (12 state machines)
- 26 multi-function GPIO pins

## Types

- ptr: 4
- char: 1
- short:
- int: 4
- long: 4
- long long: 8
- float: 4
- double: 8
- long double: 8

## Tips

- LED is connected to `CYW43_WL_GPIO_LED_PIN`.
See https://github.com/raspberrypi/pico-examples/blob/master/pico_w/wifi/blink/picow_blink.c

# Build

1. The project depends on `FreeRTOS-Kernel` repo. Clone the repo and set its path to `FREERTOS_KERNEL_PATH` CMake variable.

    ```sh
    gh repo clone FreeRTOS/FreeRTOS-Kernel -- --recurse-submodules
    ```

2. Connect the board to the PC.

3. This step might be optional. Try it when the flashing step hasn't worked for you.
   Hold down the `BOOTSEL` button and reset the board.

4. Config and build the project then flash UF2 binary to the board

    ```sh
    cmake -G "Ninja Multi-Config" -S . -B build -DCMAKE_CONFIGURATION_TYPES="Debug;Release"
    cmake --build build --config Release --target flash
    ```

    To just build the project, do not specify the `flash` target. Then flash it separately.

    ```sh
    cmake --build build --config Release
    cmake --build build --config Release --target flash
    ```

5. Use serial port rate 115200 bps in "Serial Monitor" extension tab (ms-vscode.vscode-serial-monitor) to see the logs.
