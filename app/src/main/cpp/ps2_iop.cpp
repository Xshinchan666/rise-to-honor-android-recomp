#include "ps2_iop.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2IOP::PS2IOP(PS2Memory& m) : mem(m), pc(0), nextPc(0), steps(0), halted(false) {
    for (int i = 0; i < 32; i++) { regs[i] = 0; cop0[i] = 0; }
    for (int i = 0; i < 3; i++) { timerCount[i] = 0; timerTarget[i] = 0; timerMode[i] = 0; timerIrq[i] = false; }
}
void PS2IOP::tickTimers() {
    for (int t = 0; t < 3; t++) {
        if ((timerMode[t] & 0x1) == 0) continue;
        timerCount[t]++;
        if (timerTarget[t] != 0 && timerCount[t] >= timerTarget[t]) {
            timerIrq[t] = true;
            if (timerMode[t] & 0x2) timerCount[t] = 0;
            LOGI("IOP timer %d mencapai target %u", t, timerTarget[t]);
        }
    }
}
void PS2IOP::setTimerTarget(int t, uint32_t v) { if (t >= 0 && t < 3) timerTarget[t] = v; }
void PS2IOP::setTimerMode(int t, uint32_t v) { if (t >= 0 && t < 3) timerMode[t] = v; }
uint32_t PS2IOP::getTimerCount(int t) const { return (t >= 0 && t < 3) ? timerCount[t] : 0; }
bool PS2IOP::getTimerIrq(int t) const { return (t >= 0 && t < 3) ? timerIrq[t] : false; }
void PS2IOP::clearTimerIrq(int t) { if (t >= 0 && t < 3) timerIrq[t] = false; }
void PS2IOP::triggerException(uint32_t excCode, uint32_t epc) {
    cop0[14] = epc;
    cop0[13] = (cop0[13] & ~0x7Cu) | ((excCode & 0x1F) << 2);
    cop0[12] |= 0x2;
    nextPc = 0x80000080;
    LOGI("IOP exception %u -> 0x80000080 (EPC=0x%08X)", excCode, epc);
}
void PS2IOP::reset(uint32_t entry) {
    for (int i = 0; i < 32; i++) { regs[i] = 0; cop0[i] = 0; }
    for (int i = 0; i < 3; i++) { timerCount[i] = 0; timerTarget[i] = 0; timerMode[i] = 0; timerIrq[i] = false; }
    pc = entry;
    nextPc = entry + 4;
    steps = 0;
    halted = false;
    regs[29] = 0x001FFFF0;
    modules.clear();
}

bool PS2IOP::loadModule(const std::string& name) {
    for (const auto& m : modules) {
        if (m == name) return true;
    }
    modules.push_back(name);
    LOGI("IOP modul dimuat: %s", name.c_str());
    return true;
}

uint32_t PS2IOP::getModuleCount() const { return (uint32_t)modules.size(); }

bool PS2IOP::isModuleLoaded(const std::string& name) const {
    for (const auto& m : modules) {
        if (m == name) return true;
    }
    return false;
}

int32_t PS2IOP::callModule(const std::string& name, uint32_t funcNo) {
    return callModuleWithArgs(name, funcNo, 0, 0);
}
void PS2IOP::setPadButtons(uint16_t b) { padButtons = b; }
uint16_t PS2IOP::getPadButtons() const { return padButtons; }
uint32_t PS2IOP::getReg(int i) const { return (i >= 0 && i < 32) ? regs[i] : 0; }
void PS2IOP::setReg(int i, uint32_t v) { writeReg(i, v); }
void PS2IOP::setAnalog(uint8_t lx, uint8_t ly, uint8_t rx, uint8_t ry) {
    analogLx = lx; analogLy = ly; analogRx = rx; analogRy = ry;
}
void PS2IOP::setAnalogMode(bool on) { analogMode = on; }
int32_t PS2IOP::writePadData(uint32_t addr) {
    if (addr == 0) return -1;
    mem.write8(addr, 0xFF);
    mem.write8(addr + 1, 0xFF);
    mem.write8(addr + 2, (uint8_t)(padButtons & 0xFF));
    mem.write8(addr + 3, (uint8_t)((padButtons >> 8) & 0xFF));
    if (analogMode) {
        mem.write8(addr + 4, analogRx);
        mem.write8(addr + 5, analogRy);
        mem.write8(addr + 6, analogLx);
        mem.write8(addr + 7, analogLy);
        LOGI("IOP padman tulis data pad analog 0x%04X lx=%u ly=%u rx=%u ry=%u ke 0x%08X", padButtons, analogLx, analogLy, analogRx, analogRy, addr);
        return 1;
    }
    LOGI("IOP padman tulis data pad 0x%04X ke 0x%08X", padButtons, addr);
    return 1;
}
void PS2IOP::attachMemcard(PS2Memcard* mc) { memcard = mc; }
int32_t PS2IOP::mcRead(uint32_t page, uint32_t bufAddr) {
    if (!memcard || !memcard->isOpen() || bufAddr == 0) return -1;
    uint8_t tmp[512];
    if (!memcard->readPage(page, tmp)) return -1;
    mem.writeBlock(bufAddr, tmp, 512);
    LOGI("IOP mcman baca halaman %u ke 0x%08X", page, bufAddr);
    return 0;
}
int32_t PS2IOP::mcWrite(uint32_t page, uint32_t bufAddr) {
    if (!memcard || !memcard->isOpen() || bufAddr == 0) return -1;
    uint8_t tmp[512];
    mem.readBlock(bufAddr, tmp, 512);
    if (!memcard->writePage(page, tmp)) return -1;
    memcard->save();
    LOGI("IOP mcman tulis halaman %u dari 0x%08X (disimpan)", page, bufAddr);
    return 0;
}
int32_t PS2IOP::callModuleWithArgs(const std::string& name, uint32_t funcNo, uint32_t a0, uint32_t a1) {
    if (!isModuleLoaded(name)) {
        LOGI("IOP panggil modul belum dimuat: %s func=%u", name.c_str(), funcNo);
        return -1;
    }
    if (name == "padman") {
        switch (funcNo) {
            case 1: return writePadData(a0);
            case 2: return 0;
            case 3: return 1;
            case 4: return 0;
            default: return 0;
        }
    }
    if (name == "cdvdman") {
        switch (funcNo) {
            case 1: return 1;
            case 2: return 1;
            case 3: return 1;
            case 4: return 1;
            case 5: return 1;
            default: return 0;
        }
    }
    if (name == "mcman") {
        switch (funcNo) {
            case 1: return 0;
            case 2: return (memcard && memcard->isOpen() && memcard->isFormatted()) ? 0 : -1;
            case 3: return mcRead(a0, a1);
            case 4: return mcWrite(a0, a1);
            default: return 0;
        }
    }
    if (name == "sio2man" || name == "spu2man") return 0;
    return 0;
}

