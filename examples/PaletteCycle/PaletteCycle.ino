// Full-screen 640x480 animation from a tiny MCU: paint a 16-colour picture once, then only rewrite
// the 16-entry palette (17 bytes per frame). The module applies the palette while it displays.
#include <SPI2HDMI.h>

// Wiring (3.3 V signals!): SCK -> SCK, MOSI -> IO0, D/C -> IO1, CS -> CS, 5V and GND.
// RST is optional. Leave IO2, IO3 and TE unconnected.
#if defined(ESP32)
#define PIN_SCK 12
#define PIN_MOSI 11
#define PIN_CS 10
#define PIN_DC 13
#else            // boards with a fixed hardware SPI port: SCK and MOSI are the port's pins
#define PIN_CS 10
#define PIN_DC 9
#endif
#define PIN_RST -1

static void spiBegin() {
#if defined(ESP32)
  SPI.begin(PIN_SCK, -1, PIN_MOSI, -1);
#else
  SPI.begin();
#endif
}

SPI2HDMI hdmi(PIN_CS, PIN_DC, PIN_RST);

static uint8_t sine(uint8_t a) {                // 0..255, quarter-wave table
  static const uint8_t q[17] PROGMEM = {0, 13, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 127, 127};
  uint8_t i = a & 63, s = (a & 64) ? (uint8_t)(64 - i) : i;
  uint8_t lo = pgm_read_byte(&q[s >> 2]), hi = pgm_read_byte(&q[(s >> 2) + ((s >> 2) < 16)]);
  uint8_t v = lo + (((hi - lo) * (s & 3)) >> 2);
  return (a & 128) ? 128 - v : 128 + v;
}

static uint8_t hue332(uint8_t h) {              // colour wheel in RGB332
  uint8_t s = h / 43, f = (h % 43) * 6, r, g, b;
  switch (s) {
    case 0: r = 255; g = f; b = 0; break;
    case 1: r = 255 - f; g = 255; b = 0; break;
    case 2: r = 0; g = 255; b = f; break;
    case 3: r = 0; g = 255 - f; b = 255; break;
    case 4: r = f; g = 0; b = 255; break;
    default: r = 255; g = 0; b = 255 - f; break;
  }
  return SPI2HDMI::color332(r, g, b);
}

void setup() {
  spiBegin();
  hdmi.begin(20000000);
  hdmi.setFormat(S2H_PAL16);

  hdmi.setWindow(0, 0, 640, 480);
  hdmi.startWrite();
  for (uint16_t y = 0; y < 480; y++) {
    uint8_t ys = sine((uint8_t)(y + 40));
    for (uint16_t x = 0; x < 640; x += 2) {     // two pixels per byte
      uint16_t v = sine((uint8_t)(x * 3 / 4)) + ys + sine((uint8_t)((x + y) / 2)) + sine((uint8_t)((x * 2 - y * 3) / 5));
      uint8_t i = (uint8_t)(((v >> 1) & 255) * 14 >> 8) + 1;         // palette entries 1..14
      hdmi.write((uint8_t)(i << 4 | i));
    }
  }
  hdmi.endWrite();
}

void loop() {
  static uint8_t phase = 0;
  uint8_t pal[16];
  pal[0] = 0x00;
  pal[15] = 0xFF;
  for (uint8_t i = 1; i < 15; i++) pal[i] = hue332((uint8_t)(phase + i * 18));
  hdmi.setPalette(pal);
  phase -= 2;
  delay(16);
}
