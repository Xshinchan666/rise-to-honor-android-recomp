#pragma once
#include "ps2_memory.h"
#include "ps2_ee.h"
#include "ps2_iop.h"
#include "ps2_iso.h"
#include "ps2_dma.h"
#include "ps2_spu.h"
#include "ps2_pad.h"
#include "ps2_driver.h"
#include "ps2_gs.h"
#include <string>
class PS2VM {
public:
    PS2VM();
    std::string boot(const std::string& isoPath, const std::string& biosPath, const std::string& cheats);
    std::string getStatus() const;
    void applyCheat(const std::string& cheats);
    void pressButton(const std::string& code);
private:
    PS2Memory mem;
    PS2EE ee;
    PS2IOP iop;
    PS2Iso iso;
    PS2DMA dma;
    PS2SPU spu;
    PS2Pad pad;
    PS2Driver driver;
    PS2GS gs;
    std::string status;
    std::string cheatList;
    void applyCheatsToMemory();
};
