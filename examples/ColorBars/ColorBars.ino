// Eight colour bars on a 320x240 canvas, shown 2x enlarged on 640x480 HDMI.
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
  hdmi.begin(20000000);        // 20 MHz is safe on jumper wires; tested up to 40 MHz on short wiring
  hdmi.setZoom(2);             // 320x240 canvas

  const uint16_t bars[8] = {0xFFFF, 0xFFE0, 0x07FF, 0x07E0, 0xF81F, 0xF800, 0x001F, 0x0000};
  uint16_t w = hdmi.width() / 8;
  for (uint8_t i = 0; i < 8; i++) hdmi.fillRect(i * w, 0, w, hdmi.height(), bars[i]);
}

void loop() {
  static uint16_t x = 0;
  hdmi.fillRect(x, 100, 40, 40, SPI2HDMI::color565(255, 160, 0));    // a block moving across the bars
  delay(30);
  uint16_t w = hdmi.width() / 8;
  const uint16_t bars[8] = {0xFFFF, 0xFFE0, 0x07FF, 0x07E0, 0xF81F, 0xF800, 0x001F, 0x0000};
  hdmi.fillRect(x, 100, 4, 40, bars[x / w]);                         // restore the strip it leaves behind
  x = (x + 4) % (hdmi.width() - 40);
  if (x == 0) for (uint8_t i = 0; i < 8; i++) hdmi.fillRect(i * w, 100, w, 40, bars[i]);
}
