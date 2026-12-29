// Hardware test for papilio_wishbone_rgb_led on the Papilio RetroCade.
// FPGA: reference design in papilio_wishbone_bus/tests/hw/fpga (wb_simple_rgb_led in slot 1, base 0x0100).
// The WS2812B itself cannot be read back; the test checks the registers, the busy flag and
// cycles visible colours so the LED can be checked by eye.
// SPI pins: GPIO 1 (CLK), 2 (MOSI), 3 (CS), 4 (MISO). Never use GPIO 10-13.
#include <Arduino.h>
#include <SPI.h>
#include <WishboneSPI.h>
#include <PapilioRGBLed.h>

#define SPI_CLK   1
#define SPI_MOSI  2
#define SPI_CS    3
#define SPI_MISO  4

SPIClass fpgaSPI;
PapilioRGBLed led = PapilioRGBLed::fromSlot(1);

static uint32_t gPass = 0, gFail = 0;

static void check(const char* what, uint32_t got, uint32_t want) {
  if (got == want) {
    gPass++;
  } else {
    gFail++;
    Serial.printf("[FAIL] %s: got 0x%02lX want 0x%02lX\n", what, (unsigned long)got, (unsigned long)want);
  }
}

static void runOnce() {
  gPass = gFail = 0;
  uint16_t base = led.getBaseAddress();
  check("slot base address", base, 0x0100);

  // Colour registers read back what setColorRGB wrote (GRB order in registers 0, 1, 2)
  led.setColorRGB(0x11, 0x22, 0x33);           // R, G, B
  check("green register", wishboneRead8(base + 0), 0x22);
  check("red register", wishboneRead8(base + 1), 0x11);
  check("blue register", wishboneRead8(base + 2), 0x33);

  // A write schedules a frame. The frame is only about 30 us plus an 80 us reset gap, which is shorter
  // than one SPI poll round trip, so seeing busy high is not guaranteed. Report it, but do not fail on it.
  led.setColor(PapilioRGBLed::COLOR_BLUE);
  bool sawBusy = false;
  uint32_t t0 = millis();
  for (int i = 0; i < 2000 && !sawBusy; i++) sawBusy = led.isBusy();
  Serial.printf("[INFO] busy observed after a write: %s (frame is shorter than an SPI poll)\n", sawBusy ? "yes" : "no");
  t0 = millis();
  while (led.isBusy() && millis() - t0 < 50) {}
  check("busy falls after the frame", led.isBusy() ? 1 : 0, 0);

  // Visible colour cycle (about 0.4 s per colour), then the final colour must still be in the registers
  static const uint32_t colors[] = {
    PapilioRGBLed::COLOR_RED, PapilioRGBLed::COLOR_GREEN, PapilioRGBLed::COLOR_BLUE, PapilioRGBLed::COLOR_WHITE
  };
  for (uint32_t c : colors) {
    led.setColor(c);
    delay(400);
  }
  check("final green", wishboneRead8(base + 0), (PapilioRGBLed::COLOR_WHITE >> 16) & 0xFF);
  check("final red", wishboneRead8(base + 1), (PapilioRGBLed::COLOR_WHITE >> 8) & 0xFF);
  check("final blue", wishboneRead8(base + 2), PapilioRGBLed::COLOR_WHITE & 0xFF);
  led.setColor(PapilioRGBLed::COLOR_OFF);

  Serial.printf("papilio_wishbone_rgb_led hw: passed=%lu failed=%lu\n", (unsigned long)gPass, (unsigned long)gFail);
  Serial.println(gFail == 0 ? "RESULT: PASS" : "RESULT: FAIL");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== papilio_wishbone_rgb_led hardware test ===");
  fpgaSPI.begin(SPI_CLK, SPI_MISO, SPI_MOSI, SPI_CS);
  wishboneInit(&fpgaSPI, SPI_CS);
  if (!led.begin()) Serial.println("begin() failed");
  runOnce();
}

void loop() {
  delay(5000);
  runOnce();
}
