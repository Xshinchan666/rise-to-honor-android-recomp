#include "ps2_iso.h"
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
static uint32_t read32le(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint16_t read16le(const uint8_t* p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}
bool PS2Iso::open(const std::string& p) {
    path = p;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fclose(f);
    opened = true;
    return true;
}
bool PS2Iso::isOpen() const { return opened; }
void PS2Iso::close() { opened = false; }
bool PS2Iso::readSector(uint32_t lba, uint8_t* out) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, (long)lba * 2048L, SEEK_SET);
    size_t n = fread(out, 1, 2048, f);
    fclose(f);
    return n == 2048;
}
uint32_t PS2Iso::findFileLba(const std::string& name, uint32_t& outSize) {
    uint8_t sector[2048];
    if (!readSector(16, sector)) return 0;
    uint32_t rootLba = read32le(sector + 156 + 2);
    uint32_t rootSize = read32le(sector + 156 + 10);
    uint32_t sectors = (rootSize + 2047) / 2048;
    std::string want = name;
    for (char& c : want) c = (char)toupper((unsigned char)c);
    while (!want.empty() && (want.front() == '\\' || want.front() == '/')) want.erase(want.begin());
    size_t semi = want.find(';');
    if (semi != std::string::npos) want = want.substr(0, semi);
    for (uint32_t s = 0; s < sectors; s++) {
        if (!readSector(rootLba + s, sector)) return 0;
        uint32_t off = 0;
        while (off < 2048) {
            uint8_t len = sector[off];
            if (len == 0) break;
            uint8_t nameLen = sector[off + 32];
            std::string entryName((const char*)sector + off + 33, nameLen);
            size_t semi = entryName.find(';');
            if (semi != std::string::npos) entryName = entryName.substr(0, semi);
            std::string upper = entryName;
            for (char& c : upper) c = (char)toupper((unsigned char)c);
            if (upper == want) {
                outSize = read32le(sector + off + 10);
                return read32le(sector + off + 2);
            }
            off += len;
        }
    }
    return 0;
}
std::vector<uint8_t> PS2Iso::readFile(const std::string& name) {
    uint32_t size = 0;
    uint32_t lba = findFileLba(name, size);
    if (lba == 0 || size == 0) return {};
    std::vector<uint8_t> data(size);
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return {};
    fseek(f, (long)lba * 2048L, SEEK_SET);
    size_t n = fread(data.data(), 1, size, f);
    fclose(f);
    data.resize(n);
    return data;
}
std::string PS2Iso::getBootElfName() {
    std::vector<uint8_t> cnf = readFile("SYSTEM.CNF");
    if (cnf.empty()) return "";
    std::string text(cnf.begin(), cnf.end());
    size_t pos = text.find("BOOT2");
    if (pos == std::string::npos) return "";
    size_t eq = text.find('=', pos);
    if (eq == std::string::npos) return "";
    size_t start = text.find_first_not_of(" \t\r\n", eq + 1);
    if (start == std::string::npos) return "";
    size_t end = text.find_first_of("\r\n", start);
    std::string boot = text.substr(start, end - start);
    size_t colon = boot.find(':');
    if (colon != std::string::npos) boot = boot.substr(colon + 1);
    return boot;
}
bool PS2Iso::loadElfToMemory(PS2Memory& mem, uint32_t& entry) {
    std::string elfName = getBootElfName();
    if (elfName.empty()) {
        LOGI("SYSTEM.CNF tidak ditemukan atau BOOT2 kosong");
        return false;
    }
    std::vector<uint8_t> elf = readFile(elfName);
    if (elf.size() < 52 || elf[0] != 0x7F || elf[1] != 'E' || elf[2] != 'L' || elf[3] != 'F') {
        LOGI("ELF %s tidak valid, ukuran %zu", elfName.c_str(), elf.size());
        return false;
    }
    entry = read32le(elf.data() + 24);
    uint32_t phoff = read32le(elf.data() + 28);
    uint16_t phentsize = read16le(elf.data() + 42);
    uint16_t phnum = read16le(elf.data() + 44);
    for (int i = 0; i < phnum; i++) {
        const uint8_t* ph = elf.data() + phoff + i * phentsize;
        uint32_t type = read32le(ph);
        if (type != 1) continue;
        uint32_t offset = read32le(ph + 4);
        uint32_t vaddr = read32le(ph + 8);
        uint32_t filesz = read32le(ph + 16);
        uint32_t memsz = read32le(ph + 20);
        if (offset + filesz <= elf.size()) {
            mem.writeBlock(vaddr, elf.data() + offset, filesz);
        }
        for (uint32_t j = filesz; j < memsz; j++) mem.write8(vaddr + j, 0);
        LOGI("ELF segmen: vaddr=0x%08X filesz=%u memsz=%u", vaddr, filesz, memsz);
    }
    LOGI("ELF %s dimuat, entry=0x%08X", elfName.c_str(), entry);
    return true;
}
