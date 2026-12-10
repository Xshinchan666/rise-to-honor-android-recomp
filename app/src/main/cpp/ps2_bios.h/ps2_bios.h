#pragma once
#include <cstdint>
#include <string>
class PS2Bios {
public:
    static constexpr uint32_t BIOS_ENTRY = 0xBFC00000;
    static constexpr uint32_t BIOS_SIZE_MAX = 4 * 1024 * 1024;
    bool load(const std::string& path);
    bool isValid() const;
    bool isLoaded() const;
    uint32_t getEntry() const;
    std::string getVersion() const;
    uint32_t getSize() const;
private:
    bool loaded = false;
    bool valid = false;
    uint32_t size = 0;
    std::string version;
};
