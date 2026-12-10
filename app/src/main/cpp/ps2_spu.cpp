#include "ps2_spu.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2SPU::PS2SPU() : spuRam(SPU_RAM_SIZE, 0), keyOnMask(0), ticks(0) {}
void PS2SPU::reset() {
    for (size_t i = 0; i < spuRam.size(); i++) spuRam[i] = 0;
    keyOnMask = 0;
    ticks = 0;
}
void PS2SPU::keyOn(int voice) {
    if (voice < 0 || voice >= 24) return;
    keyOnMask |= (1u << voice);
    LOGI("SPU keyOn voice %d", voice);
}
void PS2SPU::keyOff(int voice) {
    if (voice < 0 || voice >= 24) return;
    keyOnMask &= ~(1u << voice);
}
void PS2SPU::setVolume(int voice, uint16_t left, uint16_t right) {
    if (voice < 0 || voice >= 24) return;
    LOGI("SPU voice %d volume L=%u R=%u", voice, left, right);
}
void PS2SPU::tick() { ticks++; }
uint64_t PS2SPU::getTicks() const { return ticks; }
