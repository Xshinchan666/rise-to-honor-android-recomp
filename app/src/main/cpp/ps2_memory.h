#pragma once
#include <cstdint>
#include <vector>
#include <string>
class PS2Memory {
public:
    static constexpr uint32_t RAM_SIZE = 32 * 1024 * 1024;
    static constexpr uint32_t RAM_BASE = 0x00000000;
    static constexpr uint32_t BIOS_BASE = 0x1FC00000;
    static constexpr uint32_t BIOS_SIZE = 4 * 1024 * 1024;
    static constexpr uint32_t INTC_BASE = 0x1000F000;
    static constexpr uint32_t INTC_SIZE = 0x200;
    static constexpr uint32_t VIF0_BASE = 0x10003000;
    static constexpr uint32_t VIF0_SIZE = 0x800;
    static constexpr uint32_t VIF1_BASE = 0x10003800;
    static constexpr uint32_t VIF1_SIZE = 0x800;
    static constexpr uint32_t DMAC_BASE = 0x10008000;
    static constexpr uint32_t DMAC_SIZE = 0x400;
    static constexpr uint32_t GS_BASE = 0x12000000;
    static constexpr uint32_t GS_SIZE = 0x1000;
    static constexpr uint32_t SIO2_BASE = 0x1F808200;
    static constexpr uint32_t SIO2_SIZE = 0x100;
    static constexpr uint32_t SPU_BASE = 0x1F900000;
    static constexpr uint32_t SPU_SIZE = 0x800;
    static constexpr uint32_t CDVD_BASE = 0x1F402000;
    static constexpr uint32_t CDVD_SIZE = 0x100;
    static constexpr uint32_t EE_TIMER_BASE = 0x10000000;
    static constexpr uint32_t EE_TIMER_SIZE = 0x40;
    static constexpr uint32_t IOP_TIMER_BASE = 0x1F801100;
    static constexpr uint32_t IOP_TIMER_SIZE = 0x40;
    static constexpr uint32_t GS_DISPFB1 = 0x70;
    static constexpr uint32_t GS_DISPFB2 = 0x90;
    static constexpr uint32_t SCRATCH_BASE = 0x70000000;
    static constexpr uint32_t SCRATCH_SIZE = 16 * 1024;
    PS2Memory();
    uint32_t read32(uint32_t addr) const;
    uint16_t read16(uint32_t addr) const;
    uint8_t read8(uint32_t addr) const;
    void write32(uint32_t addr, uint32_t value);
    void write16(uint32_t addr, uint16_t value);
    void write8(uint32_t addr, uint8_t value);
    void writeBlock(uint32_t addr, const uint8_t* data, size_t size);
    void readBlock(uint32_t addr, uint8_t* data, size_t size) const;
    bool loadBios(const std::string& path);
    uint8_t* ramData();
    const uint8_t* ramData() const;
private:
    std::vector<uint8_t> ram;
    std::vector<uint8_t> bios;
    std::vector<uint8_t> scratch;
    std::vector<uint32_t> vif0;
    std::vector<uint32_t> vif1;
    std::vector<uint32_t> dmac;
    std::vector<uint32_t> intc;
    std::vector<uint32_t> gs;
    std::vector<uint32_t> sio2;
    std::vector<uint32_t> spu;
    std::vector<uint32_t> cdvd;
    std::vector<uint32_t> eeTimer;
    std::vector<uint32_t> iopTimer;
    uint8_t* translate(uint32_t addr, bool& ok) const;
};
