#pragma once
#include <cstdint>
#include <vector>
class PS2SPU {
public:
    static constexpr uint32_t SPU_RAM_SIZE = 512 * 1024;
    static constexpr int SAMPLE_RATE = 44100;
    PS2SPU();
    void reset();
    void keyOn(int voice);
    void keyOff(int voice);
    void setVolume(int voice, uint16_t left, uint16_t right);
    void setPitch(int voice, uint16_t pitch);
    void setAdsr(int voice, uint16_t adsr1, uint16_t adsr2);
    void setVoiceAddr(int voice, uint32_t addr);
    void setVoiceAdpcm(int voice, bool on);
    void upload(const uint8_t* data, size_t size, uint32_t offset);
    void tick();
    uint64_t getTicks() const;
    void generateSamples(int16_t* out, int count);
    void setReverb(bool on, uint16_t depth);
    int getActiveVoices() const;
private:
    std::vector<uint8_t> spuRam;
    uint32_t keyOnMask;
    uint64_t ticks;
    double phase;
    uint32_t voiceAddr[24];
    uint32_t voicePos[24];
    int16_t vagS1[24];
    int16_t vagS2[24];
    uint32_t vagBlockOff[24];
    uint32_t vagLoopStart[24];
    bool vagLoopEnd[24];
    int16_t vagBuf[24][28];
    int vagBufIdx[24];
    bool voiceAdpcm[24];
    bool vagEnd[24];
    uint16_t volL[24];
    uint16_t volR[24];
    uint16_t voicePitch[24];
    double pitchPos[24];
    uint16_t adsr1Reg[24];
    uint16_t adsr2Reg[24];
    uint8_t adsrPhase[24];
    double adsrLevel[24];
    int16_t curSample[24];
    bool reverbOn = false;
    uint16_t reverbDepth = 0;
    std::vector<int16_t> reverbBuf;
    size_t reverbPos = 0;
    int16_t decodeVagSample(int voice);
};
