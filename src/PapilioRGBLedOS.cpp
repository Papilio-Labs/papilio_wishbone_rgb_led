#include "PapilioRGBLedOS.h"

#ifdef ENABLE_PAPILIO_OS

PapilioRGBLedOS* PapilioRGBLedOS::_instance = nullptr;

PapilioRGBLedOS::PapilioRGBLedOS(PapilioRGBLed* device) : _device(device) {
    _instance = this;
    registerCommands();
}

void PapilioRGBLedOS::registerCommands() {
    static const PapilioArgSpec colorArg[] = {{"grb", PAPILIO_ARG_INT, true, "Colour as 0xGGRRBB"}};
    static const PapilioArgSpec rgbArgs[] = {
        {"r", PAPILIO_ARG_INT, true, "Red 0-255"},
        {"g", PAPILIO_ARG_INT, true, "Green 0-255"},
        {"b", PAPILIO_ARG_INT, true, "Blue 0-255"},
    };
    PapilioOS.registerCommand("rgbled", "tutorial", handleTutorial, "Interactive RGB LED tutorial");
    PapilioOS.registerCommand("rgbled", "help", handleHelp, "Show all rgbled commands", nullptr, 0, true);
    PapilioOS.registerCommand("rgbled", "status", handleStatus, "Show RGB LED controller status", nullptr, 0, true);
    PapilioOS.registerCommand("rgbled", "setcolor", handleSetColor, "Set LED color (GRB hex): rgbled setcolor 0x190000", colorArg, 1, false);
    PapilioOS.registerCommand("rgbled", "setrgb", handleSetRGB, "Set LED color (R G B): rgbled setrgb 25 0 0", rgbArgs, 3, false);
    // Interactive tutorial: for people only, never listed or run in machine mode (papilio_os 0.4.0)
    PapilioOS.setHidden("rgbled", "tutorial");
}

void PapilioRGBLedOS::handleTutorial(int argc, char** argv) {
    // Non-blocking: Papilio OS runs one step per Enter and keeps loop() going
    static const PapilioTutorialStep steps[] = {
        {"Check RGB LED controller status", "rgbled status"},
        {"Set LED to red (25% brightness)", "rgbled setrgb 25 0 0"},
        {"Set LED to green", "rgbled setrgb 0 25 0"},
        {"Set LED to blue", "rgbled setrgb 0 0 25"},
        {"Set LED to cyan using hex color (GRB format)", "rgbled setcolor 0x190019"}
    };
    PapilioOS.startTutorial("RGB LED tutorial", steps, sizeof(steps) / sizeof(steps[0]),
                            "Run 'rgbled help' for the full command list.");
}

void PapilioRGBLedOS::handleHelp(int argc, char** argv) {
    PapilioOS.out().println("\nRGB LED Commands:");
    PapilioOS.out().println("  rgbled tutorial        - Interactive tutorial");
    PapilioOS.out().println("  rgbled status          - Show controller status");
    PapilioOS.out().println("  rgbled setcolor <hex>  - Set color (GRB format, e.g., 0x190000 for green)");
    PapilioOS.out().println("  rgbled setrgb <R> <G> <B> - Set color (R/G/B 0-255)");
    PapilioOS.out().println("\nColor format: GRB (Green-Red-Blue) for WS2812B LEDs");
    PapilioOS.out().println("Common colors:");
    PapilioOS.out().println("  Red:     rgbled setrgb 25 0 0   or  rgbled setcolor 0x001900");
    PapilioOS.out().println("  Green:   rgbled setrgb 0 25 0   or  rgbled setcolor 0x190000");
    PapilioOS.out().println("  Blue:    rgbled setrgb 0 0 25   or  rgbled setcolor 0x000019");
    PapilioOS.out().println("  Yellow:  rgbled setrgb 25 25 0  or  rgbled setcolor 0x191900");
    PapilioOS.out().println("  Cyan:    rgbled setrgb 0 25 25  or  rgbled setcolor 0x190019");
    PapilioOS.out().println("  Magenta: rgbled setrgb 25 0 25  or  rgbled setcolor 0x001919");
    PapilioOS.out().println("  White:   rgbled setrgb 25 25 25 or  rgbled setcolor 0x191919");
}

void PapilioRGBLedOS::handleStatus(int argc, char** argv) {
    if (!_instance || !_instance->_device) {
        PapilioOS.out().println("Error: RGB LED device not initialized");
        return;
    }
    
    PapilioOS.out().print("RGB LED Controller at address 0x");
    PapilioOS.out().println(String(_instance->_device->getBaseAddress(), HEX));
    PapilioOS.out().print("Busy: ");
    PapilioOS.out().println(_instance->_device->isBusy() ? "Yes" : "No");
}

void PapilioRGBLedOS::handleSetColor(int argc, char** argv) {
    if (!_instance || !_instance->_device) {
        PapilioOS.out().println("Error: RGB LED device not initialized");
        return;
    }
    
    if (argc < 2) {
        PapilioOS.out().println("Usage: rgbled setcolor <hex_color>");
        PapilioOS.out().println("Example: rgbled setcolor 0x190000 (green)");
        return;
    }
    
    uint32_t color = strtoul(argv[1], nullptr, 16);
    _instance->_device->setColor(color);
    PapilioOS.out().print("LED color set to 0x");
    PapilioOS.out().println(String(color, HEX));
}

void PapilioRGBLedOS::handleSetRGB(int argc, char** argv) {
    if (!_instance || !_instance->_device) {
        PapilioOS.out().println("Error: RGB LED device not initialized");
        return;
    }
    
    if (argc < 4) {
        PapilioOS.out().println("Usage: rgbled setrgb <red> <green> <blue>");
        PapilioOS.out().println("Example: rgbled setrgb 25 0 0 (red)");
        return;
    }
    
    uint8_t red = atoi(argv[1]);
    uint8_t green = atoi(argv[2]);
    uint8_t blue = atoi(argv[3]);
    
    _instance->_device->setColorRGB(red, green, blue);
    PapilioOS.out().print("LED color set to RGB(");
    PapilioOS.out().print(String(red));
    PapilioOS.out().print(", ");
    PapilioOS.out().print(String(green));
    PapilioOS.out().print(", ");
    PapilioOS.out().print(String(blue));
    PapilioOS.out().println(")");
}

#endif // ENABLE_PAPILIO_OS
