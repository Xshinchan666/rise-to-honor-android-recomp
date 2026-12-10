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
    void setTex0(int which, uint64_t v);
    void setTex1(int which, uint64_t v);
    void setFrame(int which, uint64_t v);
    void setZbuf(int which, uint64_t v);
    void setXYOffset(int which, uint64_t v);
    void setScissor(int which, uint64_t v);
    uint64_t getTex0(int which) const;
    int getOfx() const;
    int getOfy() const;
    const std::vector<uint32_t>& framebuffer() const;
private:
    std::vector<uint32_t> fb;
    uint64_t tex0_1 = 0, tex0_2 = 0, tex1_1 = 0, tex1_2 = 0;
    uint64_t frame_1 = 0, frame_2 = 0, zbuf_1 = 0, zbuf_2 = 0;
    uint64_t scissor_1 = 0, scissor_2 = 0;
    int ofx = 0, ofy = 0;
    void setPixel(int x, int y, uint32_t color);
};
