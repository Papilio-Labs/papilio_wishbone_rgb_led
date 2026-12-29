# papilio_wishbone_rgb_led

WS2812B RGB LED controller for the Papilio RetroCade. The FPGA side is a Wishbone slave with three colour registers and a busy flag. The ESP32 side is a small Arduino class and an optional `papilio_os` command set (`rgbled ...`).

## Install

PlatformIO `lib_deps`:

```
https://github.com/Papilio-Labs/papilio_wishbone_rgb_led.git
```

Needs `papilio_wishbone_bus` (SPI-to-Wishbone bridge and `WishboneSPI.h`) and, with the FPGA flow, `papilio_spi_slave`. `papilio_os` is optional.

## Files

| Path | What |
|------|------|
| `src/PapilioRGBLed.h/.cpp` | Driver class |
| `src/PapilioRGBLedOS.h/.cpp` | Optional CLI plugin, compiled only when `ENABLE_PAPILIO_OS` is defined for the build (`-DENABLE_PAPILIO_OS`) |
| `gateware/wb_simple_rgb_led.v` | Wishbone slave with colour registers (top module of this library) |
| `gateware/wb_rgb_led_ctrl.v` | `ws2812b_controller` bit-stream generator (and an unused 32-bit wrapper) |
| `gateware/constraints/papilio_retrocade.cst` | `led_out` on pin P9 |
| `examples/basic_rgb_example`, `examples/RgbLedCLI` | Sketches |
| `tests/sim`, `tests/hw` | Simulation and hardware tests |

## FPGA

Wire the slave into a slot of the template's bus with `SLOT_CONNECT`:

```verilog
`SLOT_CONNECT(1, wb_simple_rgb_led, slot1_rgb),
    .led_out(led_out)   // top-level output port named led_out, as the constraints file expects
);
```

and add `constraints/papilio_retrocade.cst` (or copy its two lines) to the project. The module expects a 27 MHz clock (the WS2812B timing is derived from it).

### Register map (slot base + offset)

| Offset | Name | Access | Description |
|--------|------|--------|-------------|
| 0x00 | LED_GREEN | R/W | Green, 0-255 |
| 0x01 | LED_RED | R/W | Red, 0-255 |
| 0x02 | LED_BLUE | R/W | Blue, 0-255 |
| 0x03 | LED_CTRL | R | bit 0 = busy (frame being sent) |

Any colour write schedules one frame about 37 us later. If a frame is still being sent, the next one starts when it ends, so the LED always ends up showing the latest register values.

## ESP32 API

```cpp
#include <WishboneSPI.h>
#include <PapilioRGBLed.h>

SPIClass fpgaSPI;
PapilioRGBLed rgbLed = PapilioRGBLed::fromSlot(1);   // same slot number as SLOT_CONNECT

void setup() {
  fpgaSPI.begin(1 /*CLK*/, 4 /*MISO*/, 2 /*MOSI*/, 3 /*CS*/);
  wishboneInit(&fpgaSPI, 3);
  if (rgbLed.begin()) rgbLed.setColor(PapilioRGBLed::COLOR_GREEN);
}
void loop() {}
```

| Call | Description |
|------|-------------|
| `PapilioRGBLed::fromSlot(slot)` | Driver for slot 1-31 (base = slot x 0x100) |
| `PapilioRGBLed(baseAddress)` | Driver for an explicit byte address (default 0x2000) |
| `bool begin()` | `false` for an invalid slot |
| `setColor(uint32_t grb)` | 24-bit value `0xGGRRBB` (WS2812B order) |
| `setColorRGB(r, g, b)` | 0-255 per channel |
| `bool isBusy()` | Frame being sent |
| `COLOR_RED`, `COLOR_GREEN`, ... | Dimmed example colours in GRB order |

### SPI pins (Papilio RetroCade)

ESP32 GPIO 1 = SPI CLK (FPGA A9), GPIO 2 = MOSI (L12), GPIO 3 = CS (J11), GPIO 4 = MISO (F10). Do not use GPIO 10-13: GPIO12 couples into the reset line on GPIO13.

## CLI (papilio_os)

Add `-DENABLE_PAPILIO_OS` to `build_flags` (the plugin code is in the library, so it must be enabled for the whole build), create the plugin in `setup()` (not as a global; see the note below), and call `PapilioOS.begin()` in `setup()` and `PapilioOS.handle()` in `loop()`:

```cpp
// platformio.ini: build_flags = -DENABLE_PAPILIO_OS
#include <PapilioOS.h>
#include <PapilioRGBLedOS.h>

void setup() {
  // ... wishboneInit, rgbLed.begin() ...
  static PapilioRGBLedOS rgbLedOS(&rgbLed);   // registers the commands
  PapilioOS.begin();
}
void loop() { PapilioOS.handle(); }
```

Build the plugin inside `setup()`: `PapilioOS` is a global object in another source file, and a plugin constructed before it exists could register its commands into an object that is then reset.

Type `papilio` in the serial monitor to enter the CLI, then:

| Command | Description |
|---------|-------------|
| `rgbled tutorial` | Walk through the commands |
| `rgbled help` | List commands |
| `rgbled status` | Base address and busy flag |
| `rgbled setrgb <r> <g> <b>` | Set colour, 0-255 each |
| `rgbled setcolor 0x<GGRRBB>` | Set colour as a GRB hex value |

Without `ENABLE_PAPILIO_OS` the plugin is not compiled and the library has no dependency on `papilio_os`.

## Tests

* `tests/sim`: `python run_all_sims.py` (Icarus Verilog). Checks register read/write, busy, the 24-bit GRB WS2812B frame and that the final colour is sent when writes arrive while a frame is in flight.
* `tests/hw`: ESP32 sketch that drives the LED registers and reads them back; see its README.

## License

MIT, see `LICENSE`.
