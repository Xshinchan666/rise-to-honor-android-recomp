#include "ps2_vu.h"
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2VU::PS2VU(int u) : unit(u), micro(4096, 0), pc(0), steps(0), halted(false), q(0) {
    for (int i = 0; i < 16; i++) vi[i] = 0;
    reset();
}
void PS2VU::reset() {
    for (int i = 0; i < 32; i++) vf[i] = Vec4();
    for (int i = 0; i < 16; i++) vi[i] = 0;
    pc = 0;
    steps = 0;
    halted = false;
    q = 0;
    microLoaded = false;
    microAddr = 0;
}
void PS2VU::loadMicro(const uint8_t* data, size_t size) {
    size_t words = size / 4;
    if (words > micro.size()) words = micro.size();
    for (size_t i = 0; i < words; i++) {
        uint32_t v = 0;
        memcpy(&v, data + i * 4, 4);
        micro[i] = v;
    }
    pc = 0;
    halted = false;
    microLoaded = true;
    microAddr = 0;
    LOGI("VU%d micro dimuat %zu kata", unit, words);
}
void PS2VU::loadMicroFromRam(const uint8_t* ram, uint32_t addr, uint32_t words) {
    if (!ram || addr >= 32u * 1024u * 1024u) return;
    size_t n = words;
    if (n > micro.size()) n = micro.size();
    if (addr + n * 4 > 32u * 1024u * 1024u) n = (32u * 1024u * 1024u - addr) / 4;
    for (size_t i = 0; i < n; i++) {
        uint32_t v = 0;
        memcpy(&v, ram + addr + i * 4, 4);
        micro[i] = v;
    }
    pc = 0;
    halted = false;
    microLoaded = true;
    microAddr = addr;
    LOGI("VU%d micro dimuat dari RAM 0x%08X %zu kata", unit, addr, n);
}
bool PS2VU::hasMicro() const { return microLoaded; }
uint32_t PS2VU::getMicroAddr() const { return microAddr; }
uint32_t PS2VU::getPc() const { return pc; }
uint64_t PS2VU::getSteps() const { return steps; }
bool PS2VU::isHalted() const { return halted; }
Vec4 PS2VU::getVf(int i) const { return (i >= 0 && i < 32) ? vf[i] : Vec4(); }
void PS2VU::step() {
    if (halted || pc >= micro.size()) { halted = true; return; }
    uint32_t instr = micro[pc];
    uint32_t upper = instr >> 26;
    uint32_t fd = (instr >> 21) & 0x1F;
    uint32_t fs = (instr >> 16) & 0x1F;
    uint32_t ft = (instr >> 11) & 0x1F;
    pc++;
    steps++;
    switch (upper) {
        case 0x00: vf[fd].x = vf[fs].x + vf[ft].x; vf[fd].y = vf[fs].y + vf[ft].y; vf[fd].z = vf[fs].z + vf[ft].z; vf[fd].w = vf[fs].w + vf[ft].w; break;
        case 0x01: vf[fd].x = vf[fs].x - vf[ft].x; vf[fd].y = vf[fs].y - vf[ft].y; vf[fd].z = vf[fs].z - vf[ft].z; vf[fd].w = vf[fs].w - vf[ft].w; break;
        case 0x02: vf[fd].x = vf[fs].x * vf[ft].x; vf[fd].y = vf[fs].y * vf[ft].y; vf[fd].z = vf[fs].z * vf[ft].z; vf[fd].w = vf[fs].w * vf[ft].w; break;
        case 0x03: vf[fd] = vf[fs]; break;
        case 0x04: vf[fd].x = vf[fs].x * vf[ft].x + vf[fd].x; vf[fd].y = vf[fs].y * vf[ft].y + vf[fd].y; vf[fd].z = vf[fs].z * vf[ft].z + vf[fd].z; vf[fd].w = vf[fs].w * vf[ft].w + vf[fd].w; break;
        case 0x05: vf[fd].x = -vf[fs].x; vf[fd].y = -vf[fs].y; vf[fd].z = -vf[fs].z; vf[fd].w = -vf[fs].w; break;
        case 0x06: vf[fd].x = vf[fs].x < 0 ? -vf[fs].x : vf[fs].x; vf[fd].y = vf[fs].y < 0 ? -vf[fs].y : vf[fs].y; vf[fd].z = vf[fs].z < 0 ? -vf[fs].z : vf[fs].z; vf[fd].w = vf[fs].w < 0 ? -vf[fs].w : vf[fs].w; break;
        case 0x07: vf[fd].x = vf[fs].x < vf[ft].x ? vf[fs].x : vf[ft].x; vf[fd].y = vf[fs].y < vf[ft].y ? vf[fs].y : vf[ft].y; vf[fd].z = vf[fs].z < vf[ft].z ? vf[fs].z : vf[ft].z; vf[fd].w = vf[fs].w < vf[ft].w ? vf[fs].w : vf[ft].w; break;
        case 0x08: vf[fd].x = vf[fs].x > vf[ft].x ? vf[fs].x : vf[ft].x; vf[fd].y = vf[fs].y > vf[ft].y ? vf[fs].y : vf[ft].y; vf[fd].z = vf[fs].z > vf[ft].z ? vf[fs].z : vf[ft].z; vf[fd].w = vf[fs].w > vf[ft].w ? vf[fs].w : vf[ft].w; break;
        case 0x09: vf[fd].x = vf[fs].x + vf[ft].w; vf[fd].y = vf[fs].y + vf[ft].w; vf[fd].z = vf[fs].z + vf[ft].w; vf[fd].w = vf[fs].w + vf[ft].w; break;
        case 0x3F: halted = true; break;
        default: break;
    }
    vf[0] = Vec4();
}
void PS2VU::run(uint32_t cycles) {
    for (uint32_t i = 0; i < cycles && !halted; i++) step();
}
