#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <functional>

class WiFiManager {
public:
    using ConnectedCallback = std::function<void(const IPAddress&)>;
    using DisconnectedCallback = std::function<void()>;

    WiFiManager(const char* ssid, const char* password, uint32_t connectionTimeoutMs = 15000, uint8_t maxRetries = 5);

    bool begin();
    void loop();
    bool isConnected() const;
    IPAddress getIP() const;
    void disconnect();
    void onConnected(ConnectedCallback cb);
    void onDisconnected(DisconnectedCallback cb);

private:
    void handleWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info);
    bool waitForConnection();

    String _ssid;
    String _password;
    uint32_t _connectionTimeoutMs;
    uint8_t _maxRetries;
    bool _wasConnected = false;

    ConnectedCallback _onConnected;
    DisconnectedCallback _onDisconnected;
};