#include "Display.hpp"

#include <hardware/spi.h>
#include <hardware/pwm.h>
#include <pico/stdlib.h>

#include <initializer_list>

// Display driver for ILI9488
// Check ILI9488_Data_Sheet_100.pdf

// Pin configuration.
#define SPI_PORT spi1

constexpr int SPI_BAUDRATE = 70000000; // 70 MHz

constexpr int PIN_DC = 8;
constexpr int PIN_CS = 9;
constexpr int SPI_PIN_CLK = 10;
constexpr int SPI_PIN_MOSI = 11;
constexpr int SPI_PIN_MISO = 12;

constexpr int PIN_BACKLIGHT = 13;
constexpr int PIN_RESET = 15;

// Very important note about sending data to the display:.
// The display is connected to the board via 16-bit parallel interface internally, but we communicate using 8-bit SPI.
// The board sends data when the CS pin is HIGH.
// This means the CS pin shall be HIGH after:
// - each command;
// - each command parameter.
// Command parameters shall be send as 16 bits (two bytes per parameter).

static void command(std::uint8_t cmd) {
	gpio_put(PIN_CS, false); // Select the display
  gpio_put(PIN_DC, false); // set command flag, false - command mode
  spi_write_blocking(SPI_PORT, &cmd, 1);
	gpio_put(PIN_CS, true); // Deselect the display
}

static void command_with_params(std::uint8_t cmd, std::initializer_list<std::uint8_t> data) {
  command(cmd);
  gpio_put(PIN_DC, true); // set data flag, true - data mode
  for (auto it = data.begin(); it != data.end(); it += 2) {
    gpio_put(PIN_CS, false); // Select the display
    spi_write_blocking(SPI_PORT, &*it, 1);
    spi_write_blocking(SPI_PORT, &*(it + 1), 1);
    gpio_put(PIN_CS, true); // Deselect the display
  }
}

// BIG question: why command_with_params requires CS pin to be HIGH every time, but command_with_params_all does not?
static void command_with_params_all(std::uint8_t cmd, std::uint16_t data, std::size_t size) {
  command(cmd);
  gpio_put(PIN_DC, true); // set data flag, true - data mode
  gpio_put(PIN_CS, false); // Select the display
  for (std::size_t i = 0; i < size; ++i) {
    std::uint8_t msb = (data >> 8) & 0xFF;
    std::uint8_t lsb = data & 0xFF;
    spi_write_blocking(SPI_PORT, &msb, 1);
    spi_write_blocking(SPI_PORT, &lsb, 1);
  }
  gpio_put(PIN_CS, true); // Deselect the display
}

static void command_read(std::uint8_t cmd, std::uint8_t* data, std::size_t size) {
  command(cmd);
  gpio_put(PIN_CS, false); // Select the display
  gpio_put(PIN_DC, true); // set data flag, true - data mode
  spi_read_blocking(SPI_PORT, 0, data, size);
  gpio_put(PIN_CS, true); // Deselect the display
}

template<std::size_t N>
static void command_read(std::uint8_t cmd, std::uint8_t (&data)[N]) {
  command_read(cmd, data, N);
}

Display::Display() {}

void Display::hardware_reset() const {
	gpio_put(PIN_RESET, true);
  sleep_ms(5);
	gpio_put(PIN_RESET, false);
  sleep_ms(20);
	gpio_put(PIN_RESET, true);
  sleep_ms(150);
}

