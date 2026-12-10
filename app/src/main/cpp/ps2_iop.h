#pragma once
#include "ps2_memory.h"
#include <cstdint>
#include <string>
#include <vector>
class PS2IOP {
public:
    explicit PS2IOP(PS2Memory& mem);
    void reset(uint32_t entry);
    void step();
    uint32_t getPc() const;
    uint64_t getSteps() const;
    bool isHalted() const;
    bool loadModule(const std::string& name);
    int32_t callModule(const std::string& name, uint32_t funcNo);
    bool isModuleLoaded(const std::string& name) const;
    uint32_t getModuleCount() const;
    std::string getLoadedModules() const;
private:
    PS2Memory& mem;
    uint32_t regs[32];
    uint32_t pc;
    uint32_t nextPc;
    uint64_t steps;
    bool halted;
    std::vector<std::string> modules;
    void writeReg(int i, uint32_t v);
};
