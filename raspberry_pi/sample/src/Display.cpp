#include "Display.hpp"

#include <hardware/spi.h>
#include <hardware/pwm.h>
#include <pico/stdlib.h>

#include <initializer_list>

// Display driver for ILI9488
// Check ILI9488_Data_Sheet_100.pdf

// Pin configuration.
#define SPI_PORT spi1

constexpr int PIN_DC = 8;
constexpr int PIN_CS = 9;
constexpr int SPI_PIN_CLK = 10;
constexpr int SPI_PIN_MOSI = 11;
constexpr int SPI_PIN_MISO = 12;

constexpr int PIN_BACKLIGHT = 13;
constexpr int PIN_RESET = 15;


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

  spi_init(SPI_PORT, 1000000); // 1 MHz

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

	gpio_put(PIN_CS, false); // Select the display

  // INVON: включить инверсию содержания рамбуфера (ILI9488)
  command(0x21);

  // Настройка режима нормального питания контроллера
  command(0xC2, {
    0x33, // Параметры источников напряжения для нормального режима
  });

  // VCOM: настройка общего смещения напряжений матрицы
  command(0xC5, {
    0x00, // Младшая настройка VCOM для контроля DC-сдвига
    0x1E, // Основной параметр напряжения VCM в последовательности панели
    0x80, // Дополнительный параметр контроля VCM-регистра
    0x00, // NV memory programmed value
  });

  // Настройка частоты кадров в normal mode
  command(0xB1, {
    0xB0, // 0xB0 = частота около 70 Гц, меньшее значение уменьшает частоту
    0x00, // RTNA [4:0]
  });

  // MADCTL: выбор порядка битов и направления записи рамбуфера
  command(0x36, {
    0x28, // Для ILI9488: режим обмена осей и вертикальное расположение
  });

  // Позитивная секция 15-параметров коррекции гаммы ILI9488
  command(0xE0, {
    0x00,
    0x13,
    0x18,
    0x04,
    0x0F,
    0x06,
    0x3A,
    0x56,
    0x4D,
    0x03,
    0x0A,
    0x06,
    0x30,
    0x3E,
    0x0F,
  });

  // Негативная секция 15-параметров коррекции гаммы ILI9488
  command(0xE1, {
    0x00,
    0x13,
    0x18,
    0x01,
    0x11,
    0x06,
    0x38,
    0x34,
    0x4D,
    0x06,
    0x0D,
    0x0B,
    0x31,
    0x37,
    0x0F,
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
  command(0x3A, {
    0x55, // 18 bits/pixel: RGB565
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
  sleep_ms(120);

  // Display OFF (turn off backlight)
  // command(0x28);

  // Display ON (turn on backlight)
  command(0x29);

  // Set the backlight brightness using PWM
  set_brightness(1.0f);

  // Set the read / write scan direction of the frame memory
  command(0xB6, {
    0x00,
    0x22,
    0x00,
  });

  // MADCTL: выбор порядка битов и направления записи рамбуфера
  command(0x36, {
    0x08, // Для ILI9488: режим обмена осей и вертикальное расположение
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

#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t raw;                     /* Полное 32-битное слово D[31:0] */

    uint8_t  booster_voltage_on;      /* D31: 0 = OFF, 1 = ON */
    uint8_t  row_addr_order;          /* D30: 0 = Top->Bottom, 1 = Bottom->Top */
    uint8_t  col_addr_order;          /* D29: 0 = Left->Right, 1 = Right->Left */
    uint8_t  row_col_exchange;        /* D28: 0 = Normal, 1 = Reverse */
    uint8_t  vertical_refresh;        /* D27: 0 = Top->Bottom, 1 = Bottom->Top */
    uint8_t  rgb_bgr_order;           /* D26: 0 = RGB, 1 = BGR */
    uint8_t  horiz_refresh_order;     /* D25: 0 = Left->Right, 1 = Right->Left */
    uint8_t  reserved_d24_d23;        /* D24..D23: в таблице не заданы */
    uint8_t  pixel_format;            /* D22..D20: 101=16-bit, 110=18-bit, 111=24-bit */
    uint8_t  idle_mode_on;            /* D19: 0 = OFF, 1 = ON */
    uint8_t  partial_mode_on;         /* D18: 0 = OFF, 1 = ON */
    uint8_t  sleep_out;               /* D17: 0 = Sleep IN, 1 = Sleep OUT */
    uint8_t  display_normal_mode_on;  /* D16: 0 = OFF, 1 = ON */
    uint8_t  vertical_scrolling_on;   /* D15: 0 = OFF, 1 = ON */
    uint8_t  reserved_d14;            /* D14: в таблице не задан */
    uint8_t  inversion_on;            /* D13: 0 = OFF, 1 = ON */
    uint8_t  reserved_d12_d11;        /* D12..D11: в таблице не заданы */
    uint8_t  display_on;              /* D10: 0 = OFF, 1 = ON */
    uint8_t  tearing_effect_line_on;  /* D9:  0 = OFF, 1 = ON */
    uint8_t  gamma_curve_selection;   /* D8..D6: 000 = GC0 */
    uint8_t  tearing_effect_line_mode;/* D5:  0 = Mode 1 (V-Blanking), 1 = Mode 2 (H+V-Blanking) */
    uint8_t  reserved_d4_d0;          /* D4..D0: void / не заданы */
} ili9488_rddst_t;

static inline ili9488_rddst_t ili9488_rddst_from_u32(uint32_t raw) {
    ili9488_rddst_t s = {0};
    s.raw                      = raw;
    s.booster_voltage_on       = (raw >> 31) & 0x1u;
    s.row_addr_order           = (raw >> 30) & 0x1u;
    s.col_addr_order           = (raw >> 29) & 0x1u;
    s.row_col_exchange         = (raw >> 28) & 0x1u;
    s.vertical_refresh         = (raw >> 27) & 0x1u;
    s.rgb_bgr_order            = (raw >> 26) & 0x1u;
    s.horiz_refresh_order      = (raw >> 25) & 0x1u;
    s.reserved_d24_d23         = (raw >> 23) & 0x3u;
    s.pixel_format             = (raw >> 20) & 0x7u;
    s.idle_mode_on             = (raw >> 19) & 0x1u;
    s.partial_mode_on          = (raw >> 18) & 0x1u;
    s.sleep_out                = (raw >> 17) & 0x1u;
    s.display_normal_mode_on   = (raw >> 16) & 0x1u;
    s.vertical_scrolling_on    = (raw >> 15) & 0x1u;
    s.reserved_d14             = (raw >> 14) & 0x1u;
    s.inversion_on             = (raw >> 13) & 0x1u;
    s.reserved_d12_d11         = (raw >> 11) & 0x3u;
    s.display_on               = (raw >> 10) & 0x1u;
    s.tearing_effect_line_on   = (raw >> 9)  & 0x1u;
    s.gamma_curve_selection    = (raw >> 6)  & 0x7u;
    s.tearing_effect_line_mode = (raw >> 5)  & 0x1u;
    s.reserved_d4_d0           = raw & 0x1Fu;
    return s;
}

static const char *ili9488_pixel_fmt_str(uint8_t fmt) {
    switch (fmt) {
        case 0b101: return "16-bit/pixel";
        case 0b110: return "18-bit/pixel";
        case 0b111: return "24-bit/pixel";
        default:    return "Reserved/Other";
    }
}

void ili9488_print_rddst(const ili9488_rddst_t& s) {
    printf("RAW (D31..D0)        : 0x%08lX\n", (unsigned long)s.raw);
    printf("Booster voltage (D31) : %s\n", s.booster_voltage_on ? "ON" : "OFF");
    printf("Row addr order  (D30) : %s\n", s.row_addr_order ? "Bottom to Top" : "Top to Bottom");
    printf("Col addr order  (D29) : %s\n", s.col_addr_order ? "Right to Left" : "Left to Right");
    printf("Row/col exch    (D28) : %s\n", s.row_col_exchange ? "Reverse" : "Normal");
    printf("Vertical ref    (D27) : %s\n", s.vertical_refresh ? "Bottom to Top" : "Top to Bottom");
    printf("RGB/BGR order   (D26) : %s\n", s.rgb_bgr_order ? "BGR" : "RGB");
    printf("Horiz ref order (D25) : %s\n", s.horiz_refresh_order ? "Right to Left" : "Left to Right");
    printf("Reserved D24..D23     : 0x%X\n", s.display_normal_mode_on);
    printf("Pixel fmt (D22..D20)  : %s (%u)\n", ili9488_pixel_fmt_str(s.pixel_format), s.pixel_format);
    printf("Idle mode       (D19) : %s\n", s.idle_mode_on ? "ON" : "OFF");
    printf("Partial mode    (D18) : %s\n", s.partial_mode_on ? "ON" : "OFF");
    printf("Sleep mode      (D17) : %s\n", s.sleep_out ? "Sleep OUT" : "Sleep IN");
    printf("Normal mode     (D16) : %s\n", s.display_normal_mode_on ? "ON" : "OFF");
    printf("Vertical scroll (D15) : %s\n", s.vertical_scrolling_on ? "ON" : "OFF");
    printf("Reserved D14          : %u\n", s.reserved_d14);
    printf("Inversion       (D13) : %s\n", s.inversion_on ? "ON" : "OFF");
    printf("Reserved D12..D11     : 0x%X\n", s.reserved_d12_d11);
    printf("Display         (D10) : %s\n", s.display_on ? "ON" : "OFF");
    printf("TE line         (D9)  : %s\n", s.tearing_effect_line_on ? "ON" : "OFF");
    printf("Gamma curve (D8..D6)  : %s (%u)\n",
           s.gamma_curve_selection == 0 ? "GC0" : "Other/Reserved",
           s.gamma_curve_selection);
    printf("TE line mode (D5)     : %s\n",
           s.tearing_effect_line_mode ? "Mode 2 (H+V-Blanking)" : "Mode 1 (V-Blanking only)");
    printf("Reserved D4..D0       : 0x%02X\n", s.reserved_d4_d0);
}

void Display::status() const {

	gpio_put(PIN_CS, false); // Select the display

  gpio_put(PIN_DC, false); // set command flag, false - command mode
  uint8_t cmd_id = 0xDC;
	spi_write_blocking(SPI_PORT, &cmd_id, 1);

  gpio_put(PIN_DC, true); // set command flag, true - data mode
  uint8_t id[2] = {0};
	spi_read_blocking(SPI_PORT, 0, id, 2);

  gpio_put(PIN_DC, false); // set command flag, false - command mode
  uint8_t cmd = 0x09;
  spi_write_blocking(SPI_PORT, &cmd, 1);

  //gpio_put(PIN_DC, true); // set command flag, true - data mode
  uint8_t p[5] = {0};
  spi_read_blocking(SPI_PORT, 0, p, 5);


	gpio_put(PIN_CS, true); // Deselect the display

  printf("id: 0x%08lX\n", (unsigned long)id[0]);
  printf("id: 0x%08lX\n", (unsigned long)id[1]);

  printf("p1: 0x%08lX\n", (unsigned long)p[0]);
  printf("p2: 0x%08lX\n", (unsigned long)p[1]);
  printf("p3: 0x%08lX\n", (unsigned long)p[2]);
  printf("p4: 0x%08lX\n", (unsigned long)p[3]);
  printf("p5: 0x%08lX\n", (unsigned long)p[4]);
  // uint32_t status = ((uint32_t)p2_d31_24 << 24) |
  //                  ((uint32_t)p3_d23_16 << 16) |
  //                  ((uint32_t)p4_d15_8  << 8)  |
  //                  ((uint32_t)p5_d7_0);
  // gpio_put(PIN_DC, true); // set data flag, true - data mode

  // auto status_struct = ili9488_rddst_from_u32(status);
  // ili9488_print_rddst(status_struct);
}
