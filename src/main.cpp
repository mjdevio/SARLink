#include <Arduino.h>
#include "target.h"

#ifdef IS_HELTEC_V3
#ifndef ARDUINO_heltec_wifi_32_lora_V3
#define ARDUINO_heltec_wifi_32_lora_V3 1
#endif
#define HELTEC_NO_RADIO_INSTANCE 1
#define HELTEC_NO_DISPLAY_INSTANCE 1
#ifdef BLACK
#undef BLACK
#endif
#ifdef WHITE
#undef WHITE
#endif
#ifdef INVERSE
#undef INVERSE
#endif
#include <heltec_unofficial.h>
#endif

#include <helpers/ArduinoHelpers.h>
#include <helpers/SimpleMeshTables.h>
#include <helpers/StaticPoolPacketManager.h>
#include <SARWeb.h>
#include <SARPacket.h>

#define NODE_ID 1234
SARWeb web(NODE_ID);

int unread_messages = 0;

class SARMesh : public mesh::Mesh {
public:
    SARMesh(mesh::Radio& radio, mesh::MillisecondClock& ms, mesh::RNG& rng, mesh::RTCClock& rtc, mesh::PacketManager& mgr, mesh::MeshTables& tables)
        : mesh::Mesh(radio, ms, rng, rtc, mgr, tables) {}

    void onRawDataRecv(mesh::Packet* packet) override {
        // null terminate and copy the text
        char text[MAX_PACKET_PAYLOAD + 1];
        uint16_t len = packet->payload_len;
        if (len > MAX_PACKET_PAYLOAD) len = MAX_PACKET_PAYLOAD;
        memcpy(text, packet->payload, len);
        text[len] = '\0';

        Serial.printf("Received packet: '%s'\n", text);

        web.addMessage("Radio", text);
        unread_messages++;
    }
};

ArduinoMillis ms_clock;
StdRNG fast_rng;
SimpleMeshTables tables;
StaticPoolPacketManager pkt_mgr(16);

SARMesh the_mesh(radio_driver, ms_clock, fast_rng, rtc_clock, pkt_mgr, tables);

void onWebSend(const char* text, float lat, float lon, bool isSOS) {
    size_t len = strlen(text);
    mesh::Packet* packet = the_mesh.createRawData((const uint8_t*)text, len);
    if (packet) {
        packet->sar_data.gps_compressed = SARPacket::compressGPS(lat, lon);
        packet->sar_data.flags = isSOS ? SAR_FLAG_SOS : 0;
        Serial.printf("Transmitting packet: '%s'\n", text);
        the_mesh.sendFlood(packet);
    }
}

void setup() {
    Serial.begin(115200);
#ifdef IS_HELTEC_V3
    delay(3000);
    Serial.println("SARLink Booting...");
    heltec_setup();
#endif
    board.begin();
#ifdef DISPLAY_CLASS
    display.begin();
#endif
    radio_init();

    fast_rng.begin(radio_driver.getRngSeed());
    the_mesh.begin();

    web.onSend(onWebSend);
    web.begin();
}

unsigned long last_display_update = 0;

void loop() {
    the_mesh.loop();
    web.loop();

    unsigned long now = millis();
    if (now - last_display_update >= 2000) {
        last_display_update = now;

#ifdef DISPLAY_CLASS
        display.startFrame();
        display.clear();
        display.setCursor(0, 0);

        char buf[128];
        snprintf(buf, sizeof(buf), "Node ID: %d\nBatt: %dmV\nNodes: %d\nUnread: %d",
                 NODE_ID,
                 board.getBattMilliVolts(),
                 tables.getNumDirectDups() + tables.getNumFloodDups(),
                 unread_messages);

        display.print(buf);
        display.endFrame();
#endif
    }
}
