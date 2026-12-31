/*****************************************************************************
 * | File      	:	LCD_Driver.c
 * | Author      :   Waveshare team
 * | Function    :	LCD Drive function
 * | Info        :
 *   Image scanning
 *      Please use progressive scanning to generate images or fonts
 *----------------
 * |	This version:   V1.0
 * | Date        :   2018-01-11
 * | Info        :   Basic version
 *
 ******************************************************************************/

/**************************Intermediate driver layer**************************/
#include "LCD_Driver.h"
#include <cstdint>
#include <initializer_list>

constexpr int PIN_DC = 8;
constexpr int PIN_CS = 9;

// Very important note about sending data to the display:.
// The display is connected to the board via 16-bit parallel interface
// internally, but we communicate using SPI. The board sends data when the CS
// pin is HIGH. This means that the CS shall be HIGH after each command or
// command with parameters. Command parameters shall be send as 16 bits (two
// bytes per parameter). However it is not strict if there is only one parameter
// required.

static void command(std::uint8_t cmd) {
  gpio_put(PIN_CS, false); // Select the display
  gpio_put(PIN_DC, false); // set command flag, false - command mode
  spi_write_blocking(SPI_PORT, &cmd, 1);
  gpio_put(PIN_CS, true); // Deselect the display
}

// Each data element should consist of two bytes - MSB and LSB.
// The display controller requires data to be sent in this format for proper
// interpretation.
static void command_write(std::uint8_t cmd,
                          std::initializer_list<std::uint8_t> data) {
  command(cmd);
  gpio_put(PIN_DC, true); // set data flag, true - data mode
  for (auto value : data) {
    gpio_put(PIN_CS, false);
    spi_write_blocking(SPI_PORT, &value, 1);
    gpio_put(PIN_CS, true); // Deselect the display
  }
}

// BIG question: why command_write requires CS pin to be HIGH every time, but
// command_write_all does not?
static void command_fill_color(std::uint16_t color, std::size_t count) {
  command(0x2C);
  gpio_put(PIN_DC, true);  // set data flag, true - data mode
  gpio_put(PIN_CS, false); // Select the display
  for (std::size_t i = 0; i < count; ++i) {
    std::uint8_t msb = (color >> 8) & 0xFF;
    std::uint8_t lsb = color & 0xFF;
    spi_write_blocking(SPI_PORT, &msb, 1);
    spi_write_blocking(SPI_PORT, &lsb, 1);
  }
  gpio_put(PIN_CS, true); // Deselect the display
}

static void command_read(std::uint8_t cmd, std::uint8_t *data,
                         std::size_t size) {
  command(cmd);
  gpio_put(PIN_CS, false); // Select the display
  gpio_put(PIN_DC, true);  // set data flag, true - data mode
  spi_read_blocking(SPI_PORT, 0, data, size);
  gpio_put(PIN_CS, true); // Deselect the display
}

template <std::size_t N>
static void command_read(std::uint8_t cmd, std::uint8_t (&data)[N]) {
  command_read(cmd, data, N);
}

LCD_DIS sLCD_DIS;
uint8_t id;
/*******************************************************************************
function:
        Hardware reset
*******************************************************************************/
static void LCD_Reset(void) {
  DEV_Digital_Write(LCD_RST_PIN, 1);
  Driver_Delay_ms(500);
  DEV_Digital_Write(LCD_RST_PIN, 0);
  Driver_Delay_ms(500);
  DEV_Digital_Write(LCD_RST_PIN, 1);
  Driver_Delay_ms(500);
}
void PWM_SetValue(uint16_t duty) {
  uint slice_num = pwm_gpio_to_slice_num(LCD_BKL_PIN);
  pwm_set_wrap(slice_num, 10000);
  pwm_set_chan_level(slice_num, PWM_CHAN_B, duty * 10);
  pwm_set_enabled(slice_num, true);
}
void LCD_SetBackLight(uint16_t value) { PWM_SetValue(value); }
/*******************************************************************************
function:
                Write register address and data
*******************************************************************************/
void LCD_WriteReg(uint8_t Reg) {
  DEV_Digital_Write(LCD_DC_PIN, 0);
  DEV_Digital_Write(LCD_CS_PIN, 0);
  SPI4W_Write_Byte(Reg);
  DEV_Digital_Write(LCD_CS_PIN, 1);
}

void LCD_WriteData(uint16_t Data) {
  if (LCD_2_8 == id) {
    DEV_Digital_Write(LCD_DC_PIN, 1);
    DEV_Digital_Write(LCD_CS_PIN, 0);
    SPI4W_Write_Byte((uint8_t)Data);
    DEV_Digital_Write(LCD_CS_PIN, 1);
  } else {
    DEV_Digital_Write(LCD_DC_PIN, 1);
    DEV_Digital_Write(LCD_CS_PIN, 0);
    SPI4W_Write_Byte(Data >> 8);
    SPI4W_Write_Byte(Data & 0XFF);
    DEV_Digital_Write(LCD_CS_PIN, 1);
  }
}

