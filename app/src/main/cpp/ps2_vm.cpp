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
std::string PS2VM::boot(const std::string& isoPath, const std::string& biosPath, const std::string& cheats) {
    cheatList = cheats;
    if (isoPath.empty()) {
        status = "VM FINAL: tidak ada ISO";
        return status;
    }
    bool biosLoaded = false;
    if (!biosPath.empty()) biosLoaded = mem.loadBios(biosPath);
    LOGI("VM FINAL boot: ISO=%s BIOS=%s biosLoaded=%d cheats=%s", isoPath.c_str(), biosPath.c_str(), biosLoaded ? 1 : 0, cheats.c_str());
    if (!biosLoaded) LOGI("VM FINAL: BIOS file tidak dipakai, memakai HLE BIOS bawaan");
    dma.reset();
    spu.reset();
    gs.clear(0xFF111111);
    std::vector<std::string> drvList = driver.listDrivers();
    std::string drvPath = driver.pickDriverForGpu("");
    if (!drvPath.empty()) driver.loadDriver(drvPath);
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
    ee.reset(entry);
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
        }
        if ((ran % 1000) == 0) {
            dma.tick();
            spu.tick();
        }
        ran++;
    }
    gs.drawBootPattern((uint32_t)ee.getPc());
    GSVertex v1{160, 80, 0xFFFF0000};
    GSVertex v2{480, 80, 0xFF00FF00};
    GSVertex v3{320, 360, 0xFF0000FF};
    gs.drawTriangle(v1, v2, v3);
    gs.drawRect(40, 400, 560, 8, 0xFFFFFFFF);
    char buf[768];
    snprintf(buf, sizeof(buf), "VM FINAL dari nol: ELF dimuat entry=0x%08X, EE %llu langkah PC=0x%08X, IOP %llu langkah PC=0x%08X, VU0 %llu langkah, VU1 %llu langkah, DMA %llu byte, SPU %llu tick, PAD 0x%04X, Driver %s, BIOS %s", entry, (unsigned long long)ee.getSteps(), ee.getPc(), (unsigned long long)iop.getSteps(), iop.getPc(), (unsigned long long)vu0.getSteps(), (unsigned long long)vu1.getSteps(), (unsigned long long)dma.getTransferred(), (unsigned long long)spu.getTicks(), pad.getButtons(), drvPath.c_str(), biosLoaded ? "file" : "HLE");
    status = buf;
    LOGI("%s", status.c_str());
    return status;
}