std::string PS2IOP::getLoadedModules() const {
    std::string out;
    for (size_t i = 0; i < modules.size(); i++) {
        if (i > 0) out += ",";
        out += modules[i];
    }
    return out;
}
void PS2IOP::writeReg(int i, uint32_t v) {
    if (i != 0) regs[i] = v;
}
uint32_t PS2IOP::getPc() const { return pc; }
uint64_t PS2IOP::getSteps() const { return steps; }
bool PS2IOP::isHalted() const { return halted; }
void PS2IOP::step() {
    if (halted) return;
    uint32_t instr = mem.read32(pc);
    uint32_t curPc = pc;
    pc = nextPc;
    nextPc = pc + 4;
    steps++;
    tickTimers();
    if ((cop0[12] & 0x1) && !(cop0[12] & 0x2)) {
        for (int t = 0; t < 3; t++) {
            if (timerIrq[t]) {
                timerIrq[t] = false;
                LOGI("IOP timer %d interrupt -> exception", t);
                triggerException(0, curPc);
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
    if (op == 0) {
        switch (funct) {
            case 0x00: writeReg(rd, regs[rt] << ((instr >> 6) & 0x1F)); break;
            case 0x02: writeReg(rd, regs[rt] >> ((instr >> 6) & 0x1F)); break;
            case 0x03: writeReg(rd, (int32_t)regs[rt] >> ((instr >> 6) & 0x1F)); break;
            case 0x08: nextPc = regs[rs]; break;
            case 0x09: writeReg(rd, curPc + 8); nextPc = regs[rs]; break;
            case 0x0C: {
                uint32_t num = regs[2];
                int32_t ret = 0;
                if (num == 1) { halted = true; LOGI("IOP syscall Exit"); }
                else if (num == 4) {
                    char path[128];
                    uint32_t p = regs[4];
                    int n = 0;
                    while (n < 127) { uint8_t c = mem.read8(p + n); if (c == 0) break; path[n++] = (char)c; }
                    path[n] = 0;
                    LOGI("IOP syscall Open \"%s\" flags=0x%X -> -1 (tidak ada file host)", path, regs[5]);
                    ret = -1;
                }
                else if (num == 5) { ret = 0; }
                else if (num == 6) { ret = 0; }
                else if (num == 7) { ret = (int32_t)regs[6]; }
                else if (num == 8) { ret = 0; }
                else if (num == 0x20) { ret = 1; LOGI("IOP syscall CreateThread -> id 1"); }
                else if (num == 0x22) { ret = 0; }
                else if (num == 0x40) { ret = 0; }
                else { LOGI("IOP syscall %u (a0=%u a1=%u) -> 0", num, regs[4], regs[5]); }
                writeReg(2, (uint32_t)ret);
                break;
            }
            case 0x0D: halted = true; break;
            case 0x20: writeReg(rd, regs[rs] + regs[rt]); break;
            case 0x21: writeReg(rd, regs[rs] + regs[rt]); break;
            case 0x22: writeReg(rd, regs[rs] - regs[rt]); break;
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
    if (op == 0x10) {
        if (rs == 0x00) writeReg(rt, cop0[rd]);
        else if (rs == 0x04) cop0[rd] = regs[rt];
        else if (rs == 0x10) {
            if (funct == 0x18) { nextPc = cop0[14]; cop0[12] &= ~0x2u; }
        }
        return;
    }
    switch (op) {
        case 0x02: nextPc = (curPc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); break;
        case 0x03: writeReg(31, curPc + 8); nextPc = (curPc & 0xF0000000) | ((instr & 0x03FFFFFF) << 2); break;
        case 0x04: if (regs[rs] == regs[rt]) nextPc = curPc + 4 + (imm << 2); break;
        case 0x05: if (regs[rs] != regs[rt]) nextPc = curPc + 4 + (imm << 2); break;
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