/*******************************************************************************
function:
                Write register data
*******************************************************************************/
static void LCD_Write_AllData(uint16_t Data, uint32_t DataLen) {
  uint32_t i;
  DEV_Digital_Write(LCD_DC_PIN, 1);
  DEV_Digital_Write(LCD_CS_PIN, 0);
  for (i = 0; i < DataLen; i++) {
    SPI4W_Write_Byte(Data >> 8);
    SPI4W_Write_Byte(Data & 0XFF);
  }
  DEV_Digital_Write(LCD_CS_PIN, 1);
}

/*******************************************************************************
function:
                Common register initialization
*******************************************************************************/
static void LCD_InitReg(void) {
  // Configure registers

  // INVON: включить инверсию содержания рамбуфера (ILI9488)
  command(0x21);

  // Настройка режима нормального питания контроллера
  command_write(
      0xC2, {
                0x33, // Параметры источников напряжения для нормального режима
            });

  // VCOM: настройка общего смещения напряжений матрицы
  command_write(
      0xC5,
      {
          0x00, // Младшая настройка VCOM для контроля DC-сдвига
          0x1E, // Основной параметр напряжения VCM в последовательности панели
          0x80, // Дополнительный параметр контроля VCM-регистра
          0x00, // NV memory programmed value
      });

  // Настройка частоты кадров в normal mode
  command_write(0xB1, {
                          0xB0, // 0xB0 = частота около 70 Гц, меньшее значение
                                // уменьшает частоту
                      });

  // MADCTL: выбор порядка битов и направления записи рамбуфера
  command_write(
      0x36,
      {
          0x28, // Для ILI9488: режим обмена осей и вертикальное расположение
      });

  // Позитивная секция 15-параметров коррекции гаммы ILI9488
  command_write(0xE0, {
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
  command_write(0xE1, {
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

  command_write(0x3A, {
                          0x55, // 18 bits/pixel: RGB565
                      });

  // Sleep OUT mode (exit power saving mode)
  // It is necessary to wait 120msec after sending Sleep Out command (when in
  // Sleep In Mode) before Sleep In command can be sent.
  command(0x11);

  // Требуемая пауза контроллера перед отправкой следующей команды
  sleep_ms(120);

  // Display OFF (turn off backlight)
  // command(0x28);

  // Display ON (turn on backlight)
  command(0x29);
}

/********************************************************************************
function:	Set the display scan and color transfer modes
parameter:
                Scan_dir   :   Scan direction
                Colorchose :   RGB or GBR color format
********************************************************************************/
void LCD_SetGramScanWay(LCD_SCAN_DIR Scan_dir) {
  uint8_t MemoryAccessReg_Data = 0; // addr:0x36
  uint8_t DisFunReg_Data = 0;       // addr:0xB6

  // Pico-ResTouch-LCD-3.5
  //  Gets the scan direction of GRAM
  switch (Scan_dir) {
  case L2R_U2D:
    /* Memory access control: MY = 0, MX = 0, MV = 0, ML = 0 */
    /* Display Function control: NN = 0, GS = 0, SS = 1, SM = 0	*/
    MemoryAccessReg_Data = 0x08;
    DisFunReg_Data = 0x22;
    break;
  case L2R_D2U:
    /* Memory access control: MY = 0, MX = 0, MV = 0, ML = 0 */
    /* Display Function control: NN = 0, GS = 1, SS = 1, SM = 0	*/
    MemoryAccessReg_Data = 0x08;
    DisFunReg_Data = 0x62;
    break;
  case R2L_U2D:
    /* Memory access control: MY = 0, MX = 0, MV = 0, ML = 0 */
    /* Display Function control: NN = 0, GS = 0, SS = 0, SM = 0	*/
    MemoryAccessReg_Data = 0x08;
    DisFunReg_Data = 0x02;
    break;
  case R2L_D2U:
    /* Memory access control: MY = 0, MX = 0, MV = 0, ML = 0 */
    /* Display Function control: NN = 0, GS = 1, SS = 0, SM = 0	*/
    MemoryAccessReg_Data = 0x08;
    DisFunReg_Data = 0x42;
    break;
  case U2D_L2R: // 0X2
    /* Memory access control: MY = 0, MX = 0, MV = 1, ML = 0 	X-Y Exchange*/
    /* Display Function control: NN = 0, GS = 0, SS = 1, SM = 0	*/
    MemoryAccessReg_Data = 0x28;
    DisFunReg_Data = 0x22;
    break;
  case U2D_R2L: // 0X6
    /* Memory access control: MY = 0, MX = 0, MV = 1, ML = 0 	X-Y Exchange*/
    /* Display Function control: NN = 0, GS = 0, SS = 0, SM = 0	*/
    MemoryAccessReg_Data = 0x28;
    DisFunReg_Data = 0x02;
    break;
  case D2U_L2R: // 0XA
    /* Memory access control: MY = 0, MX = 0, MV = 1, ML = 0 	X-Y Exchange*/
    /* Display Function control: NN = 0, GS = 1, SS = 1, SM = 0	*/
    MemoryAccessReg_Data = 0x28;
    DisFunReg_Data = 0x62;
    break;
  case D2U_R2L: // 0XE
    /* Memory access control: MY = 0, MX = 0, MV = 1, ML = 0 	X-Y Exchange*/
    /* Display Function control: NN = 0, GS = 1, SS = 0, SM = 0	*/
    MemoryAccessReg_Data = 0x28;
    DisFunReg_Data = 0x42;
    break;
  }

  // Get the screen scan direction
  sLCD_DIS.LCD_Scan_Dir = Scan_dir;

  // Get GRAM and LCD width and height
  // 480*320,horizontal default
  if (Scan_dir == L2R_U2D || Scan_dir == L2R_D2U || Scan_dir == R2L_U2D ||
      Scan_dir == R2L_D2U) {
    sLCD_DIS.LCD_Dis_Column = LCD_3_5_HEIGHT;
    sLCD_DIS.LCD_Dis_Page = LCD_3_5_WIDTH;
  } else {
    sLCD_DIS.LCD_Dis_Column = LCD_3_5_WIDTH;
    sLCD_DIS.LCD_Dis_Page = LCD_3_5_HEIGHT;
  }

  // Set the read / write scan direction of the frame memory

  command_write(0xB6, {0x00, DisFunReg_Data});

  command_write(0x36, {
                          MemoryAccessReg_Data,
                      });
}

/********************************************************************************
function:
        initialization
********************************************************************************/
void LCD_Init(LCD_SCAN_DIR LCD_ScanDir, uint16_t LCD_BLval) {

  LCD_Reset(); // Hardware reset

  LCD_InitReg(); // Set the initialization register

  if (LCD_BLval > 1000)
    LCD_BLval = 1000;
  LCD_SetBackLight(LCD_BLval);

  LCD_SetGramScanWay(
      LCD_ScanDir); // Set the display scan and color transfer modes
  Driver_Delay_ms(200);
}

/********************************************************************************
function:	Sets the start position and size of the display area
parameter:
        Xstart 	:   X direction Start coordinates
        Ystart  :   Y direction Start coordinates
        Xend    :   X direction end coordinates
        Yend    :   Y direction end coordinates
********************************************************************************/
void LCD_SetWindow(COLOR Color, POINT Xstart, POINT Ystart, POINT Xend,
                   POINT Yend) {

  // set the X coordinates
  command_write(0x2A, {static_cast<uint8_t>(Xstart >> 8),
                       static_cast<uint8_t>(Xstart & 0xFF),
                       static_cast<uint8_t>((Xend - 1) >> 8),
                       static_cast<uint8_t>((Xend - 1) & 0xFF)});

  // set the Y coordinates
  command_write(0x2B, {static_cast<uint8_t>(Ystart >> 8),
                       static_cast<uint8_t>(Ystart & 0xFF),
                       static_cast<uint8_t>((Yend - 1) >> 8),
                       static_cast<uint8_t>((Yend - 1) & 0xFF)});

  command_fill_color(Color, static_cast<std::size_t>(Xend - Xstart) *
                                static_cast<std::size_t>(Yend - Ystart));
}

/********************************************************************************
function:	Point (Xpoint, Ypoint) Fill the color
parameter:
        Xpoint :   The x coordinate of the point
        Ypoint :   The y coordinate of the point
        Color  :   Set the color
********************************************************************************/
void LCD_SetPointlColor(POINT Xpoint, POINT Ypoint, COLOR Color) {
  if ((Xpoint <= sLCD_DIS.LCD_Dis_Column) &&
      (Ypoint <= sLCD_DIS.LCD_Dis_Page)) {
    LCD_SetWindow(Color, Xpoint, Ypoint, Xpoint + 1, Ypoint + 1);
  }
}

/********************************************************************************
function:	Fill the area with the color
parameter:
        Xstart :   Start point x coordinate
        Ystart :   Start point y coordinate
        Xend   :   End point coordinates
        Yend   :   End point coordinates
        Color  :   Set the color
********************************************************************************/
void LCD_SetArealColor(POINT Xstart, POINT Ystart, POINT Xend, POINT Yend,
                       COLOR Color) {
  if ((Xend > Xstart) && (Yend > Ystart)) {
    LCD_SetWindow(Color, Xstart, Ystart, Xend, Yend);
  }
}

/********************************************************************************
function:
                        Clear screen
********************************************************************************/
void LCD_Clear(COLOR Color) {
  LCD_SetArealColor(0, 0, sLCD_DIS.LCD_Dis_Column, sLCD_DIS.LCD_Dis_Page,
                    Color);
}
