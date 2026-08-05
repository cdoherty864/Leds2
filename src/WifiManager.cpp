#include "WiFiManager.h"
#include <ESPmDNS.h>

WiFiManager::WiFiManager(const char* ssid, const char* password,
                         uint32_t connectTimeoutMs, uint8_t maxRetries)
    : _ssid(ssid),
      _password(password),
      _connectionTimeoutMs(connectTimeoutMs),
      _maxRetries(maxRetries) {}

bool WiFiManager::begin() {
    WiFi.mode(WIFI_STA);

    // Route ESP32 WiFi events into this instance's handler.
    WiFi.onEvent([this](WiFiEvent_t event,  WiFiEventInfo_t info) { handleWiFiEvent(event, info); });

    for (uint8_t attempt = 1; attempt <= _maxRetries; ++attempt) {
        Serial.printf("[WiFi] Connecting to \"%s\" (attempt %u/%u)\n",
                      _ssid.c_str(), attempt, _maxRetries);

        WiFi.begin(_ssid.c_str(), _password.c_str());

        if (waitForConnection()) {
            Serial.printf("[WiFi] Connected. IP: %s\n",
                          WiFi.localIP().toString().c_str());

            if (MDNS.begin(MDNS_HOSTNAME)) {
                Serial.print("mDNS responder started: http://");
                Serial.print(MDNS_HOSTNAME);
                Serial.println(".local");
            } else {
                Serial.println("Error starting mDNS responder!");
            }

            // Advertise the HTTP service over mDNS (helps discovery tools find it)
            MDNS.addService("http", "tcp", 80);

            _wasConnected = true;
            return true;
        }

        Serial.println("[WiFi] Attempt failed, retrying...");
        WiFi.disconnect(true);
        delay(500);
    }

    Serial.println("[WiFi] Failed to connect after max retries.");
    return false;
}

bool WiFiManager::waitForConnection() {
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > _connectionTimeoutMs) {
            return false;
        }
        delay(200);
    }
    return true;
}

void WiFiManager::loop() {
    bool connectedNow = isConnected();

    if (_wasConnected && !connectedNow) {
        Serial.println("[WiFi] Connection lost, attempting reconnect...");
        begin();
    }

    _wasConnected = connectedNow;
}

bool WiFiManager::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

IPAddress WiFiManager::getIP() const {
    return WiFi.localIP();
}

void WiFiManager::disconnect() {
    WiFi.disconnect(true);
    _wasConnected = false;
}

void WiFiManager::onConnected(ConnectedCallback cb) {
    _onConnected = cb;
}

void WiFiManager::onDisconnected(DisconnectedCallback cb) {
    _onDisconnected = cb;
}

void WiFiManager::handleWiFiEvent(WiFiEvent_t event,  WiFiEventInfo_t info) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            if (_onConnected) {
                _onConnected(WiFi.localIP());
            }
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            if (_onDisconnected) {
                _onDisconnected();
            }
            break;
        default:
            break;
    }
}