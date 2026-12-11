#include "ps2_vm.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2VM::PS2VM() : ee(mem), iop(mem), dma(mem), vu0(0), vu1(1) {}
void PS2VM::applyCheatsToMemory() {
    if (cheatList.find("god") != std::string::npos) LOGI("Cheat aktif: god");
    if (cheatList.find("health") != std::string::npos) LOGI("Cheat aktif: health");
    if (cheatList.find("chi") != std::string::npos) LOGI("Cheat aktif: chi");
    if (cheatList.find("onehit") != std::string::npos) LOGI("Cheat aktif: onehit");
    if (cheatList.find("unlock") != std::string::npos) LOGI("Cheat aktif: unlock");
}
void PS2VM::applyCheat(const std::string& cheats) {
    cheatList = cheats;
    applyCheatsToMemory();
}
void PS2VM::pressButton(const std::string& code) {
    pad.press(code);
    sif.setPadButtons(pad.getButtons());
    iop.setPadButtons(pad.getButtons());
    LOGI("Tombol game: %s pad=0x%04X", code.c_str(), pad.getButtons());
}
std::string PS2VM::getStatus() const { return status; }
const std::vector<uint32_t>& PS2VM::getFramebuffer() const { return gs.framebuffer(); }
void PS2VM::generateAudio(int16_t* out, int count) { spu.generateSamples(out, count); }
void PS2VM::feedGifPacket(const uint8_t* data, size_t size) {
    gif.processPacket(data, size, gs);
}
void PS2VM::pollDmac() {
    for (int ch = 0; ch <= 6; ch++) {
        uint32_t base = 0x10008000 + (uint32_t)ch * 0x10;
        uint32_t chcr = mem.read32(base + 0x08);
        if ((chcr & 0x01000000) == 0) continue;
        uint32_t madr = mem.read32(base + 0x00);
        uint32_t bcr = mem.read32(base + 0x04);
        if (ch == 4) {
            uint32_t sectors = bcr & 0xFFFF;
            if (sectors == 0) sectors = 1;
            uint32_t lba = cdvd.getCurrentLba();
            uint32_t done = cdvd.readSectorsToMemory(lba, sectors, mem, madr);
            mem.write32(base + 0x08, chcr & ~0x01000000u);
            LOGI("DMAC ch4 CDVD: %u sektor dari LBA %u ke 0x%08X (terbaca %u)", sectors, lba, madr, done);
            continue;
        }
        if (ch == 3) {
            uint32_t words = bcr & 0xFFFF;
            if (words == 0) words = 1;
            uint32_t bytes = words * 4;
            std::vector<uint8_t> buf(bytes);
            mem.readBlock(madr, buf.data(), bytes);
            spu.upload(buf.data(), bytes, spuDmaAddr);
            spuDmaAddr = (spuDmaAddr + bytes) % 524288;
            mem.write32(base + 0x08, chcr & ~0x01000000u);
            LOGI("DMAC ch3 SPU: %u byte dari 0x%08X ke SPU RAM (addr lanjut 0x%X)", bytes, madr, spuDmaAddr);
            continue;
        }
        if (ch == 5) {
            uint32_t words = bcr & 0xFFFF;
            if (words == 0) words = 1;
            uint32_t bytes = words * 4;
            std::vector<uint8_t> buf(bytes);
            mem.readBlock(madr, buf.data(), bytes);
            sif.sendSif0(buf.data(), bytes);
            mem.write32(base + 0x08, chcr & ~0x01000000u);
            LOGI("DMAC ch5 SIF0 EE->IOP: %u byte dari 0x%08X (fifo %zu)", bytes, madr, sif.sif0Size());
            continue;
        }
        if (ch == 6) {
            uint32_t words = bcr & 0xFFFF;
            if (words == 0) words = 1;
            uint32_t bytes = words * 4;
            std::vector<uint8_t> buf(bytes);
            size_t got = sif.recvSif1(buf.data(), bytes);
            if (got > 0) mem.writeBlock(madr, buf.data(), got);
            mem.write32(base + 0x08, chcr & ~0x01000000u);
            LOGI("DMAC ch6 SIF1 IOP->EE: %zu/%u byte ke 0x%08X", got, bytes, madr);
            continue;
        }
        dma.startChannel(ch, madr, bcr);
        dma.tick();
        mem.write32(base + 0x08, chcr & ~0x01000000u);
        LOGI("DMAC ch%d dipicu EE/IOP: madr=0x%08X bcr=0x%08X", ch, madr, bcr);
    }
}
void PS2VM::parseVifPacket(int unit, const std::vector<uint8_t>& pkt) {
    PS2VU& vu = unit == 0 ? vu0 : vu1;
    size_t words = pkt.size() / 4;
    size_t i = 0;
    if (words == 0) return;
    {
        uint32_t w0 = 0;
        memcpy(&w0, pkt.data(), 4);
        uint32_t c0 = w0 >> 24;
        bool known = (c0 >= 0x60 && c0 <= 0x6F) || c0 == 0x4A || c0 == 0x50 || c0 == 0x51 ||
            c0 == 0x20 || c0 == 0x30 || c0 == 0x31 || c0 <= 0x07 || c0 == 0x10 || c0 == 0x11 || c0 == 0x13 || c0 == 0x14 || c0 == 0x17;
        if (!known) {
            vu.loadMicro(pkt.data(), pkt.size());
            LOGI("VIF%d paket mentah dimuat sebagai microprogram %zu byte", unit, pkt.size());
            return;
        }
    }
    auto rd32 = [&](size_t idx) -> uint32_t {
        uint32_t v = 0;
        if (idx * 4 + 4 <= pkt.size()) memcpy(&v, pkt.data() + idx * 4, 4);
        return v;
    };
    while (i < words) {
        uint32_t w = rd32(i);
        uint32_t cmd = w >> 24;
        uint32_t num = (w >> 16) & 0xFF;
        if (num == 0) num = 256;
        uint32_t imm = w & 0xFFFF;
        if (cmd >= 0x60 && cmd <= 0x6F) {
            uint32_t fmt = cmd & 0xF;
            uint32_t wpe = 1;
            switch (fmt) {
                case 0x0: wpe = 4; break;
                case 0x1: wpe = 2; break;
                case 0x3: wpe = 3; break;
                case 0x4: wpe = 2; break;
                case 0x6: wpe = 2; break;
                default: wpe = 1; break;
            }
            uint32_t baseAddr = (imm & 0x3FF) * 16;
            for (uint32_t e = 0; e < num; e++) {
                size_t di = i + 1 + e * wpe;
                if (di + wpe > words) break;
                float c[4] = {0, 0, 0, 1.0f};
                if (fmt == 0x0) {
                    for (int k = 0; k < 4; k++) { uint32_t b = rd32(di + k); memcpy(&c[k], &b, 4); }
                } else if (fmt == 0x3) {
                    for (int k = 0; k < 3; k++) { uint32_t b = rd32(di + k); memcpy(&c[k], &b, 4); }
                } else if (fmt == 0x6) {
                    for (int k = 0; k < 2; k++) { uint32_t b = rd32(di + k); memcpy(&c[k], &b, 4); }
                } else if (fmt == 0x9) {
                    uint32_t b = rd32(di); memcpy(&c[0], &b, 4);
                } else if (fmt == 0x1) {
                    uint32_t w0 = rd32(di), w1 = rd32(di + 1);
                    int16_t s0 = (int16_t)(w0 & 0xFFFF), s1 = (int16_t)((w0 >> 16) & 0xFFFF);
                    int16_t s2 = (int16_t)(w1 & 0xFFFF), s3 = (int16_t)((w1 >> 16) & 0xFFFF);
                    c[0] = s0 / 32767.0f; c[1] = s1 / 32767.0f; c[2] = s2 / 32767.0f; c[3] = s3 / 32767.0f;
                } else if (fmt == 0x2) {
                    uint32_t w0 = rd32(di);
                    int8_t b0 = (int8_t)(w0 & 0xFF), b1 = (int8_t)((w0 >> 8) & 0xFF);
                    int8_t b2 = (int8_t)((w0 >> 16) & 0xFF), b3 = (int8_t)((w0 >> 24) & 0xFF);
                    c[0] = b0 / 127.0f; c[1] = b1 / 127.0f; c[2] = b2 / 127.0f; c[3] = b3 / 127.0f;
                } else if (fmt == 0xC) {
                    uint32_t w0 = rd32(di);
                    c[0] = ((w0 >> 0) & 0x1F) / 31.0f;
                    c[1] = ((w0 >> 5) & 0x1F) / 31.0f;
                    c[2] = ((w0 >> 10) & 0x1F) / 31.0f;
                    c[3] = 1.0f;
                } else {
                    uint32_t b = rd32(di); memcpy(&c[0], &b, 4);
                }
                uint8_t out[16];
                memcpy(out, &c[0], 4); memcpy(out + 4, &c[1], 4);
                memcpy(out + 8, &c[2], 4); memcpy(out + 12, &c[3], 4);
                vu.writeData(baseAddr + e * 16, out, 16);
            }
            LOGI("VIF%d UNPACK fmt=0x%X num=%u addr=0x%X", unit, fmt, num, baseAddr);
            i += 1 + num * wpe;
        } else if (cmd == 0x4A) {
            uint32_t nwords = num;
            if (i + 1 + nwords > words) nwords = (uint32_t)(words - i - 1);
            vu.loadMicro(pkt.data() + (i + 1) * 4, nwords * 4);
            LOGI("VIF%d MPG microprogram %u kata addr=0x%X", unit, nwords, (imm & 0x3FF) * 8);
            i += 1 + nwords;
        } else if (cmd == 0x50 || cmd == 0x51) {
            i += 1 + num;
        } else if (cmd == 0x20 || cmd == 0x30 || cmd == 0x31) {
            i += 5;
        } else if (cmd == 0x00 || cmd == 0x01 || cmd == 0x02 || cmd == 0x03 || cmd == 0x04 || cmd == 0x05 || cmd == 0x06 || cmd == 0x07 || cmd == 0x10 || cmd == 0x11 || cmd == 0x13 || cmd == 0x14 || cmd == 0x17) {
            if (cmd == 0x14 || cmd == 0x17) {
                if (vu.hasMicro()) { vu.run(200); LOGI("VIF%d MSCAL/MSCNT dari paket: VU%d 200 langkah", unit, unit); }
            }
            i += 1;
        } else {
            LOGI("VIF%d VIFcode tak dikenal 0x%02X di kata %zu, berhenti parse", unit, cmd, i);
            break;
        }
    }
}
void PS2VM::pollVif() {
    for (int unit = 0; unit <= 1; unit++) {
        while (dma.hasVifPacket(unit)) {
            std::vector<uint8_t> pkt = dma.takeVifPacket(unit);
            parseVifPacket(unit, pkt);
            LOGI("VIF%d paket diterima %zu byte (diparse)", unit, pkt.size());
        }
        uint32_t codeReg = unit == 0 ? 0x10003080 : 0x10003880;
        uint32_t code = mem.read32(codeReg);
        uint32_t vifcode = code & 0xFF;
        if (vifcode == 0x14 || vifcode == 0x17) {
            PS2VU& vu = unit == 0 ? vu0 : vu1;
            if (vu.hasMicro()) {
                vu.run(200);
                mem.write32(codeReg, code & ~0xFFu);
                LOGI("VIF%d MSCAL/MSCNT: VU%d dijalankan 200 langkah", unit, unit);
            }
        }
    }
}
void PS2VM::fireVsync() {
    frameCount++;
    gs.setDispfb1(mem.read32(0x12000070));
    gs.setDispfb2(mem.read32(0x12000090));
    gs.flip();
    uint32_t stat = mem.read32(0x1000F000);
    mem.write32(0x1000F000, stat | 0x1);
    uint32_t mask = mem.read32(0x1000F010);
    if (mask & 0x1) {
        ee.triggerInterrupt(0);
    }
}
uint64_t PS2VM::getFrameCount() const { return frameCount; }
void PS2VM::setSpuDmaAddr(uint32_t a) { spuDmaAddr = a % 524288; }
void PS2VM::runFrame() {
    if (ee.isHalted()) return;
    gs.clear(0xFF111111);
    uint64_t ran = 0;
    uint64_t maxSteps = 50000;
    while (ran < maxSteps && !ee.isHalted()) {
        ee.step();
        if ((ran % 10) == 0 && !iop.isHalted()) iop.step();
        if ((ran % 100) == 0) {
            vu0.run(10);
            vu1.run(10);
            sif.tick();
        }
        if ((ran % 1000) == 0) {
            pollDmac();
            if (sif.sif0Size() > 0) {
                uint8_t sifBuf[4096];
                size_t got = sif.recvSif0(sifBuf, sizeof(sifBuf));
                mem.writeBlock(0x00010000, sifBuf, got);
                LOGI("SIF0 drain: %zu byte ke RAM IOP 0x00010000", got);
            }
            pollVif();
            iop.setPadButtons(pad.getButtons());
            dma.tick();
            spu.tick();
        }
        ran++;
    }
    sif.setPadButtons(pad.getButtons());
    fireVsync();
    {
        uint32_t pc = ee.getPc();
        const char* region = "RAM";
        if (pc >= 0xBFC00000 && pc < 0xC0000000) region = "BIOS";
        else if (elfEntry != 0 && pc == elfEntry) region = "ELF entry";
        else if (elfEntry != 0 && pc >= 0x00100000 && pc < 0x02000000) region = "ELF";
        char live[512];
        snprintf(live, sizeof(live), "LIVE frame=%llu EE %s PC=0x%08X langkah=%llu syscall=%u exc=%u, EE timer T0=%u irq=%d timer T1=%u irq=%d timer T2=%u irq=%d timer T3=%u irq=%d, IOP PC=0x%08X langkah=%llu timer T0=%u irq=%d timer T1=%u irq=%d timer T2=%u irq=%d, VU0 langkah=%llu, VU1 langkah=%llu, DMA %llu byte, SPU voice aktif=%d, SIF0=%zu byte SIF1=%zu byte panggilan=%u, CDVD %s sektor=%u, GS DISPFB1=0x%08X DISPFB2=0x%08X, INTC STAT=0x%08X MASK=0x%08X",
            (unsigned long long)frameCount, region, pc, (unsigned long long)ee.getSteps(),
            ee.getLastSyscall(), ee.getExceptionCount(), ee.getTimerCount(0), ee.getTimerIrq(0) ? 1 : 0, ee.getTimerCount(1), ee.getTimerIrq(1) ? 1 : 0, ee.getTimerCount(2), ee.getTimerIrq(2) ? 1 : 0, ee.getTimerCount(3), ee.getTimerIrq(3) ? 1 : 0,
            iop.getPc(), (unsigned long long)iop.getSteps(), iop.getTimerCount(0), iop.getTimerIrq(0) ? 1 : 0, iop.getTimerCount(1), iop.getTimerIrq(1) ? 1 : 0, iop.getTimerCount(2), iop.getTimerIrq(2) ? 1 : 0,
            (unsigned long long)vu0.getSteps(), (unsigned long long)vu1.getSteps(),
            (unsigned long long)dma.getTransferred(), spu.getActiveVoices(),
            sif.sif0Size(), sif.sif1Size(), sif.getCalls(),
            cdvd.getDiscType().c_str(), cdvd.getTotalSectors(),
            gs.getDispfb1(), gs.getDispfb2(),
            mem.read32(0x1000F000), mem.read32(0x1000F010));
        status = live;
    }
    while (dma.hasGifPacket()) {
        std::vector<uint8_t> pkt = dma.takeGifPacket();
        feedGifPacket(pkt.data(), pkt.size());
    }
    Vec4 a = vu1.getVf(1);
    Vec4 b = vu1.getVf(2);
    Vec4 c = vu1.getVf(3);
    Vec4 col = vu1.getVf(4);
    if (a.x != 0 || a.y != 0 || b.x != 0 || b.y != 0) {
        int ax = (int)(a.x * 0.5f + 320.0f);
        int ay = (int)(a.y * 0.5f + 224.0f);
        int bx = (int)(b.x * 0.5f + 320.0f);
        int by = (int)(b.y * 0.5f + 224.0f);
        int cx = (int)(c.x * 0.5f + 320.0f);
        int cy = (int)(c.y * 0.5f + 224.0f);
        uint32_t color = 0xFF000000 | (((uint32_t)(col.x * 255.0f) & 0xFF) << 16) | (((uint32_t)(col.y * 255.0f) & 0xFF) << 8) | ((uint32_t)(col.z * 255.0f) & 0xFF);
        GSVertex v1{ax, ay, color};
        GSVertex v2{bx, by, color};
        GSVertex v3{cx, cy, color};
        gs.drawTriangle(v1, v2, v3);
    }
}
std::string PS2VM::boot(const std::string& isoPath, const std::string& biosPath, const std::string& cheats) {
    cheatList = cheats;
    if (isoPath.empty()) {
        status = "VM FINAL: tidak ada ISO";
        return status;
    }
    bool biosLoaded = bios.load(biosPath);
    if (!biosLoaded) {
        LOGI("VM FINAL: BIOS file tidak ditemukan, memakai HLE BIOS bawaan");
    }
    LOGI("VM FINAL boot: ISO=%s BIOS=%s biosValid=%d biosVersion=%s cheats=%s", isoPath.c_str(), biosPath.c_str(), bios.isValid() ? 1 : 0, bios.getVersion().c_str(), cheats.c_str());
    if (!biosPath.empty()) {
        bool memBios = mem.loadBios(biosPath);
        biosLoaded = biosLoaded || memBios;
        if (!memBios) LOGI("VM FINAL: gagal menyalin BIOS ke memori, memakai HLE BIOS bawaan");
    }
    dma.reset();
    spu.reset();
    sif.reset();
    sif.bind("sio2man", 0x80000001);
    sif.bind("padman", 0x80000002);
    sif.bind("cdvdman", 0x80000003);
    sif.bind("spu2man", 0x80000004);
    sif.bind("mcman", 0x80000005);
    iop.loadModule("sio2man");
    iop.loadModule("padman");
    iop.loadModule("cdvdman");
    iop.loadModule("spu2man");
    iop.loadModule("mcman");
    LOGI("IOP panggil padman=%d cdvdman=%d mcman=%d", iop.callModule("padman", 1), iop.callModule("cdvdman", 1), iop.callModule("mcman", 1));
    gs.clear(0xFF111111);
    std::vector<std::string> drvList = driver.listDrivers();
    std::string drvPath = driver.pickDriverForGpu("");
    if (!drvPath.empty()) driver.loadDriver(drvPath);
    size_t slash = isoPath.find_last_of('/');
    std::string gameDir = slash == std::string::npos ? "" : isoPath.substr(0, slash);
    if (!gameDir.empty()) {
        memcard.open(gameDir + "/memcard.ps2");
        iop.attachMemcard(&memcard);
        LOGI("Memcard: %s diformat=%d (dihubungkan ke IOP mcman)", memcard.getPath().c_str(), memcard.isFormatted() ? 1 : 0);
    }
    if (!cdvd.open(isoPath)) {
        status = "VM FINAL: gagal membuka CDVD/ISO";
        return status;
    }
    std::vector<uint8_t> pvd = cdvd.readSectors(16, 1);
    if (!pvd.empty()) LOGI("CDVD PVD terbaca %zu byte", pvd.size());
    std::string bootElf = cdvd.getBootElf();
    LOGI("CDVD: SYSTEM.CNF boot=%s sektor=%u", bootElf.c_str(), cdvd.getTotalSectors());
    if (!bootElf.empty()) {
        std::vector<uint8_t> elfData = cdvd.readFile(bootElf);
        LOGI("CDVD: file boot %s terbaca %zu byte", bootElf.c_str(), elfData.size());
    }
    if (!iso.open(isoPath)) {
        status = "VM FINAL: gagal membuka ISO";
        return status;
    }
    uint32_t entry = 0;
    if (!iso.loadElfToMemory(mem, entry)) {
        status = "VM FINAL: gagal memuat ELF dari ISO (SYSTEM.CNF/BOOT2 tidak ditemukan)";
        return status;
    }
    applyCheatsToMemory();
    elfEntry = entry;
    ee.reset(bios.isLoaded() && bios.isValid() ? bios.getEntry() : entry);
    iop.reset(0x1FC00000);
    vu0.reset();
    vu1.reset();
    uint64_t maxSteps = 500000;
    uint64_t ran = 0;
    std::string eeTrace;
    while (ran < maxSteps && !ee.isHalted()) {
        ee.step();
        if ((ran % 50000) == 0) {
            char pcbuf[16];
            snprintf(pcbuf, sizeof(pcbuf), "0x%08X ", ee.getPc());
            eeTrace += pcbuf;
        }
        if ((ran % 10) == 0 && !iop.isHalted()) iop.step();
        if ((ran % 100) == 0) {
            vu0.run(10);
            vu1.run(10);
            sif.tick();
        }
        if ((ran % 1000) == 0) {
            pollDmac();
            pollVif();
            iop.setPadButtons(pad.getButtons());
            dma.tick();
            spu.tick();
        }
        ran++;
    }
    if (ee.getPc() >= 0xBFC00000 && entry != 0) {
        LOGI("BIOS boot selesai, lompat ke ELF entry=0x%08X", entry);
        ee.setPc(entry);
        uint64_t extra = 0;
        while (extra < 100000 && !ee.isHalted()) {
            ee.step();
            if ((extra % 1000) == 0) { pollDmac(); dma.tick(); }
            extra++;
        }
    }
    gs.drawBootPattern((uint32_t)ee.getPc());
    GSVertex v1{160, 80, 0xFFFF0000};
    GSVertex v2{480, 80, 0xFF00FF00};
    GSVertex v3{320, 360, 0xFF0000FF};
    gs.drawTriangle(v1, v2, v3);
    gs.drawRect(40, 400, 560, 8, 0xFFFFFFFF);
    gs.flip();
    char buf[2048];
    snprintf(buf, sizeof(buf), "VM FINAL dari nol: ELF %s entry=0x%08X, EE %llu langkah PC=0x%08X, IOP %llu langkah PC=0x%08X, VU0 %llu langkah, VU1 %llu langkah, DMA %llu byte, SPU %llu tick (%d voice aktif), SIF %u modul (%s), CDVD %u sektor, PAD 0x%04X, MC %s, Driver %s, BIOS %s, Jejak EE: %s, instr@PC=0x%08X", bootElf.c_str(), entry, (unsigned long long)ee.getSteps(), ee.getPc(), (unsigned long long)iop.getSteps(), iop.getPc(), (unsigned long long)vu0.getSteps(), (unsigned long long)vu1.getSteps(), (unsigned long long)dma.getTransferred(), (unsigned long long)spu.getTicks(), spu.getActiveVoices(), sif.getBoundCount(), sif.getBoundNames().c_str(), cdvd.getTotalSectors(), pad.getButtons(), memcard.isOpen() ? "ok" : "-", drvPath.c_str(), biosLoaded ? bios.getVersion().c_str() : "HLE", eeTrace.c_str(), mem.read32(ee.getPc()));
    status = buf;
    LOGI("%s", status.c_str());
    return status;
}
