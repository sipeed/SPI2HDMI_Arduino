// SPDX-License-Identifier: MIT
#include "SPI2HDMI.h"

SPI2HDMI::SPI2HDMI(int8_t cs, int8_t dc, int8_t rst, SPIClass &spi)
    : _spi(&spi), _cs(cs), _dc(dc), _rst(rst), _mode(S2H_480P60), _zoom(1), _w(640), _h(480) {}

void SPI2HDMI::select() {
  _spi->beginTransaction(_settings);
  digitalWrite(_cs, LOW);
}

void SPI2HDMI::deselect() {
  digitalWrite(_cs, HIGH);
  _spi->endTransaction();
}

void SPI2HDMI::command(uint8_t cmd, const uint8_t *params, size_t n) {
  select();
  digitalWrite(_dc, LOW);
  _spi->transfer(cmd);
  digitalWrite(_dc, HIGH);
  while (n--) _spi->transfer(*params++);
  deselect();
}

void SPI2HDMI::begin(uint32_t hz) {
  _settings = SPISettings(hz, MSBFIRST, SPI_MODE0);
  pinMode(_cs, OUTPUT);
  digitalWrite(_cs, HIGH);
  pinMode(_dc, OUTPUT);
  digitalWrite(_dc, HIGH);
  if (_rst >= 0) {             // IO3 must be low or floating here: that selects 4-wire SPI
    pinMode(_rst, OUTPUT);
    digitalWrite(_rst, LOW);
    delay(5);
    digitalWrite(_rst, HIGH);
    delay(20);
  } else {
    command(0x01);             // SWRESET
    delay(5);
  }
  _mode = S2H_480P60;
  _zoom = 1;
  updateSize();
  setFormat(S2H_RGB565);
  display(true);
}

void SPI2HDMI::updateSize() {
  _w = (_mode == S2H_720P30 ? 1280 : 640) / _zoom;
  _h = (_mode == S2H_720P30 ? 720 : 480) / _zoom;
}

void SPI2HDMI::setMode(s2h_mode_t mode) {
  uint8_t p = mode;
  command(0x8B, &p, 1);
  delay(50);                   // the video clock re-locks
  _mode = mode;
  _zoom = mode == S2H_720P30 ? 2 : 1;
  updateSize();
  erase();
}

void SPI2HDMI::erase() {
  uint8_t p = 1;
  command(0x8C, &p, 1);        // the module blanks its frame buffer; takes up to two frames
  delay(32);
}

bool SPI2HDMI::setZoom(uint8_t zoom) {
  uint8_t shift = 0;
  while (shift < 5 && (1 << shift) != zoom) shift++;
  if (shift > 4 || (_mode == S2H_720P30 && shift == 0)) return false;
  uint8_t code = _mode == S2H_720P30 ? shift - 1 : shift;   // 720p counts from 2x
  command(0x88, &code, 1);
  _zoom = zoom;
  updateSize();
  erase();                     // the old picture would show at the new zoom otherwise
  return true;
}

void SPI2HDMI::setFormat(s2h_format_t format) {
  uint8_t p = format;
  command(0x3A, &p, 1);
}

void SPI2HDMI::setTint(uint8_t r, uint8_t g, uint8_t b) {
  uint8_t p[3] = {r, g, b};
  command(0x89, p, 3);
}

void SPI2HDMI::setPalette(const uint8_t rgb332[16]) { command(0x8A, rgb332, 16); }
void SPI2HDMI::invert(bool on) { command(on ? 0x21 : 0x20); }
void SPI2HDMI::display(bool on) { command(on ? 0x29 : 0x28); }

void SPI2HDMI::setWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  uint16_t x1 = x + w - 1, y1 = y + h - 1;
  uint8_t c[4] = {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x1 >> 8), (uint8_t)x1};
  uint8_t r[4] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y1 >> 8), (uint8_t)y1};
  command(0x2A, c, 4);
  command(0x2B, r, 4);
}

void SPI2HDMI::startWrite() {
  select();
  digitalWrite(_dc, LOW);
  _spi->transfer(0x2C);        // RAMWR
  digitalWrite(_dc, HIGH);
}

void SPI2HDMI::write(uint8_t b) { _spi->transfer(b); }

void SPI2HDMI::write(const uint8_t *data, size_t n) {
#if defined(ESP32) || defined(ESP8266)
  _spi->writeBytes(data, n);   // does not overwrite the buffer and uses the FIFO
#else
  while (n--) _spi->transfer(*data++);
#endif
}

void SPI2HDMI::endWrite() { deselect(); }

void SPI2HDMI::writePixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint8_t *data, size_t n) {
  setWindow(x, y, w, h);
  startWrite();
  write(data, n);
  endWrite();
}

void SPI2HDMI::pushColors(const uint16_t *colors, size_t n) {
  while (n--) {
    uint16_t c = *colors++;
    _spi->transfer((uint8_t)(c >> 8));
    _spi->transfer((uint8_t)c);
  }
}

// The module's FPGA has a 512-byte SPI receive FIFO.  For narrow windows
// (few bytes per row) every row triggers a HyperRAM burst flush that
// stalls the consumer for 1-8 us.  throttleNarrow() inserts a short delay
// after a narrow fill so the pending flushes can drain before new data.
// Wide fills and single-row fills are not affected.
void SPI2HDMI::throttleNarrow(uint16_t w, uint16_t h) {
  uint32_t row_bytes = (uint32_t)w * 2;  // RGB565
  if (row_bytes >= 64 || h <= 1) return;
  uint32_t drain_us = (uint32_t)h * 3;
  uint32_t spi_us   = (row_bytes * h) / 4;
  if (drain_us > spi_us)
    delayMicroseconds(drain_us - spi_us);
}

void SPI2HDMI::fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  if (!w || !h || x >= _w || y >= _h) return;
  if (w > _w - x) w = _w - x;
  if (h > _h - y) h = _h - y;
  setWindow(x, y, w, h);
  startWrite();
  uint32_t row_bytes = (uint32_t)w * 2;
  bool narrow = (row_bytes < 64 && h > 128);
#if defined(ESP32) || defined(ESP8266)
  uint8_t chunk[64];
  for (uint8_t i = 0; i < sizeof chunk; i += 2) { chunk[i] = color >> 8; chunk[i + 1] = (uint8_t)color; }
  uint32_t rows_sent = 0;
  uint32_t n = (uint32_t)w * h;
  while (n) {
    uint32_t k = n > sizeof chunk / 2 ? sizeof chunk / 2 : n;
    _spi->writeBytes(chunk, k * 2);
    n -= k;
    rows_sent += k / w;
    // For narrow fills, insert a drain pause every 128 rows.
    if (narrow && rows_sent >= 128 && n > 0) {
      throttleNarrow(w, 128);
      rows_sent = 0;
    }
  }
#else
  uint8_t hi = color >> 8, lo = (uint8_t)color;
  uint32_t n = (uint32_t)w * h;
  uint32_t rows_sent = 0;
  while (n--) {
    _spi->transfer(hi); _spi->transfer(lo);
    if (narrow && ++rows_sent >= 128 * w && n > 0) {
      throttleNarrow(w, 128);
      rows_sent = 0;
    }
  }
#endif
  endWrite();
  throttleNarrow(w, h > 128 ? 128 : h);
}
