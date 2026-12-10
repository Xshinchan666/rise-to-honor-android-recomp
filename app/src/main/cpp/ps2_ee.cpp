#include "ps2_ee.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2EE::PS2EE(PS2Memory& m) : mem(m), pc(0), nextPc(0), steps(0), halted(false) {
    for (int i = 0; i < 32; i++) regs[i] = 0;
}
void PS2EE::reset(uint32_t entry) {
    for (int i = 0; i < 32; i++) regs[i] = 0;
    pc = entry;
    nextPc = entry + 4;
    steps = 0;
    halted = false;
    regs[29] = 0x01FFFF00;
}
void PS2EE::writeReg(int i, uint32_t v) {
    if (i != 0) regs[i] = v;
}
uint32_t PS2EE::getPc() const { return pc; }
uint32_t PS2EE::getReg(int i) const { return (i >= 0 && i < 32) ? regs[i] : 0; }
void PS2EE::setReg(int i, uint32_t v) { writeReg(i, v); }
uint64_t PS2EE::getSteps() const { return steps; }
bool PS2EE::isHalted() const { return halted; }
void PS2EE::halt() { halted = true; }
void PS2EE::step() {
    if (halted) return;
    uint32_t instr = mem.read32(pc);
    uint32_t curPc = pc;
    pc = nextPc;
    nextPc = pc + 4;
    steps++;
    uint32_t op = (instr >> 26) & 0x3F;
    uint32_t rs = (instr >> 21) & 0x1F;
    uint32_t rt = (instr >> 16) & 0x1F;
    uint32_t rd = (instr >> 11) & 0x1F;
    uint32_t funct = instr & 0x3F;
    int32_t imm = (int16_t)(instr & 0xFFFF);
    uint32_t uimm = instr & 0xFFFF;
    if (op == 0) {
        switch (funct) {
            case 0x00: writeReg(rd, regs[rt] << ((instr >> 6) & 0x1F)); break;
            case 0x02: writeReg(rd, regs[rt] >> ((instr >> 6) & 0x1F)); break;
            case 0x03: writeReg(rd, (int32_t)regs[rt] >> ((instr >> 6) & 0x1F)); break;
            case 0x08: nextPc = regs[rs]; break;
            case 0x09: writeReg(rd, curPc + 8); nextPc = regs[rs]; break;
            case 0x0C: LOGI("EE syscall %u", regs[4]); break;
            case 0x0D: halted = true; break;
            case 0x20: writeReg(rd, regs[rs] + regs[rt]); break;
            case 0x21: writeReg(rd, regs[rs] + regs[rt]); break;
            case 0x22: writeReg(rd, regs[rs] - regs[rt]); break;
            case 0x23: writeReg(rd, regs[rs] - regs[rt]); break;
            case 0x24: writeReg(rd, regs[rs] & regs[rt]); break;
            case 0x25: writeReg(rd, regs[rs] | regs[rt]); break;
            case 0x26: writeReg(rd, regs[rs] ^ regs[rt]); break;
            case 0x27: writeReg(rd, ~(regs[rs] | regs[rt])); break;
            case 0x2A: writeReg(rd, (int32_t)regs[rs] < (int32_t)regs[rt] ? 1 : 0); break;
            case 0x2B: writeReg(rd, regs[rs] < regs[rt] ? 1 : 0); break;
            default: break;
        }
        return;
    }
    switch (op) {
        case 0x02: nextPc = (curPc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); break;
        case 0x03: writeReg(31, curPc + 8); nextPc = (curPc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); break;
        case 0x04: if (regs[rs] == regs[rt]) nextPc = curPc + 4 + (imm << 2); break;
        case 0x05: if (regs[rs] != regs[rt]) nextPc = curPc + 4 + (imm << 2); break;
        case 0x06: if ((int32_t)regs[rs] <= 0) nextPc = curPc + 4 + (imm << 2); break;
        case 0x07: if ((int32_t)regs[rs] > 0) nextPc = curPc + 4 + (imm << 2); break;
        case 0x08: writeReg(rt, regs[rs] + (uint32_t)imm); break;
        case 0x09: writeReg(rt, regs[rs] + (uint32_t)imm); break;
        case 0x0A: writeReg(rt, (int32_t)regs[rs] < imm ? 1 : 0); break;
        case 0x0B: writeReg(rt, regs[rs] < (uint32_t)imm ? 1 : 0); break;
        case 0x0C: writeReg(rt, regs[rs] & uimm); break;
        case 0x0D: writeReg(rt, regs[rs] | uimm); break;
        case 0x0E: writeReg(rt, regs[rs] ^ uimm); break;
        case 0x0F: writeReg(rt, uimm << 16); break;
        case 0x20: writeReg(rt, (int32_t)(int8_t)mem.read8(regs[rs] + (uint32_t)imm)); break;
        case 0x21: writeReg(rt, (int32_t)(int16_t)mem.read16(regs[rs] + (uint32_t)imm)); break;
        case 0x23: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x24: writeReg(rt, mem.read8(regs[rs] + (uint32_t)imm)); break;
        case 0x25: writeReg(rt, mem.read16(regs[rs] + (uint32_t)imm)); break;
        case 0x28: mem.write8(regs[rs] + (uint32_t)imm, (uint8_t)regs[rt]); break;
        case 0x29: mem.write16(regs[rs] + (uint32_t)imm, (uint16_t)regs[rt]); break;
        case 0x2B: mem.write32(regs[rs] + (uint32_t)imm, regs[rt]); break;
        default: break;
    }
}
