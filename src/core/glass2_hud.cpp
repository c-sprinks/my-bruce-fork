#include "glass2_hud.h"
#include <globals.h>

// Global instance
Glass2HUD glass2HUD;

Glass2HUD::Glass2HUD() : display(nullptr) {}

Glass2HUD::~Glass2HUD() {
    if (display) {
        delete display;
    }
}

bool Glass2HUD::begin(uint8_t sda_pin, uint8_t scl_pin) {
    // Initialize I2C for Glass2 with slower speed for reliability
    Wire.begin(sda_pin, scl_pin);
    Wire.setClock(400000); // 400kHz I2C speed

    // Scan for Glass2 device
    Wire.beginTransmission(GLASS2_I2C_ADDR);
    if (Wire.endTransmission() != 0) {
        Serial.println("[Glass2] Device not found at I2C address 0x3C");
        return false;
    }

    // Create display object for Glass2 - using correct SSD1309 controller!
    // M5Stack Glass2 specifically uses SSD1309 driver (1.51" transparent OLED)
    display = new U8G2_SSD1309_128X64_NONAME0_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE);

    if (!display) {
        Serial.println("[Glass2] Failed to allocate display object");
        return false;
    }

    // Initialize display
    display->begin();
    display->enableUTF8Print();
    display->setFont(u8g2_font_6x10_tf);
    display->clearBuffer();
    display->drawStr(10, 20, "Glass2 HUD");
    display->drawStr(10, 35, "Initializing...");
    display->sendBuffer();

    initialized = true;
    Serial.println("[Glass2] HUD initialized successfully");

    delay(1000);  // Show init message briefly
    refresh();    // Draw initial HUD

    return true;
}

void Glass2HUD::update() {
    if (!initialized || !displayEnabled) return;

    // Update at specified interval
    unsigned long currentMillis = millis();
    if (currentMillis - lastUpdate < GLASS2_UPDATE_INTERVAL) {
        return;
    }
    lastUpdate = currentMillis;

    refresh();
}

void Glass2HUD::refresh() {
    if (!initialized || !display) return;

    display->clearBuffer();

    drawHeader();
    drawStatus();
    drawStats();
    drawFooter();

    display->sendBuffer();
}

void Glass2HUD::drawHeader() {
    // Draw firmware info at top
    display->setFont(u8g2_font_5x7_tf);

    String header = status.firmwareName + " " + status.firmwareVersion;
    display->drawStr(0, 7, header.c_str());

    // Draw connection icons on right
    int x = GLASS2_WIDTH - 20;
    if (status.wifiConnected) {
        display->drawStr(x, 7, "W");
        x -= 10;
    }
    if (status.bleActive) {
        display->drawStr(x, 7, "B");
        x -= 10;
    }
    if (status.sdCardPresent) {
        display->drawStr(x, 7, "S");
    }

    // Separator line
    display->drawHLine(0, 9, GLASS2_WIDTH);
}

void Glass2HUD::drawStatus() {
    display->setFont(u8g2_font_6x10_tf);

    // Active module
    String moduleText = "Module: " + status.activeModule;
    if (status.isScanning) {
        moduleText += " [SCAN]";
    }
    display->drawStr(0, 20, moduleText.c_str());

    // Current action/payload
    if (!status.currentPayload.isEmpty()) {
        String payloadText = "> " + status.currentPayload;
        if (payloadText.length() > 21) {
            payloadText = payloadText.substring(0, 18) + "...";
        }
        display->drawStr(0, 30, payloadText.c_str());
    }

    // Last action
    String actionText = status.lastAction;
    if (actionText.length() > 21) {
        actionText = actionText.substring(0, 18) + "...";
    }
    display->drawStr(0, 40, actionText.c_str());
}

void Glass2HUD::drawStats() {
    display->setFont(u8g2_font_5x7_tf);

    int y = 50;

    // WiFi stats
    if (status.wifiAPCount > 0) {
        String wifiText = "WiFi APs: " + String(status.wifiAPCount);
        display->drawStr(0, y, wifiText.c_str());
        y += 8;
    }

    // BLE stats
    if (status.bleDeviceCount > 0) {
        String bleText = "BLE: " + String(status.bleDeviceCount);
        display->drawStr(0, y, bleText.c_str());
        y += 8;
    }

    // Packet count
    if (status.packetCount > 0) {
        String pktText = "Pkts: " + String(status.packetCount);
        display->drawStr(0, y, pktText.c_str());
        y += 8;
    }

    // Signal strength (if applicable)
    if (status.signalStrength != 0) {
        String sigText = "Sig: " + String(status.signalStrength) + "dBm";
        display->drawStr(0, y, sigText.c_str());
    }
}

void Glass2HUD::drawFooter() {
    // Draw bottom separator and time if available
    display->drawHLine(0, GLASS2_HEIGHT - 10, GLASS2_WIDTH);

    display->setFont(u8g2_font_5x7_tf);

    // Show time if available (from main Bruce time system)
    extern char timeStr[];
    if (strlen(timeStr) > 0) {
        display->drawStr(0, GLASS2_HEIGHT - 2, timeStr);
    }

    // Show packet rate on right
    if (status.packetCount > 0 && millis() - status.timestamp > 0) {
        float pps = (float)status.packetCount / ((millis() - status.timestamp) / 1000.0);
        String ppsText = String(pps, 1) + "/s";
        int textWidth = display->getStrWidth(ppsText.c_str());
        display->drawStr(GLASS2_WIDTH - textWidth, GLASS2_HEIGHT - 2, ppsText.c_str());
    }
}

void Glass2HUD::enable(bool enabled) {
    displayEnabled = enabled;
    if (!enabled && initialized && display) {
        display->clearBuffer();
        display->sendBuffer();
    }
}

// Status update functions
void Glass2HUD::setModule(const String& module) {
    status.activeModule = module;
    status.timestamp = millis();
}

void Glass2HUD::setPayload(const String& payload) {
    status.currentPayload = payload;
}

void Glass2HUD::setAction(const String& action) {
    status.lastAction = action;
}

void Glass2HUD::setSignalStrength(int strength) {
    status.signalStrength = strength;
}

void Glass2HUD::incrementPacketCount() {
    status.packetCount++;
}

void Glass2HUD::resetPacketCount() {
    status.packetCount = 0;
    status.timestamp = millis();
}

void Glass2HUD::setWifiAPCount(int count) {
    status.wifiAPCount = count;
}

void Glass2HUD::setBLEDeviceCount(int count) {
    status.bleDeviceCount = count;
}

void Glass2HUD::setScanning(bool scanning) {
    status.isScanning = scanning;
}

void Glass2HUD::setSDCardPresent(bool present) {
    status.sdCardPresent = present;
}

void Glass2HUD::setWifiConnected(bool connected) {
    status.wifiConnected = connected;
}

void Glass2HUD::setBLEActive(bool active) {
    status.bleActive = active;
}