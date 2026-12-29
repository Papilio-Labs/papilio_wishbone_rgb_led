# Hardware test: papilio_wishbone_rgb_led

ESP32 sketch `main_rgb_led_test.cpp` checks the slot-1 colour registers (base 0x0100), the busy flag (reported only, a frame is shorter than one SPI poll) and cycles red, green, blue and white on the LED so it can be checked by eye. It prints `[FAIL]` lines for every mismatch and ends each pass with `RESULT: PASS` or `RESULT: FAIL`; it repeats every 5 s.

## Setup

1. Build the reference FPGA design from `papilio_wishbone_bus/tests/hw/fpga` (`pio run -e fpga_oss`) and load it to the board (SRAM load is enough).
2. Build and upload the sketch from this folder (`pio run -t upload`; `platformio.ini` here points at this checkout and pulls `papilio_wishbone_bus` and `papilio_spi_slave`).
3. Open the serial monitor at 115200 baud.

SPI pins: GPIO 1 (CLK), 2 (MOSI), 3 (CS), 4 (MISO). Do not use GPIO 10-13: GPIO12 couples into the reset line on GPIO13.
