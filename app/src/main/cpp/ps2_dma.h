#pragma once
#include "ps2_memory.h"
#include <cstdint>
#include <vector>
struct DmaChannel {
    uint32_t madr = 0;
    uint32_t bcr = 0;
    uint32_t chcr = 0;
    uint32_t tadr = 0;
    uint64_t transferred = 0;
};
class PS2DMA {
public:
    explicit PS2DMA(PS2Memory& mem);
    void reset();
    void startChannel(int ch, uint32_t madr, uint32_t bcr);
    void tick();
    uint64_t getTransferred() const;
    void queueGifPacket(const std::vector<uint8_t>& data);
    bool hasVifPacket(int unit) const;
    std::vector<uint8_t> takeVifPacket(int unit);
    bool hasGifPacket() const;
    std::vector<uint8_t> takeGifPacket();
private:
    PS2Memory& mem;
    DmaChannel channels[10];
    uint64_t transferred;
    std::vector<std::vector<uint8_t>> gifQueue;
    std::vector<std::vector<uint8_t>> vifQueue[2];
};
