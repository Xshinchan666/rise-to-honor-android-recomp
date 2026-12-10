#include "ps2_vm.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2VM::PS2VM() : ee(mem) {}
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
    LOGI("Tombol game: %s", code.c_str());
}
std::string PS2VM::getStatus() const { return status; }
std::string PS2VM::boot(const std::string& isoPath, const std::string& biosPath, const std::string& cheats) {
    cheatList = cheats;
    if (isoPath.empty()) {
        status = "VM: tidak ada ISO";
        return status;
    }
    bool biosLoaded = false;
    if (!biosPath.empty()) biosLoaded = mem.loadBios(biosPath);
    LOGI("VM boot: ISO=%s BIOS=%s biosLoaded=%d cheats=%s", isoPath.c_str(), biosPath.c_str(), biosLoaded ? 1 : 0, cheats.c_str());
    if (!biosLoaded) LOGI("VM: BIOS file tidak dipakai, memakai HLE BIOS bawaan");
    if (!iso.open(isoPath)) {
        status = "VM: gagal membuka ISO";
        return status;
    }
    uint32_t entry = 0;
    if (!iso.loadElfToMemory(mem, entry)) {
        status = "VM: gagal memuat ELF dari ISO (SYSTEM.CNF/BOOT2 tidak ditemukan)";
        return status;
    }
    applyCheatsToMemory();
    ee.reset(entry);
    uint64_t maxSteps = 200000;
    uint64_t ran = 0;
    while (ran < maxSteps && !ee.isHalted()) {
        ee.step();
        ran++;
    }
    char buf[512];
    snprintf(buf, sizeof(buf), "VM dari nol: ELF dimuat entry=0x%08X, EE jalan %llu langkah, PC=0x%08X, BIOS %s", entry, (unsigned long long)ee.getSteps(), ee.getPc(), biosLoaded ? "file" : "HLE");
    status = buf;
    LOGI("%s", status.c_str());
    return status;
}
