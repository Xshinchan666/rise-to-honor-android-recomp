#include "ps2_memcard.h"
#include <cstdio>
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
static const char* MC_MAGIC = "Sony PS2 Memory Card Format 1.1.0";
bool PS2Memcard::open(const std::string& p) {
    close();
    if (p.empty()) return false;
    path = p;
    image.assign(CARD_SIZE, 0);
    FILE* f = fopen(path.c_str(), "rb");
    if (f) {
        size_t n = fread(image.data(), 1, CARD_SIZE, f);
        fclose(f);
        if (n > 0 && isFormatted()) {
            opened = true;
            LOGI("Memcard dibuka: %s (%zu byte)", path.c_str(), n);
            return true;
        }
    }
    format();
    opened = save();
    if (opened) LOGI("Memcard baru diformat: %s", path.c_str());
    return opened;
}
void PS2Memcard::format() {
    image.assign(CARD_SIZE, 0);
    size_t magicLen = strlen(MC_MAGIC);
    memcpy(image.data(), MC_MAGIC, magicLen);
    image[0x80] = 0x01;
    image[0x81] = 0x01;
}
bool PS2Memcard::isOpen() const { return opened; }
bool PS2Memcard::isFormatted() const {
    if (image.size() < 32) return false;
    return memcmp(image.data(), MC_MAGIC, strlen(MC_MAGIC)) == 0;
}
uint32_t PS2Memcard::getTotalPages() const { return TOTAL_PAGES; }
std::string PS2Memcard::getPath() const { return path; }
void PS2Memcard::close() {
    opened = false;
    path.clear();
    image.clear();
}
bool PS2Memcard::readPage(uint32_t page, uint8_t* out) {
    if (!opened || !out || page >= TOTAL_PAGES) return false;
    memcpy(out, image.data() + (size_t)page * MC_PAGE_SIZE, MC_PAGE_SIZE);
    return true;
}
bool PS2Memcard::writePage(uint32_t page, const uint8_t* data) {
    if (!opened || !data || page >= TOTAL_PAGES) return false;
    memcpy(image.data() + (size_t)page * MC_PAGE_SIZE, data, MC_PAGE_SIZE);
    return true;
}
bool PS2Memcard::save() {
    if (path.empty() || image.size() != CARD_SIZE) return false;
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    size_t n = fwrite(image.data(), 1, CARD_SIZE, f);
    fclose(f);
    return n == CARD_SIZE;
}
