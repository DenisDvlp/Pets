#include "Display.hpp"

#include <hardware/spi.h>
#include <hardware/pwm.h>
#include <pico/stdlib.h>

#include <initializer_list>

// Display driver for ILI9488
// Check ILI9488_Data_Sheet_100.pdf

// Pin configuration.
auto SPI_PORT = spi1;

constexpr int PIN_DC = 8;
constexpr int PIN_CS = 9;
constexpr int SPI_PIN_MOSI = 11;
constexpr int SPI_PIN_MISO = 12;
constexpr int SPI_PIN_CLK = 10;

constexpr int PIN_RESET = 15;
constexpr int PIN_BACKLIGHT = 13;


inline static void command(std::uint8_t cmd) {
  gpio_put(PIN_DC, false); // set command flag, false - command mode
  spi_write_blocking(SPI_PORT, &cmd, 1);
}

// Each data element should consist of two bytes - MSB and LSB.
// The display controller requires data to be sent in this format for proper interpretation.
inline static void command(std::uint8_t cmd, std::initializer_list<std::uint8_t> data) {
  command(cmd);
  gpio_put(PIN_DC, true); // set data flag, true - data mode
  spi_write_blocking(SPI_PORT, data.begin(), data.size());
}

Display::Display() {}

void Display::hardware_reset() const {
	gpio_put(PIN_RESET, true);
  sleep_ms(500);
	gpio_put(PIN_RESET, false);
  sleep_ms(500);
	gpio_put(PIN_RESET, true);
  sleep_ms(500);
}

void Display::init() const {
  // Initialize pins

  spi_init(SPI_PORT, 5000000);

  gpio_init(PIN_DC);
  gpio_init(PIN_CS);
  gpio_init(PIN_RESET);

  gpio_set_dir(PIN_DC, GPIO_OUT);
  gpio_set_dir(PIN_CS, GPIO_OUT);
  gpio_set_dir(PIN_RESET, GPIO_OUT);

  gpio_set_function(SPI_PIN_MOSI, GPIO_FUNC_SPI);
  gpio_set_function(SPI_PIN_MISO, GPIO_FUNC_SPI);
  gpio_set_function(SPI_PIN_CLK, GPIO_FUNC_SPI);
  gpio_set_function(PIN_BACKLIGHT, GPIO_FUNC_PWM);

  // Reset the display

  hardware_reset();

  // Configure registers

	gpio_put(PIN_CS, false); // Select the display

  // INVON: включить инверсию содержания рамбуфера (ILI9488)
  command(0x21);

  // Настройка режима нормального питания контроллера
  command(0xC2, {
    0, 0x33, // Параметры источников напряжения для нормального режима
  });

  // VCOM: настройка общего смещения напряжений матрицы
  command(0xC5, {
    0, 0x00, // Младшая настройка VCOM для контроля DC-сдвига
    0, 0x1E, // Основной параметр напряжения VCM в последовательности панели
    0, 0x80, // Дополнительный параметр контроля VCM-регистра
  });

  // Настройка частоты кадров в normal mode
  command(0xB1, {
    0, 0x80, // 0xB0 = частота около 70 Гц, меньшее значение уменьшает частоту
  });

  // MADCTL: выбор порядка битов и направления записи рамбуфера
  command(0x36, {
    0, 0x08, // Для ILI9488: режим обмена осей и вертикальное расположение
  });

  // Позитивная секция 15-параметров коррекции гаммы ILI9488
  command(0xE0, {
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
  command(0xE1, {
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

  // COLMOD: формат и глубина одного пикселя в RAM
  command(0x3A, {
    0, 0x55, // 16 бит/пиксел: RGB565
  });

  // SLPOUT: выход из режима сна
  command(0x11);

  // Требуемая пауза контроллера перед включением дисплея
  sleep_ms(120);

  // DISPON: включить показ RAM-контента на LCD
  command(0x29);

  // Set the backlight brightness using PWM
  set_brightness(1.0f);

  // Set the read / write scan direction of the frame memory
  command(0xB6, {
    0, 0,
    0, 0x22,
    0, 0,
  });

	gpio_put(PIN_CS, true); // Deselect the display

  // Требуемая пауза контроллера после изменения яркости подсветки
  sleep_ms(200);

}

void Display::set_brightness(float brightness) const {
  constexpr std::uint16_t max_wrap_value = 10000;

  const auto slice_num = pwm_gpio_to_slice_num(PIN_BACKLIGHT);
  pwm_set_wrap(slice_num, max_wrap_value);
  pwm_set_gpio_level(PIN_BACKLIGHT, static_cast<std::uint16_t>(brightness * max_wrap_value));
  pwm_set_enabled(slice_num, true);
}
