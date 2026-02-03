#ifndef __GLASS2_HUD_H__
#define __GLASS2_HUD_H__

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

// Glass2 Display Configuration
#define GLASS2_I2C_ADDR 0x3C  // Default I2C address for SH1107
#define GLASS2_WIDTH 128
#define GLASS2_HEIGHT 64
#define GLASS2_UPDATE_INTERVAL 250  // Update HUD every 250ms

// HUD Status Structure
struct HUDStatus {
    String firmwareName = "BRUCE";
    String firmwareVersion = "v3.2.1";
    String activeModule = "IDLE";
    String currentPayload = "";
    String lastAction = "Ready";
    int signalStrength = 0;
    int packetCount = 0;
    int wifiAPCount = 0;
    int bleDeviceCount = 0;
    bool isScanning = false;
    bool sdCardPresent = false;
    bool wifiConnected = false;
    bool bleActive = false;
    unsigned long timestamp = 0;
};

class Glass2HUD {
private:
    U8G2_SSD1309_128X64_NONAME0_F_HW_I2C *display;
    HUDStatus status;
    bool initialized = false;
    unsigned long lastUpdate = 0;
    bool displayEnabled = true;

    // Draw functions
    void drawHeader();
    void drawStatus();
    void drawStats();
    void drawFooter();

public:
    Glass2HUD();
    ~Glass2HUD();

    // Initialize Glass2 display on I2C
    bool begin(uint8_t sda_pin = GROVE_SDA, uint8_t scl_pin = GROVE_SCL);

    // Update HUD display
    void update();

    // Force immediate refresh
    void refresh();

    // Enable/disable display updates
    void enable(bool enabled = true);

    // Status update functions
    void setModule(const String& module);
    void setPayload(const String& payload);
    void setAction(const String& action);
    void setSignalStrength(int strength);
    void incrementPacketCount();
    void resetPacketCount();
    void setWifiAPCount(int count);
    void setBLEDeviceCount(int count);
    void setScanning(bool scanning);
    void setSDCardPresent(bool present);
    void setWifiConnected(bool connected);
    void setBLEActive(bool active);

    // Utility functions
    bool isInitialized() { return initialized; }
    bool isEnabled() { return displayEnabled; }
    HUDStatus& getStatus() { return status; }
};

// Global instance
extern Glass2HUD glass2HUD;

#endif // __GLASS2_HUD_H__