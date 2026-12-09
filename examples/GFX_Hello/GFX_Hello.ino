// Text and shapes with Adafruit_GFX. Install "Adafruit GFX Library" from the Library Manager.
#include <SPI2HDMI_GFX.h>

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
SPI2HDMI_GFX gfx(hdmi);

void setup() {
  spiBegin();
  hdmi.begin(20000000);
  hdmi.setZoom(2);             // 320x240 canvas
  gfx.sync();                  // tell GFX the canvas size (repeat after setMode / setZoom)

  gfx.fillScreen(0x0000);
  gfx.drawRect(0, 0, gfx.width(), gfx.height(), 0x07E0);
  gfx.setTextColor(0xFFFF);
  gfx.setTextSize(3);
  gfx.setCursor(24, 30);
  gfx.print("Hello HDMI!");
  gfx.setTextSize(1);
  gfx.setCursor(24, 70);
  gfx.print("any MCU, like an ILI9341 SPI screen");
  gfx.fillCircle(60, 150, 40, 0xF800);
  gfx.fillTriangle(130, 190, 170, 110, 210, 190, 0x07E0);
  gfx.fillRoundRect(230, 110, 70, 80, 12, 0x001F);
}

void loop() {
  static uint16_t n = 0;
  gfx.fillRect(24, 210, 120, 16, 0x0000);
  gfx.setCursor(24, 212);
  gfx.setTextColor(0xFFE0);
  gfx.print("uptime ");
  gfx.print(n++);
  gfx.print(" s");
  delay(1000);
}
