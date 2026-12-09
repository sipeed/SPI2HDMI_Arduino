// SPDX-License-Identifier: MIT
// Arduino driver for the Sipeed SPI2HDMI module (4-wire SPI mode).
//
// The module looks like an ILI9341 SPI LCD to the MCU and outputs HDMI. It stores the picture
// itself, so the MCU needs no frame buffer. Signals are 3.3 V: do not connect 5 V boards directly.
#ifndef SPI2HDMI_H
#define SPI2HDMI_H

#include <Arduino.h>
#include <SPI.h>

enum s2h_mode_t : uint8_t {
  S2H_480P60 = 0,   // 640x480 at 60 Hz (power-on default)
  S2H_720P30 = 1,   // 1280x720 at 30 Hz; TVs accept it, some PC monitors do not
};

// Pixel formats. Sub-byte formats pack pixels MSB first; windows must start and end on a byte boundary.
enum s2h_format_t : uint8_t {
  S2H_RGB565 = 0x55,  // 2 bytes per pixel, high byte first
  S2H_RGB332 = 0x32,  // 1 byte per pixel
  S2H_PAL16  = 0x24,  // 4 bits per pixel, 16-entry palette (setPalette)
  S2H_GRAY4  = 0x14,  // 4 bits per pixel, 16 grey levels (setTint colours them)
  S2H_GRAY2  = 0x12,  // 2 bits per pixel
  S2H_MONO1  = 0x11,  // 1 bit per pixel
};

class SPI2HDMI {
 public:
  // cs, dc: any GPIO. rst: optional, -1 if RST is not connected. IO3 and TE may stay unconnected.
  SPI2HDMI(int8_t cs, int8_t dc, int8_t rst = -1, SPIClass &spi = SPI);

  // Call SPI.begin() first. Starts in 640x480, zoom 1, RGB565.
  void begin(uint32_t hz = 20000000);

  void setMode(s2h_mode_t mode);        // picture blanks briefly; zoom returns to the mode's smallest
  void erase();                         // blank the whole frame buffer (about 32 ms); setMode() and setZoom() call it
  bool setZoom(uint8_t zoom);           // 1, 2, 4, 8, 16 (720p: 2, 4, 8, 16). Canvas = output size / zoom
  void setFormat(s2h_format_t format);
  void setTint(uint8_t r, uint8_t g, uint8_t b);   // "white" of the grey and 1-bit formats
  void setPalette(const uint8_t rgb332[16]);       // colours of S2H_PAL16, one RGB332 byte each
  void invert(bool on);
  void display(bool on);

  uint16_t width() const { return _w; }
  uint16_t height() const { return _h; }
  uint8_t zoom() const { return _zoom; }

  // Raw pixel stream into a window, in the current format.
  void setWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
  void startWrite();                    // begins RAMWR; keeps CS low
  void write(uint8_t b);
  void write(const uint8_t *data, size_t n);
  void endWrite();
  void writePixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t n);

  // RGB565 helpers (format must be S2H_RGB565)
  void pushColors(const uint16_t *colors, size_t n);      // between startWrite() and endWrite()
  void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
  void fillScreen(uint16_t color) { fillRect(0, 0, _w, _h, color); }
  void drawPixel(uint16_t x, uint16_t y, uint16_t color) { fillRect(x, y, 1, 1, color); }
  static uint16_t color565(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
  static uint8_t color332(uint8_t r, uint8_t g, uint8_t b) { return (r & 0xE0) | ((g & 0xE0) >> 3) | (b >> 6); }

  void command(uint8_t cmd, const uint8_t *params = nullptr, size_t n = 0);

  /// Call after a narrow fill (width < 32 px) to let the FPGA drain its
  /// receive FIFO before the next draw.  Each row of a narrow window
  /// triggers a ~1-8 us HyperRAM flush; without this pause a tall narrow
  /// fill followed immediately by another draw can overflow the 512-byte
  /// FIFO and silently lose data.
  static void throttleNarrow(uint16_t w, uint16_t h);

 private:
  void select();
  void deselect();
  void updateSize();

  SPIClass *_spi;
  SPISettings _settings;
  int8_t _cs, _dc, _rst;
  uint8_t _mode, _zoom;
  uint16_t _w, _h;
};

#endif
