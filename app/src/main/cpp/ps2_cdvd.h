#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>
#include "ps2_memory.h"
class PS2Cdvd {
public:
    static constexpr uint32_t SECTOR_SIZE = 2048;
    bool open(const std::string& path);
    bool isOpen() const;
    bool readSector(uint32_t lba, uint8_t* out);
    std::vector<uint8_t> readSectors(uint32_t lba, uint32_t count);
    std::string getSystemCnf();
    std::string getBootElf();
    std::vector<uint8_t> readFile(const std::string& name);
    std::vector<std::string> listRootFiles();
    uint32_t getTotalSectors() const;
    std::string getDiscType() const;
    void seek(uint32_t lba);
    uint32_t getCurrentLba() const;
    uint32_t readSectorsToMemory(uint32_t lba, uint32_t count, PS2Memory& mem, uint32_t destAddr);
    uint64_t getCacheHits() const;
    void close();
private:
    std::string path;
    bool opened = false;
    FILE* isoFile = nullptr;
    std::unordered_map<uint32_t, std::vector<uint8_t>> sectorCache;
    uint64_t cacheHits = 0;
    uint32_t discType = 0;
    uint32_t totalSectors = 0;
    uint32_t currentLba = 0;
    uint32_t findFileLba(const std::string& name, uint32_t& outSize);
    uint32_t findInDir(uint32_t dirLba, uint32_t dirSize, const std::string& want, uint32_t& outSize, int depth);
    std::vector<uint8_t> readFileByName(const std::string& name);
};
