#include "SARPacket.h"

uint32_t SARPacket::compressGPS(float lat, float lon) {
    uint16_t lat_comp = (uint16_t)(((lat + 90.0f) / 180.0f) * 65535.0f);
    uint16_t lon_comp = (uint16_t)(((lon + 180.0f) / 360.0f) * 65535.0f);
    return ((uint32_t)lat_comp << 16) | lon_comp;
}

void SARPacket::decompressGPS(uint32_t comp, float& lat, float& lon) {
    uint16_t lat_comp = (comp >> 16) & 0xFFFF;
    uint16_t lon_comp = comp & 0xFFFF;
    lat = ((float)lat_comp / 65535.0f) * 180.0f - 90.0f;
    lon = ((float)lon_comp / 65535.0f) * 360.0f - 180.0f;
}
