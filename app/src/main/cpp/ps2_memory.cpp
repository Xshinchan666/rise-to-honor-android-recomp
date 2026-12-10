#include "ps2_memory.h"
#include <cstring>
#include <cstdio>
PS2Memory::PS2Memory() : ram(RAM_SIZE, 0), bios(BIOS_SIZE, 0), scratch(SCRATCH_SIZE, 0), vif0(VIF0_SIZE / 4, 0), vif1(VIF1_SIZE / 4, 0), dmac(DMAC_SIZE / 4, 0), intc(INTC_SIZE / 4, 0), gs(GS_SIZE / 4, 0), sio2(SIO2_SIZE / 4, 0), spu(SPU_SIZE / 4, 0), cdvd(CDVD_SIZE / 4, 0), eeTimer(EE_TIMER_SIZE / 4, 0), iopTimer(IOP_TIMER_SIZE / 4, 0) {}
uint8_t* PS2Memory::translate(uint32_t addr, bool& ok) const {
    ok = true;
    uint32_t phys;
    if (addr >= 0x80000000 && addr < 0xA0000000) phys = addr - 0x80000000;
    else if (addr >= 0xA0000000 && addr < 0xC0000000) phys = addr - 0xA0000000;
    else phys = addr;
    if (phys < RAM_SIZE) return const_cast<uint8_t*>(ram.data() + phys);
    if (phys >= BIOS_BASE && phys < BIOS_BASE + BIOS_SIZE) return const_cast<uint8_t*>(bios.data() + (phys - BIOS_BASE));
    if (addr >= SCRATCH_BASE && addr < SCRATCH_BASE + SCRATCH_SIZE) return const_cast<uint8_t*>(scratch.data() + (addr - SCRATCH_BASE));
    if (addr >= VIF0_BASE && addr < VIF0_BASE + VIF0_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(vif0.data()) + (addr - VIF0_BASE));
    if (addr >= VIF1_BASE && addr < VIF1_BASE + VIF1_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(vif1.data()) + (addr - VIF1_BASE));
    if (addr >= DMAC_BASE && addr < DMAC_BASE + DMAC_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(dmac.data()) + (addr - DMAC_BASE));
    if (addr >= INTC_BASE && addr < INTC_BASE + INTC_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(intc.data()) + (addr - INTC_BASE));
    if (addr >= GS_BASE && addr < GS_BASE + GS_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(gs.data()) + (addr - GS_BASE));
    if (addr >= SIO2_BASE && addr < SIO2_BASE + SIO2_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(sio2.data()) + (addr - SIO2_BASE));
    if (addr >= SPU_BASE && addr < SPU_BASE + SPU_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(spu.data()) + (addr - SPU_BASE));
    if (addr >= CDVD_BASE && addr < CDVD_BASE + CDVD_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(cdvd.data()) + (addr - CDVD_BASE));
    if (addr >= EE_TIMER_BASE && addr < EE_TIMER_BASE + EE_TIMER_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(eeTimer.data()) + (addr - EE_TIMER_BASE));
    if (addr >= IOP_TIMER_BASE && addr < IOP_TIMER_BASE + IOP_TIMER_SIZE) return const_cast<uint8_t*>(reinterpret_cast<const uint8_t*>(iopTimer.data()) + (addr - IOP_TIMER_BASE));
    ok = false;
    return nullptr;
}
uint32_t PS2Memory::read32(uint32_t addr) const {
    bool ok = false;
    uint8_t* p = translate(addr, ok);
    if (!ok || !p) return 0;
    uint32_t v = 0;
    memcpy(&v, p, 4);
    return v;
}
uint16_t PS2Memory::read16(uint32_t addr) const {
    bool ok = false;
    uint8_t* p = translate(addr, ok);
    if (!ok || !p) return 0;
    uint16_t v = 0;
    memcpy(&v, p, 2);
    return v;
}
uint8_t PS2Memory::read8(uint32_t addr) const {
    bool ok = false;
    uint8_t* p = translate(addr, ok);
    if (!ok || !p) return 0;
    return *p;
}
void PS2Memory::write32(uint32_t addr, uint32_t value) {
    bool ok = false;
    uint8_t* p = translate(addr, ok);
    if (!ok || !p) return;
    memcpy(p, &value, 4);
}
void PS2Memory::write16(uint32_t addr, uint16_t value) {
    bool ok = false;
    uint8_t* p = translate(addr, ok);
    if (!ok || !p) return;
    memcpy(p, &value, 2);
}
void PS2Memory::write8(uint32_t addr, uint8_t value) {
    bool ok = false;
    uint8_t* p = translate(addr, ok);
    if (!ok || !p) return;
    *p = value;
}
void PS2Memory::writeBlock(uint32_t addr, const uint8_t* data, size_t size) {
    for (size_t i = 0; i < size; i++) write8(addr + (uint32_t)i, data[i]);
}
void PS2Memory::readBlock(uint32_t addr, uint8_t* data, size_t size) const {
    for (size_t i = 0; i < size; i++) data[i] = read8(addr + (uint32_t)i);
}
bool PS2Memory::loadBios(const std::string& path) {
    if (path.empty()) return false;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    size_t n = fread(bios.data(), 1, BIOS_SIZE, f);
    fclose(f);
    return n > 0;
}
uint8_t* PS2Memory::ramData() { return ram.data(); }
const uint8_t* PS2Memory::ramData() const { return ram.data(); }
