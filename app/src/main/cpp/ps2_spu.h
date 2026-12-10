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
    void tick();
    uint64_t getTicks() const;
    void generateSamples(int16_t* out, int count);
    int getActiveVoices() const;
private:
    std::vector<uint8_t> spuRam;
    uint32_t keyOnMask;
    uint64_t ticks;
    double phase;
};
