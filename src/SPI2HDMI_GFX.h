// SPDX-License-Identifier: MIT
// Optional adapter: draw on the SPI2HDMI canvas with Adafruit_GFX (text, lines, shapes, bitmaps).
// Needs the "Adafruit GFX Library". Include this header instead of SPI2HDMI.h to use it.
#ifndef SPI2HDMI_GFX_H
#define SPI2HDMI_GFX_H

#include <Adafruit_GFX.h>
#include "SPI2HDMI.h"

class SPI2HDMI_GFX : public Adafruit_GFX {
 public:
  explicit SPI2HDMI_GFX(SPI2HDMI &display) : Adafruit_GFX(640, 480), _d(display) {}

  // Call after begin(), and again after every setMode() / setZoom(), to pick up the canvas size.
  void sync() {
    WIDTH = _width = (int16_t)_d.width();
    HEIGHT = _height = (int16_t)_d.height();
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x >= 0 && y >= 0 && x < _width && y < _height) _d.fillRect(x, y, 1, 1, color);
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (w <= 0 || h <= 0 || x >= _width || y >= _height) return;
    _d.fillRect(x, y, w, h, color);
  }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) override { fillRect(x, y, w, 1, color); }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t color) override { fillRect(x, y, 1, h, color); }
  void fillScreen(uint16_t color) override { _d.fillScreen(color); }

 private:
  SPI2HDMI &_d;
};

#endif
