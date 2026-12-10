#pragma once
#include "ps2_memory.h"
#include "ps2_memcard.h"
#include <cstdint>
#include <string>
#include <vector>
class PS2IOP {
public:
    explicit PS2IOP(PS2Memory& mem);
    void reset(uint32_t entry);
    void step();
    uint32_t getPc() const;
    void setTimerTarget(int t, uint32_t v);
    void setTimerMode(int t, uint32_t v);
    uint32_t getTimerCount(int t) const;
    bool getTimerIrq(int t) const;
    void clearTimerIrq(int t);
    uint64_t getSteps() const;
    bool isHalted() const;
    bool loadModule(const std::string& name);
    int32_t callModule(const std::string& name, uint32_t funcNo);
    int32_t callModuleWithArgs(const std::string& name, uint32_t funcNo, uint32_t a0, uint32_t a1);
    void setPadButtons(uint16_t b);
    void setAnalog(uint8_t lx, uint8_t ly, uint8_t rx, uint8_t ry);
    void setAnalogMode(bool on);
    uint16_t getPadButtons() const;
    uint32_t getReg(int i) const;
    void setReg(int i, uint32_t v);
    int32_t writePadData(uint32_t addr);
    void attachMemcard(PS2Memcard* mc);
    int32_t mcRead(uint32_t page, uint32_t bufAddr);
    int32_t mcWrite(uint32_t page, uint32_t bufAddr);
    bool isModuleLoaded(const std::string& name) const;
    uint32_t getModuleCount() const;
    std::string getLoadedModules() const;
private:
    PS2Memory& mem;
    uint32_t regs[32];
    uint32_t cop0[32];
    uint8_t analogLx = 128, analogLy = 128, analogRx = 128, analogRy = 128;
    bool analogMode = false;
    uint32_t timerCount[3];
    uint32_t timerTarget[3];
    uint32_t timerMode[3];
    bool timerIrq[3];
    void tickTimers();
    void triggerException(uint32_t excCode, uint32_t epc);
    uint32_t pc;
    uint32_t nextPc;
    uint64_t steps;
    bool halted;
    std::vector<std::string> modules;
    uint16_t padButtons = 0xFFFF;
    PS2Memcard* memcard = nullptr;
    void writeReg(int i, uint32_t v);
};
