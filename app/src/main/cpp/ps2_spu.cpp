#include "ps2_spu.h"
#include <cmath>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2SPU::PS2SPU() : spuRam(SPU_RAM_SIZE, 0), keyOnMask(0), ticks(0), phase(0) {}
void PS2SPU::reset() {
    for (size_t i = 0; i < spuRam.size(); i++) spuRam[i] = 0;
    keyOnMask = 0;
    ticks = 0;
    phase = 0;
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
void PS2SPU::generateSamples(int16_t* out, int count) {
    if (!out || count <= 0) return;
    int active = getActiveVoices();
    double amp = active > 0 ? 12000.0 : 0.0;
    for (int i = 0; i < count; i++) {
        double s = amp * sin(phase);
        phase += 2.0 * 3.141592653589793 * 440.0 / SAMPLE_RATE;
        if (phase > 2.0 * 3.141592653589793) phase -= 2.0 * 3.141592653589793;
        out[i] = (int16_t)s;
    }
}
int PS2SPU::getActiveVoices() const {
    int n = 0;
    for (int i = 0; i < 24; i++) if (keyOnMask & (1u << i)) n++;
    return n;
}
