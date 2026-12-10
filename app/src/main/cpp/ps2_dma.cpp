#include "ps2_dma.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2DMA::PS2DMA(PS2Memory& m) : mem(m), transferred(0) {
    reset();
}
void PS2DMA::reset() {
    for (int i = 0; i < 10; i++) channels[i] = DmaChannel();
    transferred = 0;
    gifQueue.clear();
    vifQueue[0].clear();
    vifQueue[1].clear();
}

void PS2DMA::queueGifPacket(const std::vector<uint8_t>& data) {
    if (!data.empty()) gifQueue.push_back(data);
}

bool PS2DMA::hasGifPacket() const { return !gifQueue.empty(); }

std::vector<uint8_t> PS2DMA::takeGifPacket() {
    if (gifQueue.empty()) return {};
    std::vector<uint8_t> pkt = gifQueue.front();
    gifQueue.erase(gifQueue.begin());
    return pkt;
}
void PS2DMA::startChannel(int ch, uint32_t madr, uint32_t bcr) {
    if (ch < 0 || ch >= 10) return;
    channels[ch].madr = madr;
    channels[ch].bcr = bcr;
    channels[ch].chcr = 0x01000100;
    LOGI("DMA ch%d start madr=0x%08X bcr=0x%08X", ch, madr, bcr);
}
void PS2DMA::tick() {
    for (int i = 0; i < 10; i++) {
        if ((channels[i].chcr & 0x01000000) == 0) continue;
        uint32_t size = channels[i].bcr & 0xFFFF;
        uint32_t count = (channels[i].bcr >> 16) & 0xFFFF;
        uint32_t total = size * count;
        if (total > 0 && total < 1024 * 1024) {
            transferred += total;
            channels[i].transferred += total;
            if (i == 2) {
                std::vector<uint8_t> pkt(total);
                mem.readBlock(channels[i].madr, pkt.data(), total);
                gifQueue.push_back(pkt);
                LOGI("DMA ch2 GIF: %u byte dari 0x%08X", total, channels[i].madr);
            } else if (i == 0 || i == 1) {
                std::vector<uint8_t> pkt(total);
                mem.readBlock(channels[i].madr, pkt.data(), total);
                vifQueue[i].push_back(pkt);
                LOGI("DMA ch%d VIF%d: %u byte dari 0x%08X", i, i, total, channels[i].madr);
            }
        }
        channels[i].chcr &= ~0x01000000;
    }
}
uint64_t PS2DMA::getTransferred() const { return transferred; }
bool PS2DMA::hasVifPacket(int unit) const {
    if (unit < 0 || unit > 1) return false;
    return !vifQueue[unit].empty();
}
std::vector<uint8_t> PS2DMA::takeVifPacket(int unit) {
    if (unit < 0 || unit > 1 || vifQueue[unit].empty()) return {};
    std::vector<uint8_t> pkt = vifQueue[unit].front();
    vifQueue[unit].erase(vifQueue[unit].begin());
    return pkt;
}
