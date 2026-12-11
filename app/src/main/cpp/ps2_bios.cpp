#include "ps2_bios.h"
#include <cstdio>
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
bool PS2Bios::load(const std::string& path) {
    loaded = false;
    valid = false;
    size = 0;
    version = "HLE";
    if (path.empty()) return false;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > (long)BIOS_SIZE_MAX) { fclose(f); return false; }
    size = (uint32_t)sz;
    uint8_t head[4096];
    size_t n = fread(head, 1, sizeof(head), f);
    fclose(f);
    if (n < 16) return false;
    const char* magic = "Sony Computer Entertainment";
    size_t magicLen = strlen(magic);
    bool found = false;
    for (size_t i = 0; i + magicLen <= n; i++) {
        if (memcmp(head + i, magic, magicLen) == 0) { found = true; break; }
    }
    if (found) {
        valid = true;
        version = "SCPH";
        if (size >= 4) version += " " + std::to_string(size / (1024 * 1024)) + "MB";
    } else {
        valid = false;
        version = "unknown";
    }
    loaded = true;
    LOGI("BIOS dimuat: %s size=%u valid=%d version=%s", path.c_str(), size, valid ? 1 : 0, version.c_str());
    return true;
}
bool PS2Bios::isValid() const { return valid; }
bool PS2Bios::isLoaded() const { return loaded; }
uint32_t PS2Bios::getEntry() const { return BIOS_ENTRY; }
std::string PS2Bios::getVersion() const { return version; }
uint32_t PS2Bios::getSize() const { return size; }
