#include "SARWeb.h"
#include "index.html.h"

SARWeb::SARWeb(uint16_t nodeId) : nodeId(nodeId), server(80), sendCallback(nullptr), messageCount(0), messageIndex(0) {
}

void SARWeb::begin() {
    setupAP();
    setupRoutes();
    server.begin();
}

void SARWeb::loop() {
    dnsServer.processNextRequest();
}

void SARWeb::onSend(MessageCallback callback) {
    sendCallback = callback;
}

void SARWeb::addMessage(const char* sender, const char* text) {
    strncpy(messages[messageIndex].sender, sender, sizeof(messages[messageIndex].sender) - 1);
    messages[messageIndex].sender[sizeof(messages[messageIndex].sender) - 1] = '\0';

    strncpy(messages[messageIndex].text, text, sizeof(messages[messageIndex].text) - 1);
    messages[messageIndex].text[sizeof(messages[messageIndex].text) - 1] = '\0';

    messageIndex = (messageIndex + 1) % MAX_MESSAGES;
    if (messageCount < MAX_MESSAGES) {
        messageCount++;
    }
}

void SARWeb::setupAP() {
    char ssid[32];
    snprintf(ssid, sizeof(ssid), "SARLink - %u", nodeId);

    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid);

    // Setup DNS Server for captive portal
    // Route all requests to SoftAP IP
    dnsServer.start(53, "*", WiFi.softAPIP());
}

void SARWeb::setupRoutes() {
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        if(!request->authenticate("admin", "1234")) {
            return request->requestAuthentication();
        }
        request->send(200, "text/html", index_html);
    });

    server.on("/generate_204", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->redirect("/");
    });

    server.on("/api/messages", HTTP_GET, [this](AsyncWebServerRequest *request) {
        if(!request->authenticate("admin", "1234")) {
            return request->requestAuthentication();
        }
        JsonDocument doc;
        JsonArray array = doc.to<JsonArray>();

        int start = messageCount < MAX_MESSAGES ? 0 : messageIndex;
        for (int i = 0; i < messageCount; i++) {
            int idx = (start + i) % MAX_MESSAGES;
            JsonObject msgObj = array.add<JsonObject>();
            msgObj["sender"] = messages[idx].sender;
            msgObj["text"] = messages[idx].text;
        }

        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });

    server.on(
        "/api/send",
        HTTP_POST,
        [](AsyncWebServerRequest *request) {
            if(!request->authenticate("admin", "1234")) {
                return request->requestAuthentication();
            }
            // We need to handle this in the body handler
        },
        NULL,
        [this](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
            if(!request->authenticate("admin", "1234")) {
                return;
            }
            this->handleSend(request, data, len, index, total);
        }
    );

    // Captive portal catch-all
    server.onNotFound([](AsyncWebServerRequest *request) {
        request->redirect("/");
    });
}

void SARWeb::handleSend(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    if (index == 0) {
        request->_tempObject = new String();
    }
    String* body = (String*)request->_tempObject;
    body->concat((const char*)data, len);

    if (index + len == total) {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, *body);

        if (!error && sendCallback) {
            const char* text = doc["text"] | "";
            float lat = doc["lat"] | 0.0f;
            float lon = doc["lon"] | 0.0f;
            bool isSOS = doc["isSOS"] | false;

            Serial.printf("SARWeb: Received POST message: '%s', lat: %f, lon: %f, SOS: %d\n", text, lat, lon, isSOS);

            addMessage("Me", text);
            sendCallback(text, lat, lon, isSOS);
            request->send(200, "application/json", "{\"status\":\"ok\"}");
        } else {
            request->send(400, "application/json", "{\"status\":\"error\"}");
        }

        delete body;
        request->_tempObject = nullptr;
    }
}
