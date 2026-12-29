/**
 * Papilio RGB LED example with CLI
 *
 * Programmatic API plus the "rgbled" commands from papilio_os.
 *
 * FPGA: wb_simple_rgb_led wired to slot 1 with SLOT_CONNECT (papilio_project_template).
 * Papilio RetroCade SPI pins: GPIO 1 (CLK), 2 (MOSI), 3 (CS), 4 (MISO). Never use GPIO 10-13.
 *
 * Type "papilio" to enter the CLI, then:
 *   rgbled tutorial | help | status
 *   rgbled setrgb <r> <g> <b>
 *   rgbled setcolor 0x<GGRRBB>
 */

// The plugin code lives in the library, so it must be enabled for the whole build:
// platformio.ini  ->  build_flags = -DENABLE_PAPILIO_OS
#ifndef ENABLE_PAPILIO_OS
#error "Add -DENABLE_PAPILIO_OS to build_flags in platformio.ini to build this CLI example"
#endif

#include <Arduino.h>
#include <SPI.h>
#include <WishboneSPI.h>
#include <PapilioOS.h>
#include <PapilioRGBLed.h>
#include <PapilioRGBLedOS.h>

#define SPI_CLK   1
#define SPI_MOSI  2
#define SPI_CS    3
#define SPI_MISO  4

SPIClass fpgaSPI;
PapilioRGBLed rgbLed = PapilioRGBLed::fromSlot(1);

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== Papilio RGB LED CLI example ===");

    fpgaSPI.begin(SPI_CLK, SPI_MISO, SPI_MOSI, SPI_CS);
    wishboneInit(&fpgaSPI, SPI_CS);

    if (!rgbLed.begin()) {
        Serial.println("RGB LED init failed");
    }

    // Create the plugin here, not as a global: PapilioOS is a global object in another file, and a plugin
    // built before it exists could register its commands into an object that is then reset.
    static PapilioRGBLedOS rgbLedOS(&rgbLed);   // registers the "rgbled" commands
    PapilioOS.begin();
    Serial.println("Type 'papilio' to enter the CLI, then 'rgbled tutorial'.");
}

void loop() {
    PapilioOS.handle();

    // Colour cycle while the CLI is not in use
    static unsigned long lastChange = 0;
    static int colorIndex = 0;
    static const uint32_t colors[] = {
        PapilioRGBLed::COLOR_RED,  PapilioRGBLed::COLOR_GREEN,   PapilioRGBLed::COLOR_BLUE,
        PapilioRGBLed::COLOR_YELLOW, PapilioRGBLed::COLOR_CYAN, PapilioRGBLed::COLOR_MAGENTA,
        PapilioRGBLed::COLOR_WHITE
    };
    if (!PapilioOS.isInCLIMode() && millis() - lastChange >= 2000) {
        lastChange = millis();
        rgbLed.setColor(colors[colorIndex]);
        colorIndex = (colorIndex + 1) % 7;
    }
}
