#include "ps2_cdvd.h"
#include <cstdio>
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
bool PS2Cdvd::open(const std::string& path) {
    close();
    if (path.empty()) return false;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    if (sz <= 0) return false;
    totalSectors = (uint32_t)(sz / SECTOR_SIZE);
    this->path = path;
    opened = true;
    isoFile = fopen(path.c_str(), "rb");
    sectorCache.clear();
    cacheHits = 0;
    discType = (totalSectors > 360000) ? 2 : 1;
    LOGI("CDVD dibuka: %s sektor=%u tipe=%s", path.c_str(), totalSectors, getDiscType().c_str());
    return true;
}
std::string PS2Cdvd::getDiscType() const {
    if (discType == 2) return "DVD";
    if (discType == 1) return "CD";
    return "UNKNOWN";
}
bool PS2Cdvd::isOpen() const { return opened; }
void PS2Cdvd::seek(uint32_t lba) {
    currentLba = lba;
    if (totalSectors > 0 && currentLba >= totalSectors) currentLba = totalSectors - 1;
}
uint32_t PS2Cdvd::getCurrentLba() const { return currentLba; }
uint32_t PS2Cdvd::readSectorsToMemory(uint32_t lba, uint32_t count, PS2Memory& mem, uint32_t destAddr) {
    uint32_t done = 0;
    uint8_t sector[SECTOR_SIZE];
    for (uint32_t i = 0; i < count; i++) {
        if (!readSector(lba + i, sector)) break;
        mem.writeBlock(destAddr + i * SECTOR_SIZE, sector, SECTOR_SIZE);
        done++;
    }
    currentLba = lba + done;
    return done;
}
uint32_t PS2Cdvd::getTotalSectors() const { return totalSectors; }
void PS2Cdvd::close() {
    opened = false;
    path.clear();
    totalSectors = 0;
    if (isoFile) { fclose(isoFile); isoFile = nullptr; }
    sectorCache.clear();
}
uint64_t PS2Cdvd::getCacheHits() const { return cacheHits; }
bool PS2Cdvd::readSector(uint32_t lba, uint8_t* out) {
    if (!opened || !out) return false;
    auto it = sectorCache.find(lba);
    if (it != sectorCache.end()) {
        memcpy(out, it->second.data(), SECTOR_SIZE);
        cacheHits++;
        return true;
    }
    std::vector<uint8_t> buf(SECTOR_SIZE);
    bool ok = false;
    if (isoFile) {
        fseek(isoFile, (long)lba * SECTOR_SIZE, SEEK_SET);
        size_t n = fread(buf.data(), 1, SECTOR_SIZE, isoFile);
        ok = (n == SECTOR_SIZE);
    } else {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseek(f, (long)lba * SECTOR_SIZE, SEEK_SET);
        size_t n = fread(buf.data(), 1, SECTOR_SIZE, f);
        fclose(f);
        ok = (n == SECTOR_SIZE);
    }
    if (!ok) return false;
    if (sectorCache.size() >= 64) sectorCache.erase(sectorCache.begin());
    sectorCache[lba] = buf;
    memcpy(out, buf.data(), SECTOR_SIZE);
    return true;
}
std::vector<uint8_t> PS2Cdvd::readSectors(uint32_t lba, uint32_t count) {
    std::vector<uint8_t> out;
    if (!opened || count == 0 || count > 256) return out;
    out.resize((size_t)count * SECTOR_SIZE);
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) { out.clear(); return out; }
    fseek(f, (long)lba * SECTOR_SIZE, SEEK_SET);
    size_t n = fread(out.data(), 1, out.size(), f);
    fclose(f);
    out.resize(n);
    LOGI("CDVD baca %u sektor dari LBA %u (%zu byte)", count, lba, n);
    return out;
}
uint32_t PS2Cdvd::findInDir(uint32_t dirLba, uint32_t dirSize, const std::string& want, uint32_t& outSize, int depth) {
    if (depth > 4) return 0;
    uint8_t sector[SECTOR_SIZE];
    uint32_t sectors = (dirSize + SECTOR_SIZE - 1) / SECTOR_SIZE;
    for (uint32_t s = 0; s < sectors; s++) {
        if (!readSector(dirLba + s, sector)) break;
        uint32_t off = 0;
        while (off < SECTOR_SIZE) {
            uint8_t len = sector[off];
            if (len == 0) break;
            uint8_t nameLen = sector[off + 32];
            uint8_t flags = sector[off + 25];
            uint32_t lba = 0;
            uint32_t sz = 0;
            memcpy(&lba, sector + off + 2, 4);
            memcpy(&sz, sector + off + 10, 4);
            if (nameLen == 1 && (sector[off + 33] == 0x00 || sector[off + 33] == 0x01)) {
                off += len;
                continue;
            }
            std::string fname((char*)(sector + off + 33), nameLen);
            for (char& c : fname) c = (char)toupper((unsigned char)c);
            size_t semi = fname.find(';');
            if (semi != std::string::npos) fname = fname.substr(0, semi);
            if (fname == want) {
                outSize = sz;
                return lba;
            }
            if (flags & 0x02) {
                uint32_t found = findInDir(lba, sz, want, outSize, depth + 1);
                if (found != 0) return found;
            }
            off += len;
        }
    }
    return 0;
}
uint32_t PS2Cdvd::findFileLba(const std::string& name, uint32_t& outSize) {
    uint8_t sector[SECTOR_SIZE];
    if (!readSector(16, sector)) return 0;
    uint32_t rootLba = 0;
    uint32_t rootSize = 0;
    memcpy(&rootLba, sector + 156 + 2, 4);
    memcpy(&rootSize, sector + 156 + 10, 4);
    std::string want = name;
    for (char& c : want) c = (char)toupper((unsigned char)c);
    while (!want.empty() && (want.front() == '\\' || want.front() == '/')) want.erase(want.begin());
    size_t semi = want.find(';');
    if (semi != std::string::npos) want = want.substr(0, semi);
    return findInDir(rootLba, rootSize, want, outSize, 0);
}
std::vector<uint8_t> PS2Cdvd::readFileByName(const std::string& name) {
    uint32_t sz = 0;
    uint32_t lba = findFileLba(name, sz);
    if (lba == 0 || sz == 0) return {};
    std::vector<uint8_t> data(sz);
    uint32_t sectors = (sz + SECTOR_SIZE - 1) / SECTOR_SIZE;
    uint8_t sector[SECTOR_SIZE];
    for (uint32_t s = 0; s < sectors; s++) {
        if (!readSector(lba + s, sector)) break;
        size_t copy = std::min<size_t>(SECTOR_SIZE, sz - (size_t)s * SECTOR_SIZE);
        memcpy(data.data() + (size_t)s * SECTOR_SIZE, sector, copy);
    }
    return data;
}
std::vector<uint8_t> PS2Cdvd::readFile(const std::string& name) {
    return readFileByName(name);
}
std::string PS2Cdvd::getSystemCnf() {
    std::vector<uint8_t> data = readFileByName("SYSTEM.CNF");
    if (data.empty()) return "";
    return std::string((char*)data.data(), data.size());
}
std::string PS2Cdvd::getBootElf() {
    std::string cnf = getSystemCnf();
    if (cnf.empty()) return "";
    const char* key = "BOOT2";
    size_t pos = cnf.find(key);
    if (pos == std::string::npos) return "";
    size_t eq = cnf.find('=', pos);
    if (eq == std::string::npos) return "";
    size_t start = eq + 1;
    while (start < cnf.size() && (cnf[start] == ' ' || cnf[start] == '\t')) start++;
    size_t end = cnf.find_first_of("\r\n", start);
    std::string boot = cnf.substr(start, end == std::string::npos ? std::string::npos : end - start);
    while (!boot.empty() && (boot.back() == ' ' || boot.back() == '\t' || boot.back() == '\r')) boot.pop_back();
    if (boot.rfind("cdrom0:\\", 0) == 0) boot = boot.substr(8);
    return boot;
}
std::vector<std::string> PS2Cdvd::listRootFiles() {
    std::vector<std::string> out;
    uint8_t sector[SECTOR_SIZE];
    if (!readSector(16, sector)) return out;
    uint32_t rootLba = 0;
    uint32_t rootSize = 0;
    memcpy(&rootLba, sector + 156 + 2, 4);
    memcpy(&rootSize, sector + 156 + 10, 4);
    uint32_t sectors = (rootSize + SECTOR_SIZE - 1) / SECTOR_SIZE;
    for (uint32_t s = 0; s < sectors; s++) {
        if (!readSector(rootLba + s, sector)) break;
        uint32_t off = 0;
        while (off < SECTOR_SIZE) {
            uint8_t len = sector[off];
            if (len == 0) break;
            uint8_t nameLen = sector[off + 32];
            if (nameLen > 0 && nameLen < 64) {
                std::string fname((char*)(sector + off + 33), nameLen);
                size_t semi = fname.find(';');
                if (semi != std::string::npos) fname = fname.substr(0, semi);
                if (fname != "." && fname != "..") out.push_back(fname);
            }
            off += len;
        }
    }
    return out;
}
