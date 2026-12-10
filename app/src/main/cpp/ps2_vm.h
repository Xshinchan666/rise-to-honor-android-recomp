#pragma once
#include "ps2_memory.h"
#include "ps2_ee.h"
#include "ps2_iop.h"
#include "ps2_iso.h"
#include "ps2_dma.h"
#include "ps2_spu.h"
#include "ps2_pad.h"
#include "ps2_gs.h"
#include "ps2_driver.h"
#include "ps2_vu.h"
#include "ps2_bios.h"
#include "ps2_cdvd.h"
#include "ps2_sif.h"
#include "ps2_gif.h"
#include "ps2_memcard.h"
#include <string>
#include <vector>
#include <cstdint>
class PS2VM {
public:
    PS2VM();
    std::string boot(const std::string& isoPath, const std::string& biosPath, const std::string& cheats);
    std::string getStatus() const;
    void setSpuDmaAddr(uint32_t a);
    void applyCheat(const std::string& cheats);
    void pressButton(const std::string& code);
    const std::vector<uint32_t>& getFramebuffer() const;
    void generateAudio(int16_t* out, int count);
    void runFrame();
    void feedGifPacket(const uint8_t* data, size_t size);
private:
    PS2Memory mem;
    PS2EE ee;
    PS2IOP iop;
    PS2Iso iso;
    PS2DMA dma;
    PS2SPU spu;
    PS2Pad pad;
    PS2GS gs;
    PS2Driver driver;
    PS2VU vu0;
    PS2VU vu1;
    PS2Bios bios;
    PS2Cdvd cdvd;
    PS2Sif sif;
    PS2Gif gif;
    PS2Memcard memcard;
    std::string status;
    std::string cheatList;
    uint64_t frameCount = 0;
    uint32_t elfEntry = 0;
    uint32_t spuDmaAddr = 0;
    void applyCheatsToMemory();
    void pollDmac();
    void pollVif();
    void parseVifPacket(int unit, const std::vector<uint8_t>& pkt);
    void fireVsync();
    uint64_t getFrameCount() const;
};
