# Papilio RGB LED Software Library — `lib/papilio_rgb_led`

This small Arduino/PlatformIO library provides a simple API to control the FPGA-side WS2812B RGB LED controller (exposed as Wishbone registers) used in the Papilio Arcade template.

Files
- `src/PapilioRGBLed.h` — Public header with API and color constants.
- `src/PapilioRGBLed.cpp` — Implementation that calls the existing `wishbone_spi` helpers (`wishboneInit`, `wishboneWrite8`, `wishboneRead8`).

Dependencies
- [`papilio_wishbone_bus`](https://github.com/Papilio-Labs/papilio_wishbone_bus) — provides `wishboneInit`, `wishboneSlotBaseAddress`, and register read/write helpers. Use a revision that includes the slot helper.

Color format
- The library uses GRB ordering (Green high byte, Red middle byte, Blue low byte) to match WS2812B LED ordering.

Public API
- `PapilioRGBLed::fromSlot(slot)` — use the same slot number as `SLOT_CONNECT` in the FPGA design (1–31). This does not detect whether a device is present.
- `PapilioRGBLed(baseAddress)` — use an explicit byte address, including for extended-tier devices.
- `bool PapilioRGBLed::begin()` — call after `wishboneInit`; returns `false` for an invalid slot.
- `void PapilioRGBLed::setColor(uint32_t grbColor)`
  - Set the LED color using a 24-bit GRB value (0xGGRRBB).
- `void PapilioRGBLed::setColorRGB(uint8_t red, uint8_t green, uint8_t blue)`
  - Set color using separate RGB components (0-255). The library converts to GRB internally.
- `bool PapilioRGBLed::isBusy()`
  - Returns true while the WS2812B transmission is in progress.

Color constants
- Use `PapilioRGBLed::COLOR_RED`, `PapilioRGBLed::COLOR_GREEN`, `PapilioRGBLed::COLOR_BLUE`, etc. for example colors.

Example (Arduino / PlatformIO)

Assuming the same SPI pin defines used in the template (`SPI_CLK`, `SPI_MOSI`, `SPI_MISO`, `SPI_CS`):

```cpp
#include <PapilioRGBLed.h>

SPIClass fpgaSPI;
auto rgbLed = PapilioRGBLed::fromSlot(1);

void setup() {
  Serial.begin(115200);
  fpgaSPI.begin(SPI_CLK, SPI_MISO, SPI_MOSI, SPI_CS);
  wishboneInit(&fpgaSPI, SPI_CS);
  if (rgbLed.begin()) {
    rgbLed.setColor(PapilioRGBLed::COLOR_GREEN);
  }
}

void loop() {}
```

Notes
- The library intentionally delegates low-level Wishbone operations to `wishbone_spi` so the same code works with the existing SPI-to-Wishbone bridge used by the template.

Suggestions
- Add an `examples/` folder in the library with a minimal sketch showing initialization and a color-cycle demo.
- If you'd like, I can add a `README.md` that includes wiring diagrams, or add unit-like tests using a host-side mock of `wishbone_spi`.
