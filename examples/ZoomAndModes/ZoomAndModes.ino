// Steps through both output modes and every zoom factor. The smaller the canvas, the fewer bytes
// a full-screen update needs: 80x60 RGB565 is 9.6 kB, 640x480 is 614 kB.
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

static void pattern() {
  uint16_t w = hdmi.width(), h = hdmi.height();
  hdmi.fillScreen(0x0000);
  hdmi.fillRect(0, 0, w, 1, 0xFFFF);            // white frame: every edge of the canvas is visible
  hdmi.fillRect(0, h - 1, w, 1, 0xFFFF);
  hdmi.fillRect(0, 0, 1, h, 0xFFFF);
  hdmi.fillRect(w - 1, 0, 1, h, 0xFFFF);
  for (uint8_t i = 0; i < 8; i++)               // one square per step, so the zoom is easy to see
    hdmi.fillRect(2 + i * (w / 9), h / 2 - h / 12, w / 12, h / 6, SPI2HDMI::color565(i * 36, 255 - i * 36, 128));
}

void setup() {
  spiBegin();
  hdmi.begin(20000000);
}

void loop() {
  hdmi.setMode(S2H_480P60);
  for (uint8_t z = 1; z <= 16; z *= 2) { hdmi.setZoom(z); pattern(); delay(2000); }
  hdmi.setMode(S2H_720P30);                     // some PC monitors do not accept 720p at 30 Hz
  for (uint8_t z = 2; z <= 16; z *= 2) { hdmi.setZoom(z); pattern(); delay(2000); }
}
