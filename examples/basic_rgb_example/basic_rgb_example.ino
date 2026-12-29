// Basic example for papilio_wishbone_rgb_led
// Sets the WS2812B LED to green, red and blue through the Wishbone bus.
//
// FPGA: wb_simple_rgb_led wired to slot 1 with SLOT_CONNECT (papilio_project_template).
// Papilio RetroCade SPI pins: GPIO 1 (CLK), 2 (MOSI), 3 (CS), 4 (MISO). Never use GPIO 10-13.

#include <Arduino.h>
#include <SPI.h>
#include <WishboneSPI.h>
#include <PapilioRGBLed.h>

#define SPI_CLK   1
#define SPI_MOSI  2
#define SPI_CS    3
#define SPI_MISO  4

SPIClass fpgaSPI;
PapilioRGBLed rgbLed = PapilioRGBLed::fromSlot(1);

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Basic RGB LED example");

  fpgaSPI.begin(SPI_CLK, SPI_MISO, SPI_MOSI, SPI_CS);
  wishboneInit(&fpgaSPI, SPI_CS);

  if (!rgbLed.begin()) {
    Serial.println("RGB LED init failed");
    return;
  }

  rgbLed.setColor(PapilioRGBLed::COLOR_GREEN);
  Serial.println("Set GREEN");
  delay(1000);
  rgbLed.setColor(PapilioRGBLed::COLOR_RED);
  Serial.println("Set RED");
  delay(1000);
  rgbLed.setColor(PapilioRGBLed::COLOR_BLUE);
  Serial.println("Set BLUE");
}

void loop() {
  delay(1000);
}
