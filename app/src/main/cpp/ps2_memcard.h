#pragma once
#include <cstdint>
#include <string>
#include <vector>

class PS2Memcard {
public:
    static constexpr uint32_t CARD_SIZE = 8 * 1024 * 1024;
    static constexpr uint32_t MC_PAGE_SIZE = 512;
    static constexpr uint32_t TOTAL_PAGES = CARD_SIZE / MC_PAGE_SIZE;
    bool open(const std::string& path);
    bool isOpen() const;
    bool isFormatted() const;
    bool readPage(uint32_t page, uint8_t* out);
    bool writePage(uint32_t page, const uint8_t* data);
    bool save();
    uint32_t getTotalPages() const;
    std::string getPath() const;
    void close();
private:
    std::string path;
    bool opened = false;
    std::vector<uint8_t> image;
    void format();
};
