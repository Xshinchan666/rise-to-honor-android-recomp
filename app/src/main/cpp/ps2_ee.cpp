#include "ps2_ee.h"
#include <cstring>
#include <cmath>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2EE::PS2EE(PS2Memory& m) : mem(m), pc(0), nextPc(0), steps(0), halted(false), hi(0), lo(0) {
    for (int i = 0; i < 32; i++) { regs[i] = 0; cop0[i] = 0; fpr[i] = 0.0f; }
    fcc = false;
    for (int i = 0; i < 48; i++) tlb[i] = TlbEntry();
    for (int i = 0; i < 4; i++) { timerCount[i] = 0; timerTarget[i] = 0; timerMode[i] = 0; timerIrq[i] = false; }
}
void PS2EE::tickTimers() {
    for (int t = 0; t < 4; t++) {
        if ((timerMode[t] & 0x1) == 0) continue;
        timerCount[t]++;
        if (timerTarget[t] != 0 && timerCount[t] >= timerTarget[t]) {
            timerIrq[t] = true;
            if (timerMode[t] & 0x2) timerCount[t] = 0;
            LOGI("EE timer %d mencapai target %u", t, timerTarget[t]);
        }
    }
}
void PS2EE::setTimerTarget(int t, uint32_t v) { if (t >= 0 && t < 4) timerTarget[t] = v; }
void PS2EE::setTimerMode(int t, uint32_t v) { if (t >= 0 && t < 4) timerMode[t] = v; }
uint32_t PS2EE::getTimerCount(int t) const { return (t >= 0 && t < 4) ? timerCount[t] : 0; }
bool PS2EE::getTimerIrq(int t) const { return (t >= 0 && t < 4) ? timerIrq[t] : false; }
void PS2EE::clearTimerIrq(int t) { if (t >= 0 && t < 4) timerIrq[t] = false; }
void PS2EE::tlbWrite(uint32_t idx) {
    if (idx >= 48) return;
    tlb[idx].hi = cop0[10];
    tlb[idx].lo0 = cop0[2];
    tlb[idx].lo1 = cop0[3];
    tlb[idx].mask = cop0[5];
    LOGI("EE TLB tulis idx=%u hi=0x%08X lo0=0x%08X lo1=0x%08X", idx, tlb[idx].hi, tlb[idx].lo0, tlb[idx].lo1);
}
void PS2EE::tlbProbe() {
    uint32_t vpn2 = cop0[10] & ~0x1FFFu;
    for (uint32_t i = 0; i < 48; i++) {
        if ((tlb[i].hi & ~0x1FFFu) == vpn2) {
            cop0[0] = i;
            return;
        }
    }
    cop0[0] = 0x80000000;
}
void PS2EE::tlbRead(uint32_t idx) {
    if (idx >= 48) return;
    cop0[10] = tlb[idx].hi;
    cop0[2] = tlb[idx].lo0;
    cop0[3] = tlb[idx].lo1;
    cop0[5] = tlb[idx].mask;
}
void PS2EE::reset(uint32_t entry) {
    for (int i = 0; i < 32; i++) { regs[i] = 0; cop0[i] = 0; fpr[i] = 0.0f; }
    hi = 0;
    lo = 0;
    fcc = false;
    for (int i = 0; i < 48; i++) tlb[i] = TlbEntry();
    for (int i = 0; i < 4; i++) { timerCount[i] = 0; timerTarget[i] = 0; timerMode[i] = 0; timerIrq[i] = false; }
    pc = entry;
    nextPc = entry + 4;
    steps = 0;
    halted = false;
    regs[29] = 0x01FFFF00;
    cop0[12] = 0x00000001;
}
void PS2EE::writeReg(int i, uint32_t v) {
    if (i != 0) regs[i] = v;
}
uint32_t PS2EE::getPc() const { return pc; }
void PS2EE::setPc(uint32_t v) { pc = v; nextPc = v + 4; }
void PS2EE::triggerInterrupt(uint32_t cause) {
    if (halted) return;
    uint32_t status = cop0[12];
    if ((status & 0x1) == 0) return;
    cop0[14] = pc;
    cop0[13] = (cop0[13] & ~0x7Cu) | ((cause & 0x1F) << 2);
    cop0[12] = status | 0x2;
    pc = 0x80000180;
    nextPc = pc + 4;
    LOGI("EE interrupt cause=%u EPC=0x%08X", cause, cop0[14]);
}
uint32_t PS2EE::getReg(int i) const { return (i >= 0 && i < 32) ? regs[i] : 0; }
void PS2EE::setReg(int i, uint32_t v) { writeReg(i, v); }
uint64_t PS2EE::getSteps() const { return steps; }
bool PS2EE::isHalted() const { return halted; }
void PS2EE::halt() { halted = true; }
uint32_t PS2EE::getHi() const { return hi; }
uint32_t PS2EE::getLo() const { return lo; }
static float bitsToFloat(uint32_t b) {
    float f;
    memcpy(&f, &b, 4);
    return f;
}
static uint32_t floatToBits(float f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    return b;
}
double PS2EE::getD(int i) const {
    int p = i & 0x1E;
    uint64_t bits = ((uint64_t)floatToBits(fpr[p + 1]) << 32) | floatToBits(fpr[p]);
    double d = 0;
    memcpy(&d, &bits, 8);
    return d;
}
void PS2EE::setD(int i, double v) {
    int p = i & 0x1E;
    uint64_t bits = 0;
    memcpy(&bits, &v, 8);
    fpr[p] = bitsToFloat((uint32_t)(bits & 0xFFFFFFFFu));
    fpr[p + 1] = bitsToFloat((uint32_t)(bits >> 32));
}
void PS2EE::triggerException(uint32_t excCode, uint32_t epc) {
    exceptionCount++;
    cop0[14] = epc;
    cop0[13] = (cop0[13] & ~0x7Cu) | ((excCode & 0x1F) << 2);
    cop0[12] |= 0x2;
    nextPc = 0x80000180;
}
uint32_t PS2EE::getLastSyscall() const { return lastSyscall; }
uint32_t PS2EE::getExceptionCount() const { return exceptionCount; }
void PS2EE::step() {
    if (halted) return;
    uint32_t instr = mem.read32(pc);
    uint32_t curPc = pc;
    pc = nextPc;
    nextPc = pc + 4;
    steps++;
    tickTimers();
    if (!(cop0[12] & 0x2)) {
        for (int t = 0; t < 4; t++) {
            if (timerIrq[t]) {
                timerIrq[t] = false;
                LOGI("EE timer %d interrupt -> 0x80000180", t);
                triggerInterrupt(0);
                break;
            }
        }
    }
    uint32_t op = (instr >> 26) & 0x3F;
    uint32_t rs = (instr >> 21) & 0x1F;
    uint32_t rt = (instr >> 16) & 0x1F;
    uint32_t rd = (instr >> 11) & 0x1F;
    uint32_t funct = instr & 0x3F;
    int32_t imm = (int16_t)(instr & 0xFFFF);
    uint32_t uimm = instr & 0xFFFF;
    uint32_t sa = (instr >> 6) & 0x1F;
    if (op == 0) {
        switch (funct) {
            case 0x00: writeReg(rd, regs[rt] << sa); break;
            case 0x02: writeReg(rd, regs[rt] >> sa); break;
            case 0x03: writeReg(rd, (int32_t)regs[rt] >> sa); break;
            case 0x04: writeReg(rd, regs[rt] << (regs[rs] & 0x1F)); break;
            case 0x06: writeReg(rd, regs[rt] >> (regs[rs] & 0x1F)); break;
            case 0x07: writeReg(rd, (int32_t)regs[rt] >> (regs[rs] & 0x1F)); break;
            case 0x08: nextPc = regs[rs]; break;
            case 0x09: writeReg(rd, curPc + 8); nextPc = regs[rs]; break;
            case 0x0A: if (regs[rt] == 0) writeReg(rd, regs[rs]); break;
            case 0x0B: if (regs[rt] != 0) writeReg(rd, regs[rs]); break;
            case 0x0F: break;
            case 0x30: if ((int32_t)regs[rs] >= (int32_t)regs[rt]) { cop0[14] = curPc; cop0[13] = (cop0[13] & ~0x7Cu) | (13 << 2); cop0[12] |= 0x2; nextPc = 0x80000180; LOGI("EE trap TGE pc=0x%08X", curPc); } break;
            case 0x31: if (regs[rs] >= regs[rt]) { cop0[14] = curPc; cop0[13] = (cop0[13] & ~0x7Cu) | (13 << 2); cop0[12] |= 0x2; nextPc = 0x80000180; LOGI("EE trap TGEU pc=0x%08X", curPc); } break;
            case 0x32: if ((int32_t)regs[rs] < (int32_t)regs[rt]) { cop0[14] = curPc; cop0[13] = (cop0[13] & ~0x7Cu) | (13 << 2); cop0[12] |= 0x2; nextPc = 0x80000180; LOGI("EE trap TLT pc=0x%08X", curPc); } break;
            case 0x33: if (regs[rs] < regs[rt]) { cop0[14] = curPc; cop0[13] = (cop0[13] & ~0x7Cu) | (13 << 2); cop0[12] |= 0x2; nextPc = 0x80000180; LOGI("EE trap TLTU pc=0x%08X", curPc); } break;
            case 0x34: if (regs[rs] == regs[rt]) { cop0[14] = curPc; cop0[13] = (cop0[13] & ~0x7Cu) | (13 << 2); cop0[12] |= 0x2; nextPc = 0x80000180; LOGI("EE trap TEQ pc=0x%08X", curPc); } break;
            case 0x36: if (regs[rs] != regs[rt]) { cop0[14] = curPc; cop0[13] = (cop0[13] & ~0x7Cu) | (13 << 2); cop0[12] |= 0x2; nextPc = 0x80000180; LOGI("EE trap TNE pc=0x%08X", curPc); } break;
            case 0x0C: lastSyscall = (instr >> 6) & 0xFFFFF; triggerException(8, curPc); LOGI("EE syscall code=0x%05X a0=%u -> exception 0x80000180", lastSyscall, regs[4]); break;
            case 0x0D: halted = true; break;
            case 0x10: writeReg(rd, hi); break;
            case 0x11: hi = regs[rs]; break;
            case 0x12: writeReg(rd, lo); break;
            case 0x13: lo = regs[rs]; break;
            case 0x18: { int64_t r = (int64_t)(int32_t)regs[rs] * (int64_t)(int32_t)regs[rt]; lo = (uint32_t)r; hi = (uint32_t)(r >> 32); break; }
            case 0x19: { uint64_t r = (uint64_t)regs[rs] * (uint64_t)regs[rt]; lo = (uint32_t)r; hi = (uint32_t)(r >> 32); break; }
            case 0x1A: if (regs[rt] != 0) { lo = (uint32_t)((int32_t)regs[rs] / (int32_t)regs[rt]); hi = (uint32_t)((int32_t)regs[rs] % (int32_t)regs[rt]); } break;
            case 0x1B: if (regs[rt] != 0) { lo = regs[rs] / regs[rt]; hi = regs[rs] % regs[rt]; } break;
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
            case 0x2C: writeReg(rd, regs[rs] + regs[rt]); break;
            case 0x2D: writeReg(rd, regs[rs] + regs[rt]); break;
            case 0x2E: writeReg(rd, regs[rs] - regs[rt]); break;
            case 0x2F: writeReg(rd, regs[rs] - regs[rt]); break;
            case 0x38: writeReg(rd, regs[rt] << sa); break;
            case 0x3A: writeReg(rd, regs[rt] >> sa); break;
            case 0x3B: writeReg(rd, (int32_t)regs[rt] >> sa); break;
            case 0x3C: writeReg(rd, 0); break;
            case 0x3E: writeReg(rd, 0); break;
            case 0x3F: writeReg(rd, (int32_t)regs[rt] < 0 ? 0xFFFFFFFFu : 0u); break;
            default: break;
        }
        return;
    }
    if (op == 0x01) {
        switch (rt) {
            case 0x00: if ((int32_t)regs[rs] < 0) nextPc = curPc + 4 + (imm << 2); break;
            case 0x01: if ((int32_t)regs[rs] >= 0) nextPc = curPc + 4 + (imm << 2); break;
            case 0x02: if ((int32_t)regs[rs] < 0) nextPc = curPc + 4 + (imm << 2); else { pc = curPc + 8; nextPc = curPc + 12; } break;
            case 0x03: if ((int32_t)regs[rs] >= 0) nextPc = curPc + 4 + (imm << 2); else { pc = curPc + 8; nextPc = curPc + 12; } break;
            case 0x10: writeReg(31, curPc + 8); if ((int32_t)regs[rs] < 0) nextPc = curPc + 4 + (imm << 2); break;
            case 0x11: writeReg(31, curPc + 8); if ((int32_t)regs[rs] >= 0) nextPc = curPc + 4 + (imm << 2); break;
            case 0x12: writeReg(31, curPc + 8); if ((int32_t)regs[rs] < 0) nextPc = curPc + 4 + (imm << 2); else { pc = curPc + 8; nextPc = curPc + 12; } break;
            case 0x13: writeReg(31, curPc + 8); if ((int32_t)regs[rs] >= 0) nextPc = curPc + 4 + (imm << 2); else { pc = curPc + 8; nextPc = curPc + 12; } break;
            default: break;
        }
        return;
    }
    if (op == 0x10) {
        if (rs == 0x00) writeReg(rt, cop0[rd]);
        else if (rs == 0x04) cop0[rd] = regs[rt];
        else if (rs == 0x10) {
            if (funct == 0x0A) { cop0[12] |= 0x1; LOGI("EE EI: interrupt diaktifkan"); }
            else if (funct == 0x0B) { cop0[12] &= ~0x1u; LOGI("EE DI: interrupt dimatikan"); }
            else if (funct == 0x18) { nextPc = cop0[14]; cop0[12] &= ~0x2u; }
            else if (funct == 0x01) tlbRead(cop0[0] & 0x3F);
            else if (funct == 0x02) tlbWrite(cop0[0] & 0x3F);
            else if (funct == 0x06) {
                uint32_t wired = cop0[6] & 0x3F;
                uint32_t range = 48 - wired;
                uint32_t idx = range > 0 ? wired + (uint32_t)(steps % range) : wired;
                tlbWrite(idx);
            }
            else if (funct == 0x08) tlbProbe();
        }
        return;
    }
    if (op == 0x11) {
        uint32_t fs = (instr >> 11) & 0x1F;
        uint32_t ft = (instr >> 16) & 0x1F;
        uint32_t fd = (instr >> 6) & 0x1F;
        if (rs == 0x00) writeReg(rt, floatToBits(fpr[fs]));
        else if (rs == 0x04) fpr[fs] = bitsToFloat(regs[rt]);
        else if (rs == 0x08) {
            bool take = (rt & 0x1) ? fcc : !fcc;
            if (take) nextPc = curPc + 4 + (imm << 2);
            else if (rt == 0x02 || rt == 0x03) { pc = curPc + 8; nextPc = curPc + 12; }
        }
        else if (rs == 0x11) {
            switch (funct) {
                case 0x00: setD(fd, getD(fs) + getD(ft)); break;
                case 0x01: setD(fd, getD(fs) - getD(ft)); break;
                case 0x02: setD(fd, getD(fs) * getD(ft)); break;
                case 0x03: if (getD(ft) != 0.0) setD(fd, getD(fs) / getD(ft)); break;
                case 0x04: setD(fd, sqrt(getD(fs))); break;
                case 0x05: setD(fd, getD(fs) < 0.0 ? -getD(fs) : getD(fs)); break;
                case 0x06: setD(fd, getD(fs)); break;
                case 0x07: setD(fd, -getD(fs)); break;
                case 0x0C: writeReg(fd, (uint32_t)(int32_t)round(getD(fs))); break;
                case 0x0D: writeReg(fd, (uint32_t)(int32_t)trunc(getD(fs))); break;
                case 0x0E: writeReg(fd, (uint32_t)(int32_t)ceil(getD(fs))); break;
                case 0x0F: writeReg(fd, (uint32_t)(int32_t)floor(getD(fs))); break;
                case 0x20: fpr[fd] = (float)getD(fs); break;
                case 0x21: setD(fd, (double)fpr[fs]); break;
                case 0x24: writeReg(fd, (uint32_t)(int32_t)getD(fs)); break;
                case 0x30: fcc = false; break;
                case 0x31: fcc = isnan(getD(fs)) || isnan(getD(ft)); break;
                case 0x32: fcc = getD(fs) == getD(ft); break;
                case 0x33: fcc = isnan(getD(fs)) || isnan(getD(ft)) || getD(fs) == getD(ft); break;
                case 0x34: fcc = getD(fs) < getD(ft); break;
                case 0x35: fcc = isnan(getD(fs)) || isnan(getD(ft)) || getD(fs) < getD(ft); break;
                case 0x36: fcc = getD(fs) <= getD(ft); break;
                case 0x37: fcc = isnan(getD(fs)) || isnan(getD(ft)) || getD(fs) <= getD(ft); break;
                case 0x38: fcc = false; break;
                case 0x39: fcc = !(getD(fs) < getD(ft) || getD(fs) == getD(ft) || getD(fs) > getD(ft)); break;
                case 0x3A: fcc = getD(fs) == getD(ft); break;
                case 0x3B: fcc = !(getD(fs) < getD(ft) || getD(fs) > getD(ft)); break;
                case 0x3C: fcc = getD(fs) < getD(ft); break;
                case 0x3D: fcc = !(getD(fs) >= getD(ft)); break;
                case 0x3E: fcc = getD(fs) <= getD(ft); break;
                case 0x3F: fcc = !(getD(fs) > getD(ft)); break;
                default: break;
            }
        }
        else if (rs == 0x14) {
            switch (funct) {
                case 0x20: fpr[fd] = (float)(int32_t)regs[fs]; break;
                case 0x21: setD(fd, (double)(int32_t)regs[fs]); break;
                default: break;
            }
        }
        else if (rs == 0x10) {
            switch (funct) {
                case 0x00: fpr[fd] = fpr[fs] + fpr[ft]; break;
                case 0x01: fpr[fd] = fpr[fs] - fpr[ft]; break;
                case 0x02: fpr[fd] = fpr[fs] * fpr[ft]; break;
                case 0x03: if (fpr[ft] != 0.0f) fpr[fd] = fpr[fs] / fpr[ft]; break;
                case 0x04: fpr[fd] = sqrtf(fpr[fs]); break;
                case 0x05: fpr[fd] = fpr[fs] < 0.0f ? -fpr[fs] : fpr[fs]; break;
                case 0x0C: fpr[fd] = (float)(int32_t)roundf(fpr[fs]); break;
                case 0x0D: fpr[fd] = (float)(int32_t)truncf(fpr[fs]); break;
                case 0x0E: fpr[fd] = (float)(int32_t)ceilf(fpr[fs]); break;
                case 0x0F: fpr[fd] = (float)(int32_t)floorf(fpr[fs]); break;
                case 0x06: fpr[fd] = fpr[fs]; break;
                case 0x07: fpr[fd] = -fpr[fs]; break;
                case 0x20: fpr[fd] = (float)(int32_t)regs[fs]; break;
                case 0x24: writeReg(fd, (uint32_t)(int32_t)fpr[fs]); break;
                default: break;
            }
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
        case 0x14: if (regs[rs] == regs[rt]) nextPc = curPc + 4 + (imm << 2); break;
        case 0x15: if (regs[rs] != regs[rt]) nextPc = curPc + 4 + (imm << 2); break;
        case 0x16: if ((int32_t)regs[rs] <= 0) nextPc = curPc + 4 + (imm << 2); break;
        case 0x17: if ((int32_t)regs[rs] > 0) nextPc = curPc + 4 + (imm << 2); break;
        case 0x18: writeReg(rt, regs[rs] + (uint32_t)imm); break;
        case 0x19: writeReg(rt, regs[rs] + (uint32_t)imm); break;
        case 0x20: writeReg(rt, (int32_t)(int8_t)mem.read8(regs[rs] + (uint32_t)imm)); break;
        case 0x21: writeReg(rt, (int32_t)(int16_t)mem.read16(regs[rs] + (uint32_t)imm)); break;
        case 0x22: { uint32_t addr = regs[rs] + (uint32_t)imm; uint32_t al = addr & ~3u; uint32_t w = mem.read32(al); int sh = (3 - (int)(addr & 3)) * 8; uint32_t mask = 0xFFFFFFFFu << sh; writeReg(rt, (regs[rt] & ~mask) | (w << sh)); break; }
        case 0x23: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x24: writeReg(rt, mem.read8(regs[rs] + (uint32_t)imm)); break;
        case 0x25: writeReg(rt, mem.read16(regs[rs] + (uint32_t)imm)); break;
        case 0x26: { uint32_t addr = regs[rs] + (uint32_t)imm; uint32_t al = addr & ~3u; uint32_t w = mem.read32(al); int sh = (int)(addr & 3) * 8; uint32_t mask = 0xFFFFFFFFu >> sh; writeReg(rt, (regs[rt] & ~mask) | (w >> sh)); break; }
        case 0x27: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x28: mem.write8(regs[rs] + (uint32_t)imm, (uint8_t)regs[rt]); break;
        case 0x29: mem.write16(regs[rs] + (uint32_t)imm, (uint16_t)regs[rt]); break;
        case 0x2A: { uint32_t addr = regs[rs] + (uint32_t)imm; uint32_t al = addr & ~3u; int sh = (3 - (int)(addr & 3)) * 8; uint32_t old = mem.read32(al); uint32_t mask = 0xFFFFFFFFu << sh; mem.write32(al, (old & ~mask) | ((regs[rt] >> sh) << sh)); break; }
        case 0x2B: mem.write32(regs[rs] + (uint32_t)imm, regs[rt]); break;
        case 0x2E: { uint32_t addr = regs[rs] + (uint32_t)imm; uint32_t al = addr & ~3u; int sh = (int)(addr & 3) * 8; uint32_t old = mem.read32(al); uint32_t mask = 0xFFFFFFFFu >> sh; mem.write32(al, (old & ~mask) | ((regs[rt] << sh) & ~mask)); break; }
        case 0x2F: break;
        case 0x33: break;
        case 0x1A: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x1B: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x34: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x3C: mem.write32(regs[rs] + (uint32_t)imm, regs[rt]); writeReg(rt, 1); break;
        case 0x37: writeReg(rt, mem.read32(regs[rs] + (uint32_t)imm)); break;
        case 0x3F: mem.write32(regs[rs] + (uint32_t)imm, regs[rt]); break;
        case 0x30: {
            uint32_t addr = regs[rs] + (uint32_t)imm;
            writeReg(rt, mem.read32(addr));
            llAddr = addr;
            llValid = true;
            break;
        }
        case 0x38: {
            uint32_t addr = regs[rs] + (uint32_t)imm;
            if (llValid && llAddr == addr) {
                mem.write32(addr, regs[rt]);
                writeReg(rt, 1);
            } else {
                writeReg(rt, 0);
            }
            llValid = false;
            break;
        }
        default: break;
    }
}