void Display::init() const {
  // Initialize pins

  spi_init(SPI_PORT, SPI_BAUDRATE);

  gpio_init(PIN_DC);
  gpio_init(PIN_CS);
  gpio_init(PIN_RESET);

  gpio_set_dir(PIN_DC, GPIO_OUT);
  gpio_set_dir(PIN_CS, GPIO_OUT);
  gpio_set_dir(PIN_RESET, GPIO_OUT);

  gpio_set_function(SPI_PIN_CLK, GPIO_FUNC_SPI);
  gpio_set_function(SPI_PIN_MOSI, GPIO_FUNC_SPI);
  gpio_set_function(SPI_PIN_MISO, GPIO_FUNC_SPI);
  gpio_set_function(PIN_BACKLIGHT, GPIO_FUNC_PWM);

  // Reset the display

  hardware_reset();

  // Configure registers

  // INVON: включить инверсию содержания рамбуфера (ILI9488)
  command(0x21);

  // Настройка режима нормального питания контроллера
  command_with_params(0xC2, {
    0, 0x33, // Параметры источников напряжения для нормального режима
  });

  // VCOM: настройка общего смещения напряжений матрицы
  command_with_params(0xC5, {
    0, 0x00, // Младшая настройка VCOM для контроля DC-сдвига
    0, 0x1E, // Основной параметр напряжения VCM в последовательности панели
    0, 0x80, // Дополнительный параметр контроля VCM-регистра
    0, 0x00, // NV memory programmed value
  });

  // Настройка частоты кадров в normal mode
  command_with_params(0xB1, {
    0, 0xB0, // 0xB0 = частота около 70 Гц, меньшее значение уменьшает частоту
  });

  // MADCTL: выбор порядка битов и направления записи рамбуфера
  command_with_params(0x36, {
    0, 0x28, // Для ILI9488: режим обмена осей и вертикальное расположение
  });


  // Позитивная секция 15-параметров коррекции гаммы ILI9488
  command_with_params(0xE0, {
    0, 0x00,
    0, 0x13,
    0, 0x18,
    0, 0x04,
    0, 0x0F,
    0, 0x06,
    0, 0x3A,
    0, 0x56,
    0, 0x4D,
    0, 0x03,
    0, 0x0A,
    0, 0x06,
    0, 0x30,
    0, 0x3E,
    0, 0x0F,
  });

  // Негативная секция 15-параметров коррекции гаммы ILI9488
  command_with_params(0xE1, {
    0, 0x00,
    0, 0x13,
    0, 0x18,
    0, 0x01,
    0, 0x11,
    0, 0x06,
    0, 0x38,
    0, 0x34,
    0, 0x4D,
    0, 0x06,
    0, 0x0D,
    0, 0x0B,
    0, 0x31,
    0, 0x37,
    0, 0x0F,
  });

  // Interface Pixel Format
  // Param: X---X--- (DPI [2:0] | DBI [2:0])
  // DPI RGB Interface Format | DBI MCU Interface Format
  // | 0 0 0 | Reserved       | 0 0 0 | Reserved
  // | 0 0 1 | Reserved       | 0 0 1 | 3 bits/pixel (8 color)
  // | 0 1 0 | Reserved       | 0 1 0 | Reserved
  // | 0 1 1 | Reserved       | 0 1 1 | Reserved
  // | 1 0 0 | Reserved       | 1 0 0 | Reserved
  // | 1 0 1 | 16 bits/pixel  | 1 0 1 | 16 bits / pixel RGB565
  // | 1 1 0 | 18 bits/pixel  | 1 1 0 | 18 bits / pixel RGB666
  // | 1 1 1 | 24 bits/pixel  | 1 1 1 | 24 bits / pixel RGB888
  //
  // Note: This exact display uses hardware pins IM (1,1,1)
  // Tha means it only supports DBI Type C interface: 8/16/18 bits per pixel
  //
  command_with_params(0x3A, {
    0, 0x55, // 18 bits/pixel: RGB565
  });

  // Sleep IN mode (enter power saving mode)
  // It is necessary to wait 120msec after sending the Sleep In
  // command (when in the Sleep Out mode) before the Sleep Out command can be sent
  // command(0x10);

  // Sleep OUT mode (exit power saving mode)
  // It is necessary to wait 120msec after sending Sleep Out command (when in Sleep In
  // Mode) before Sleep In command can be sent.
  command(0x11);

  // Требуемая пауза контроллера перед отправкой следующей команды
  sleep_ms(5);

  // Display OFF (turn off backlight)
  // command(0x28);

  // Display ON (turn on backlight)
  command(0x29);

  // Set the backlight brightness using PWM
  set_brightness(1.0f);

  // Set the read / write scan direction of the frame memory
  command_with_params(0xB6, {
    0, 0x0,
    0, 0x62,
  });
}

void Display::set_brightness(float brightness) const {
  constexpr std::uint16_t max_wrap_value = 10000;

  const auto slice_num = pwm_gpio_to_slice_num(PIN_BACKLIGHT);
  pwm_set_wrap(slice_num, max_wrap_value);
  pwm_set_gpio_level(PIN_BACKLIGHT, static_cast<std::uint16_t>(brightness * max_wrap_value));
  pwm_set_enabled(slice_num, true);
}

#include <stdio.h>

void Display::status() const {
  uint8_t id[2] = {0};
  command_read(0xDC, id);

  uint8_t p[5] = {0};
  command_read(0x09, p);

  printf("id: 0x%08lX\n", (unsigned long)id[0]);
  printf("id: 0x%08lX\n", (unsigned long)id[1]);

  printf("p1: 0x%08lX\n", (unsigned long)p[0]);
  printf("p2: 0x%08lX\n", (unsigned long)p[1]);
  printf("p3: 0x%08lX\n", (unsigned long)p[2]);
  printf("p4: 0x%08lX\n", (unsigned long)p[3]);
  printf("p5: 0x%08lX\n", (unsigned long)p[4]);
}
