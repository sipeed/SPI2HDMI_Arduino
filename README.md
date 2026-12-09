# Sipeed SPI2HDMI for Arduino

Drive an HDMI monitor or TV from any SPI microcontroller. The **Sipeed SPI2HDMI** module looks like
an ILI9341 SPI LCD to the MCU and outputs 640x480@60 or 1280x720@30. It keeps the picture in its own
8 MB frame buffer, so the MCU needs none.

Documentation, wiring diagrams and where to buy: <https://wiki.sipeed.com/spi2hdmi>

## Wiring

| Module | MCU |
|---|---|
| SCK | SPI clock |
| IO0 | SPI MOSI |
| IO1 | D/C (any GPIO) |
| CS | chip select (any GPIO) |
| RST | optional (any GPIO) |
| IO2, IO3, TE | leave unconnected |
| 5V, GND | 5 V supply (about 0.1 A), ground |

**Signals are 3.3 V.** Use a 3.3 V board (ESP32, RP2040, STM32, SAMD, nRF52, 3.3 V AVR boards).
5 V boards such as the Arduino UNO need level shifters.

## Quick start

```cpp
#include <SPI2HDMI.h>

SPI2HDMI hdmi(10 /* CS */, 9 /* D/C */);

void setup() {
  SPI.begin();
  hdmi.begin(20000000);              // SPI clock; tested up to 40 MHz
  hdmi.setZoom(2);                   // 320x240 canvas, enlarged 2x on screen
  hdmi.fillScreen(0x001F);           // blue
  hdmi.fillRect(40, 40, 100, 60, 0xFFE0);
}
void loop() {}
```

## Canvas sizes

Canvas = output size / zoom. A smaller canvas means fewer bytes per frame.

| Mode | Zoom | Canvas |
|---|---|---|
| `S2H_480P60` | 1 / 2 / 4 / 8 / 16 | 640x480 / 320x240 / 160x120 / 80x60 / 40x30 |
| `S2H_720P30` | 2 / 4 / 8 / 16 | 640x360 / 320x180 / 160x90 / 80x45 |

## Pixel formats

`S2H_RGB565` (default), `S2H_RGB332`, `S2H_PAL16` (16-colour palette), `S2H_GRAY4`, `S2H_GRAY2`,
`S2H_MONO1`. In the sub-byte formats a window must start and end on a byte boundary.

## Examples

- **ColorBars**: the basics.
- **ZoomAndModes**: both output modes and every zoom factor.
- **Mono1bpp**: 640x480 at 1 bit per pixel, coloured with `setTint()`.
- **PaletteCycle**: full-screen animation by rewriting only the 16-entry palette.
- **GFX_Hello**: text and shapes through the optional `SPI2HDMI_GFX` adapter (needs Adafruit GFX Library).

## Limits

No rotation or mirroring, and pixels cannot be read back. The module has a small receive buffer and no flow control: `fillRect()` paces tall, narrow fills (vertical lines) by itself, which adds about 1 ms for a full-height line at 640x480. This library uses the 4-wire SPI mode; the
module's QSPI mode needs a QSPI-capable host driver (see the ESP-IDF component `esp_lcd_spi2hdmi`).
