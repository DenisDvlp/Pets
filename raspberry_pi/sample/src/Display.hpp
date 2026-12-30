#pragma once

#include <cstdint>

static constexpr int displayWidth = 480;
static constexpr int displayHeight = 320;

class Display {
public:
  // Display dimentions.
  static constexpr int WIDTH = displayWidth;
  static constexpr int HEIGHT = displayHeight;
private:
  static constexpr int BITS_IN_BYTE = 8;
  static constexpr int BITS_PER_PIXEL = 18;
  static constexpr int BUF_SIZE = WIDTH * HEIGHT * BITS_PER_PIXEL / BITS_IN_BYTE;

  std::uint8_t buffer[BUF_SIZE];
public:
  Display();
  void init() const;
  void hardware_reset() const;
  void set_brightness(float brightness) const;
  void status() const;
  void update() const;
};
