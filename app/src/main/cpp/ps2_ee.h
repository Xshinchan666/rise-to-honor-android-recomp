#pragma once
#include "ps2_memory.h"
#include <cstdint>
#include <string>
class PS2EE {
public:
    explicit PS2EE(PS2Memory& mem);
    void reset(uint32_t entry);
    void step();
    uint32_t getPc() const;
    uint32_t getReg(int i) const;
    void setReg(int i, uint32_t v);
    uint64_t getSteps() const;
    bool isHalted() const;
    void halt();
private:
    PS2Memory& mem;
    uint32_t regs[32];
    uint32_t pc;
    uint32_t nextPc;
    uint64_t steps;
    bool halted;
    void writeReg(int i, uint32_t v);
};
