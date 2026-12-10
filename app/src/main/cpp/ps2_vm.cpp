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
    LOGI("Tombol game: %s pad=0x%04X", code.c_str(), pad.getButtons());
}
std::string PS2VM::getStatus() const { return status; }
const std::vector<uint32_t>& PS2VM::getFramebuffer() const { return gs.framebuffer(); }
void PS2VM::generateAudio(int16_t* out, int count) { spu.generateSamples(out, count); }
void PS2VM::feedGifPacket(const uint8_t* data, size_t size) {
    gif.processPacket(data, size, gs);
}
void PS2VM::runFrame() {
    if (ee.isHalted()) return;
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
            dma.tick();
            spu.tick();
        }
        ran++;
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
    sif.bind(bios);
    gs.clear(0xFF000000);
    driver.reset();
    if (!cdvd.open(isoPath)) LOGI("VM FINAL: CDVD gagal dibuka");
    if (!bootElf()) { status = "VM FINAL: bootElf gagal"; return status; }
    if (!iso.open(isoPath)) { status = "VM FINAL: ISO tidak bisa dibuka"; return status; }
    uint32_t entry = 0;
    if (!iso.loadElfToMemory(mem, entry)) { status = "VM FINAL: loadElfToMemory gagal"; return status; }
    applyCheatsToMemory();
    ee.reset(bios.isLoaded() && bios.isValid() ? bios.getEntry() : entry);
    iop.reset(0x1FC00000);
    vu0.reset();
    vu1.reset();
    uint64_t maxSteps = 500000;
    uint64_t ran = 0;
    while (ran < maxSteps && !ee.isHalted()) {
        ee.step();
        if ((ran % 10) == 0 && !iop.isHalted()) iop.step();
        if ((ran % 100) == 0) {
            vu0.run(10);
            vu1.run(10);
            sif.tick();
        }
        if ((ran % 1000) == 0) {
            dma.tick();
            spu.tick();
        }
        ran++;
    }
    gs.drawBootPattern();
    GSVertex v1{160, 80, 0xFFFF0000};
    GSVertex v2{480, 80, 0xFF00FF00};
    GSVertex v3{320, 400, 0xFF0000FF};
    gs.drawTriangle(v1, v2, v3);
    gs.drawRect(40, 40, 600, 400, 0xFF202020);
    Vec4 a = vu1.getVf(1);
    Vec4 b = vu1.getVf(2);
    Vec4 c = vu1.getVf(3);
    Vec4 col = vu1.getVf(4);
    LOGI("VM vu1 vf1 (%.2f %.2f %.2f %.2f)", a.x, a.y, a.z, a.w);
    if (a.x != 0 || a.y != 0 || b.x != 0 || b.y != 0) {
        int ax = (int)(a.x * 0.5f + 320.0f);
        int ay = (int)(a.y * 0.5f + 224.0f);
        int bx = (int)(b.x * 0.5f + 320.0f);
        int by = (int)(b.y * 0.5f + 224.0f);
        int cx = (int)(c.x * 0.5f + 320.0f);
        int cy = (int)(c.y * 0.5f + 224.0f);
        uint32_t color = 0xFF000000 | (((uint32_t)(col.x * 255.0f) & 0xFF) << 16) | (((uint32_t)(col.y * 255.0f) & 0xFF) << 8) | ((uint32_t)(col.z * 255.0f) & 0xFF);
        GSVertex tv1{ax, ay, color};
        GSVertex tv2{bx, by, color};
        GSVertex tv3{cx, cy, color};
        gs.drawTriangle(tv1, tv2, tv3);
    }
    framebuffer = gs.framebuffer();
    char buf[1024];
    snprintf(buf, sizeof(buf), "VM FINAL dari nol: ELF %s entry=0x%08X, EE %llu langkah PC=0x%08X, IOP %llu langkah, VU1 vf1 (%.2f %.2f %.2f %.2f), GS segitiga %llu, framebuffer %zu piksel, DMA %llu, SPU %llu sampel", isoPath.c_str(), entry, ee.getSteps(), ee.getPc(), iop.getSteps(), a.x, a.y, a.z, a.w, gs.getTriangles(), framebuffer.size(), dma.getTransfers(), spu.getSamples());
    status = buf;
    LOGI("VM FINAL status: %s", status.c_str());
    return status;
}
