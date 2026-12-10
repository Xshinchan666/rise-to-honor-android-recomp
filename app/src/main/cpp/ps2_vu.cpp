#include "ps2_vu.h"
#include <cstring>
#include <cmath>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2VU::PS2VU(int u) : unit(u), micro(4096, 0), dataMem(16 * 1024, 0), pc(0), steps(0), halted(false), q(0) {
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
    acc = Vec4();
    microLoaded = false;
    microAddr = 0;
    for (size_t i = 0; i < dataMem.size(); i++) dataMem[i] = 0;
}
void PS2VU::writeData(uint32_t addr, const uint8_t* data, size_t size) {
    if (!data || size == 0 || addr >= dataMem.size()) return;
    size_t n = size;
    if ((size_t)addr + n > dataMem.size()) n = dataMem.size() - addr;
    memcpy(dataMem.data() + addr, data, n);
}
void PS2VU::readData(uint32_t addr, uint8_t* out, size_t size) const {
    if (!out || size == 0 || addr >= dataMem.size()) return;
    size_t n = size;
    if ((size_t)addr + n > dataMem.size()) n = dataMem.size() - addr;
    memcpy(out, dataMem.data() + addr, n);
}
Vec4 PS2VU::readDataVec(uint32_t addr) const {
    Vec4 v;
    if (addr + 16 > dataMem.size()) return v;
    memcpy(&v.x, dataMem.data() + addr, 4);
    memcpy(&v.y, dataMem.data() + addr + 4, 4);
    memcpy(&v.z, dataMem.data() + addr + 8, 4);
    memcpy(&v.w, dataMem.data() + addr + 12, 4);
    return v;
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
Vec4 PS2VU::getAcc() const { return acc; }
void PS2VU::step() {
    if (halted || pc >= micro.size()) { halted = true; return; }
    uint32_t instr = micro[pc];
    uint32_t upper = instr >> 26;
    uint32_t fd = (instr >> 21) & 0x1F;
    uint32_t fs = (instr >> 16) & 0x1F;
    uint32_t ft = (instr >> 11) & 0x1F;
    pc++;
    steps++;
    if (upper >= 0x09 && upper <= 0x24) {
        uint32_t u = upper - 0x09;
        uint32_t op = u % 7;
        uint32_t comp = u / 7;
        float b = comp == 0 ? vf[ft].x : (comp == 1 ? vf[ft].y : (comp == 2 ? vf[ft].z : vf[ft].w));
        switch (op) {
            case 0: vf[fd].x = vf[fs].x + b; vf[fd].y = vf[fs].y + b; vf[fd].z = vf[fs].z + b; vf[fd].w = vf[fs].w + b; break;
            case 1: vf[fd].x = vf[fs].x - b; vf[fd].y = vf[fs].y - b; vf[fd].z = vf[fs].z - b; vf[fd].w = vf[fs].w - b; break;
            case 2: vf[fd].x = vf[fs].x * b; vf[fd].y = vf[fs].y * b; vf[fd].z = vf[fs].z * b; vf[fd].w = vf[fs].w * b; break;
            case 3: vf[fd].x = vf[fs].x * b + acc.x; vf[fd].y = vf[fs].y * b + acc.y; vf[fd].z = vf[fs].z * b + acc.z; vf[fd].w = vf[fs].w * b + acc.w; break;
            case 4: vf[fd].x = acc.x - vf[fs].x * b; vf[fd].y = acc.y - vf[fs].y * b; vf[fd].z = acc.z - vf[fs].z * b; vf[fd].w = acc.w - vf[fs].w * b; break;
            case 5: vf[fd].x = vf[fs].x < b ? vf[fs].x : b; vf[fd].y = vf[fs].y < b ? vf[fs].y : b; vf[fd].z = vf[fs].z < b ? vf[fs].z : b; vf[fd].w = vf[fs].w < b ? vf[fs].w : b; break;
            case 6: vf[fd].x = vf[fs].x > b ? vf[fs].x : b; vf[fd].y = vf[fs].y > b ? vf[fs].y : b; vf[fd].z = vf[fs].z > b ? vf[fs].z : b; vf[fd].w = vf[fs].w > b ? vf[fs].w : b; break;
        }
        return;
    }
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
        case 0x25: acc.x = vf[fs].x * vf[ft].x; acc.y = vf[fs].y * vf[ft].y; acc.z = vf[fs].z * vf[ft].z; acc.w = vf[fs].w * vf[ft].w; break;
        case 0x26: acc.x = acc.x - vf[fs].x * vf[ft].x; acc.y = acc.y - vf[fs].y * vf[ft].y; acc.z = acc.z - vf[fs].z * vf[ft].z; acc.w = acc.w - vf[fs].w * vf[ft].w; break;
        case 0x28: q = vf[ft].x == 0.0f ? (vf[fs].x >= 0.0f ? INFINITY : -INFINITY) : vf[fs].x / vf[ft].x; break;
        case 0x29: q = sqrtf(vf[fs].x); break;
        case 0x2A: q = vf[fs].x <= 0.0f ? INFINITY : 1.0f / sqrtf(vf[fs].x); break;
        case 0x2B: break;
        case 0x2C: vi[ft] = (uint32_t)vf[fs].x; break;
        case 0x2D: vf[fd].x = (float)vi[fs]; break;
        case 0x30: vf[fd].x = vf[fs].x + q; vf[fd].y = vf[fs].y + q; vf[fd].z = vf[fs].z + q; vf[fd].w = vf[fs].w + q; break;
        case 0x31: vf[fd].x = vf[fs].x * q + acc.x; vf[fd].y = vf[fs].y * q + acc.y; vf[fd].z = vf[fs].z * q + acc.z; vf[fd].w = vf[fs].w * q + acc.w; break;
        case 0x32: vf[fd] = vf[fs]; break;
        case 0x33: vf[fd] = acc; break;
        case 0x36: vi[fd] = vi[fs] + vi[ft]; break;
        case 0x37: vi[fd] = vi[fs] - vi[ft]; break;
        case 0x38: vi[fd] = vi[fs] + (uint32_t)(int32_t)(int16_t)((instr & 0x7FF) | ((instr & 0x400) ? 0xFFFFF800u : 0u)); break;
        case 0x39: vi[fd] = vi[fs] & vi[ft]; break;
        case 0x3A: vi[fd] = vi[fs] | vi[ft]; break;
        case 0x3B: vi[fd] = vi[fs] ^ vi[ft]; break;
        case 0x34: vf[fd] = vf[fs]; break;
        case 0x35: vf[fd] = acc; break;
        case 0x3F: halted = true; break;
        default: break;
    }
    vf[0] = Vec4();
}
void PS2VU::run(uint32_t cycles) {
    for (uint32_t i = 0; i < cycles && !halted; i++) step();
}
