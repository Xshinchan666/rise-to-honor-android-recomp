#pragma once
#include <cstdint>
#include <vector>
class PS2GS {
public:
    static constexpr int WIDTH = 640;
    static constexpr int HEIGHT = 448;
    PS2GS();
    void clear(uint32_t color);
    void drawBootPattern(uint32_t seed);
    const std::vector<uint32_t>& framebuffer() const;
private:
    std::vector<uint32_t> fb;
};
