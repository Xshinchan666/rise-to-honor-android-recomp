#include "ps2_spu.h"
#include <cmath>
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2SPU::PS2SPU() : spuRam(SPU_RAM_SIZE, 0), keyOnMask(0), ticks(0), phase(0) {
    for (int i = 0; i < 24; i++) {
        voiceAddr[i] = 0; voicePos[i] = 0;
        vagS1[i] = 0; vagS2[i] = 0; vagBlockOff[i] = 0; vagBufIdx[i] = 28;
        voiceAdpcm[i] = true; vagEnd[i] = false;
        for (int j = 0; j < 28; j++) vagBuf[i][j] = 0;
    }
}
void PS2SPU::reset() {
    for (size_t i = 0; i < spuRam.size(); i++) spuRam[i] = 0;
    keyOnMask = 0;
    ticks = 0;
    phase = 0;
    for (int i = 0; i < 24; i++) {
        vagS1[i] = 0; vagS2[i] = 0; vagBlockOff[i] = 0; vagBufIdx[i] = 28;
        voiceAdpcm[i] = true; vagEnd[i] = false;
    }
}
void PS2SPU::keyOn(int voice) {
    if (voice < 0 || voice >= 24) return;
    keyOnMask |= (1u << voice);
    voicePos[voice] = 0;
    vagS1[voice] = 0;
    vagS2[voice] = 0;
    vagBlockOff[voice] = 0;
    vagBufIdx[voice] = 28;
    vagEnd[voice] = false;
    LOGI("SPU keyOn voice %d addr=0x%X adpcm=%d", voice, voiceAddr[voice], voiceAdpcm[voice] ? 1 : 0);
}
void PS2SPU::setVoiceAdpcm(int voice, bool on) {
    if (voice < 0 || voice >= 24) return;
    voiceAdpcm[voice] = on;
}
int16_t PS2SPU::decodeVagSample(int voice) {
    if (vagBufIdx[voice] >= 28) {
        uint32_t base = (voiceAddr[voice] + vagBlockOff[voice]) % SPU_RAM_SIZE;
        if (base + 16 > SPU_RAM_SIZE) { keyOff(voice); return 0; }
        uint8_t head = spuRam[base];
        uint8_t flags = spuRam[base + 1];
        int shift = head & 0x0F;
        int filter = (head >> 4) & 0x0F;
        static const int coef[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};
        int f0 = 0, f1 = 0;
        if (filter >= 0 && filter <= 4) { f0 = coef[filter][0]; f1 = coef[filter][1]; }
        for (int i = 0; i < 28; i++) {
            uint8_t byte = spuRam[base + 2 + (i / 2)];
            int nib = (i % 2 == 0) ? (byte & 0x0F) : ((byte >> 4) & 0x0F);
            int v = (nib & 0x8) ? nib - 16 : nib;
            int32_t s = (int32_t)((int16_t)(v << 12) >> shift);
            s += (vagS1[voice] * f0 + vagS2[voice] * f1) >> 6;
            if (s > 32767) s = 32767;
            if (s < -32768) s = -32768;
            vagBuf[voice][i] = (int16_t)s;
            vagS2[voice] = vagS1[voice];
            vagS1[voice] = (int16_t)s;
        }
        vagBlockOff[voice] += 16;
        vagBufIdx[voice] = 0;
        if (flags & 0x01) vagEnd[voice] = true;
        if (flags & 0x04) {
            vagS1[voice] = 0;
            vagS2[voice] = 0;
        }
    }
    int16_t s = vagBuf[voice][vagBufIdx[voice]++];
    if (vagBufIdx[voice] >= 28 && vagEnd[voice]) keyOff(voice);
    return s;
}
void PS2SPU::setVoiceAddr(int voice, uint32_t addr) {
    if (voice < 0 || voice >= 24) return;
    voiceAddr[voice] = addr % SPU_RAM_SIZE;
}
void PS2SPU::upload(const uint8_t* data, size_t size, uint32_t offset) {
    if (!data || size == 0) return;
    uint32_t off = offset % SPU_RAM_SIZE;
    size_t n = size;
    if ((size_t)off + n > SPU_RAM_SIZE) n = SPU_RAM_SIZE - off;
    memcpy(spuRam.data() + off, data, n);
    LOGI("SPU upload %zu byte ke 0x%X", n, off);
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
    for (int i = 0; i < count; i++) {
        int32_t mix = 0;
        bool anySample = false;
        for (int v = 0; v < 24; v++) {
            if (!(keyOnMask & (1u << v))) continue;
            int16_t s = 0;
            if (voiceAdpcm[v]) {
                s = decodeVagSample(v);
            } else {
                uint32_t idx = (voiceAddr[v] + voicePos[v] * 2) % (SPU_RAM_SIZE - 1);
                s = (int16_t)(spuRam[idx] | (spuRam[idx + 1] << 8));
                voicePos[v]++;
            }
            if (s != 0) anySample = true;
            mix += s;
        }
        double s = 0;
        if (anySample) {
            s = mix;
        } else if (active > 0) {
            s = 12000.0 * sin(phase);
            phase += 2.0 * 3.141592653589793 * 440.0 / SAMPLE_RATE;
            if (phase > 2.0 * 3.141592653589793) phase -= 2.0 * 3.141592653589793;
        }
        if (s > 32767) s = 32767;
        if (s < -32768) s = -32768;
        out[i] = (int16_t)s;
    }
}
int PS2SPU::getActiveVoices() const {
    int n = 0;
    for (int i = 0; i < 24; i++) if (keyOnMask & (1u << i)) n++;
    return n;
}
