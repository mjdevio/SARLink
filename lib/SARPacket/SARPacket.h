#pragma once

#include <stdint.h>

#define SAR_FLAG_SOS 0x01

struct SARData {
    uint32_t gps_compressed;
    uint8_t flags;
} __attribute__((packed));

class SARPacket {
public:
    static uint32_t compressGPS(float lat, float lon);
    static void decompressGPS(uint32_t comp, float& lat, float& lon);
};
