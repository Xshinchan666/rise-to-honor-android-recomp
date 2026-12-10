#pragma once
#include "ps2_memory.h"
#include <string>
#include <vector>
class PS2Iso {
public:
    bool open(const std::string& path);
    bool isOpen() const;
    std::string getBootElfName();
    bool loadElfToMemory(PS2Memory& mem, uint32_t& entry);
    std::vector<uint8_t> readFile(const std::string& name);
    void close();
private:
    std::string path;
    bool opened = false;
    bool readSector(uint32_t lba, uint8_t* out);
    uint32_t findFileLba(const std::string& name, uint32_t& outSize);
};
