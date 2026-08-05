#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "LedController.h"
#include "WiFiManager.h"

//const char* WIFI_SSID     = "Victure-52DD";
//const char* WIFI_PASSWORD = "109752dd";
// ----------------------------------

WiFiManager wifiManager(WIFI_SSID,WIFI_PASSWORD);
LedController ledController;

// ---------- Setup / Loop ----------
void setup() {
    Serial.begin(115200);
    delay(200);



    wifiManager.onConnected([] (const IPAddress& ip) {
        Serial.printf("[App] WiFi connected event, IP = %s\n", ip.toString().c_str());
     });

    wifiManager.onConnected([] (const IPAddress& ip) {
        Serial.printf("[App] WiFi connected event, IP = %s\n", ip.toString().c_str());
     });

    wifiManager.onDisconnected([]() {
      Serial.println("[App] Wifi disconnected event");
    });

    if (!wifiManager.begin()) {
        Serial.println("[App] Could not establish WiFi connection. Offline");
    };

    if (ledController.start()) {
        Serial.println("Web server started!");
    } else {
        Serial.println("Failed to start web server!");
    }
}

void loop() {
    ledController.handleLoop();
    delay(200);
}