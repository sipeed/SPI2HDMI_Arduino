// 1 bit per pixel: a full 640x480 screen is only 38,400 bytes, so even an MCU with very little RAM
// can fill it. setTint() chooses the colour of the lit pixels.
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

void setup() {
  spiBegin();
  hdmi.begin(20000000);
  hdmi.setFormat(S2H_MONO1);
  hdmi.setTint(0x40, 0xFF, 0x60);               // green phosphor
}

void loop() {
  static uint8_t t = 0;
  hdmi.setWindow(0, 0, 640, 480);               // x and width must be multiples of 8 in this format
  hdmi.startWrite();
  for (uint16_t y = 0; y < 480; y++) {
    for (uint8_t xb = 0; xb < 80; xb++) {
      uint8_t v = (uint8_t)((xb + t) ^ (y >> 3));          // XOR texture, computed on the fly
      hdmi.write((v & 0x10) ? 0xFF : (v & 0x04) ? 0xAA : 0x00);
    }
  }
  hdmi.endWrite();
  t++;
}
