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
    void setPc(uint32_t pc);
    void triggerInterrupt(uint32_t cause);
    void triggerException(uint32_t excCode, uint32_t epc);
    uint32_t getLastSyscall() const;
    uint32_t getExceptionCount() const;
    void setTimerTarget(int t, uint32_t v);
    void setTimerMode(int t, uint32_t v);
    uint32_t getTimerCount(int t) const;
    bool getTimerIrq(int t) const;
    void clearTimerIrq(int t);
    uint32_t getReg(int i) const;
    void setReg(int i, uint32_t v);
    uint64_t getSteps() const;
    bool isHalted() const;
    void halt();
    uint32_t getHi() const;
    uint32_t getLo() const;
private:
    PS2Memory& mem;
    uint32_t regs[32];
    uint32_t cop0[32];
    uint32_t llAddr = 0;
    bool llValid = false;
    uint32_t timerCount[4];
    uint32_t timerTarget[4];
    uint32_t timerMode[4];
    bool timerIrq[4];
    void tickTimers();
    float fpr[32];
    bool fcc = false;
    double getD(int i) const;
    void setD(int i, double v);
    uint32_t hi;
    uint32_t lo;
    uint32_t lastSyscall = 0;
    uint32_t exceptionCount = 0;
    struct TlbEntry { uint32_t hi = 0, lo0 = 0, lo1 = 0, mask = 0; };
    TlbEntry tlb[48];
    void tlbWrite(uint32_t idx);
    void tlbProbe();
    void tlbRead(uint32_t idx);
    uint32_t pc;
    uint32_t nextPc;
    uint64_t steps;
    bool halted;
    void writeReg(int i, uint32_t v);
};
