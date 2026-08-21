#ifndef SARWEB_H
#define SARWEB_H

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <DNSServer.h>
#include <ArduinoJson.h>

struct WebMessage {
    char sender[32];
    char text[128];
};

class SARWeb {
public:
    SARWeb(uint16_t nodeId);
    void begin();
    void loop();

    // Callback when a message needs to be sent
    typedef void (*MessageCallback)(const char* text, float lat, float lon, bool isSOS);
    void onSend(MessageCallback callback);

    // Provide a new message to the UI
    void addMessage(const char* sender, const char* text);

private:
    uint16_t nodeId;
    DNSServer dnsServer;
    AsyncWebServer server;
    MessageCallback sendCallback;

    static const int MAX_MESSAGES = 20;
    WebMessage messages[MAX_MESSAGES];
    int messageCount;
    int messageIndex;

    void setupAP();
    void setupRoutes();
    void handleSend(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);
};

#endif // SARWEB_H
