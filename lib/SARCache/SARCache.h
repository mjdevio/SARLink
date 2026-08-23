#pragma once

#include <Packet.h>
#include "../src/helpers/ContactInfo.h"

struct CachedPacket {
    mesh::Packet packet;
    ContactInfo recipient;
    uint8_t retry_count;
};

class SARCache {
public:
    static const int MAX_CACHE_SIZE = 20;

    SARCache() : head(0), tail(0), count(0) {}

    bool push(const mesh::Packet& packet, const ContactInfo& recipient, uint8_t retry_count) {
        if (count == MAX_CACHE_SIZE) {
            // Buffer full, drop the oldest
            head = (head + 1) % MAX_CACHE_SIZE;
            count--;
        }

        cache[tail].packet = packet;
        cache[tail].recipient = recipient;
        cache[tail].retry_count = retry_count;
        tail = (tail + 1) % MAX_CACHE_SIZE;
        count++;
        return true;
    }

    CachedPacket* getItem(int index) {
        if (index < 0 || index >= count || index >= MAX_CACHE_SIZE) return nullptr;
        return &cache[(head + index) % MAX_CACHE_SIZE];
    }

    bool removeItem(int index) {
        if (index < 0 || index >= count || index >= MAX_CACHE_SIZE) return false;

        // int actual_index = (head + index) % MAX_CACHE_SIZE;

        // Shift items back to fill the gap
        // We can do this efficiently, but for a small array of 20, a simple loop works.
        // It's easier to shift everything from actual_index+1 to tail-1 backwards.
        for (int i = index; i < count - 1; ++i) {
            int curr = (head + i) % MAX_CACHE_SIZE;
            int next = (head + i + 1) % MAX_CACHE_SIZE;
            cache[curr] = cache[next];
        }

        tail = (tail - 1 + MAX_CACHE_SIZE) % MAX_CACHE_SIZE;
        count--;
        return true;
    }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

private:
    CachedPacket cache[MAX_CACHE_SIZE];
    int head;
    int tail;
    int count;
};
