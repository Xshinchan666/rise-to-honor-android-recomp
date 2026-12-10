#pragma once
#include <cstdint>
#include <vector>
#include <array>
struct Vec4 {
    float x = 0, y = 0, z = 0, w = 0;
};
class PS2VU {
public:
    explicit PS2VU(int unit);
    void reset();
    void loadMicro(const uint8_t* data, size_t size);
    void loadMicroFromRam(const uint8_t* ram, uint32_t addr, uint32_t words);
    bool hasMicro() const;
    uint32_t getMicroAddr() const;
    void step();
    void run(uint32_t cycles);
    uint32_t getPc() const;
    Vec4 getAcc() const;
    uint64_t getSteps() const;
    bool isHalted() const;
    Vec4 getVf(int i) const;
    void writeData(uint32_t addr, const uint8_t* data, size_t size);
    void readData(uint32_t addr, uint8_t* out, size_t size) const;
    Vec4 readDataVec(uint32_t addr) const;
private:
    int unit;
    std::array<Vec4, 32> vf;
    uint32_t vi[16];
    std::vector<uint32_t> micro;
    std::vector<uint8_t> dataMem;
    uint32_t pc;
    uint64_t steps;
    bool halted;
    float q;
    Vec4 acc;
    bool microLoaded = false;
    uint32_t microAddr = 0;
};
