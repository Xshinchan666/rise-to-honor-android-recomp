#pragma once
#include <cstdint>
#include <vector>
struct GSVertex {
    int x = 0;
    int y = 0;
    uint32_t color = 0xFFFFFFFF;
};
class PS2GS {
public:
    static constexpr int WIDTH = 640;
    static constexpr int HEIGHT = 448;
    PS2GS();
    void clear(uint32_t color);
    void drawBootPattern(uint32_t seed);
    void drawTriangle(GSVertex a, GSVertex b, GSVertex c);
    void drawRect(int x, int y, int w, int h, uint32_t color);
    const std::vector<uint32_t>& framebuffer() const;
private:
    std::vector<uint32_t> fb;
    void setPixel(int x, int y, uint32_t color);
};
