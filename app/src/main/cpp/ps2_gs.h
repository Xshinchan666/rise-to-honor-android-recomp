#pragma once
#include <cstdint>
#include <vector>
struct GSVertex {
    int x = 0;
    int y = 0;
    uint32_t color = 0xFFFFFFFF;
    float u = 0, v = 0;
    float z = 0;
    float fog = 0;
};
class PS2GS {
public:
    static constexpr int WIDTH = 640;
    static constexpr int HEIGHT = 448;
    PS2GS();
    void clear(uint32_t color);
    void flip();
    void drawBootPattern(uint32_t seed);
    void drawTriangle(GSVertex a, GSVertex b, GSVertex c);
    void drawLine(GSVertex a, GSVertex b);
    void drawSprite(GSVertex a, GSVertex b);
    void drawPoint(GSVertex v);
    void drawRect(int x, int y, int w, int h, uint32_t color);
    void setTex0(int which, uint64_t v);
    void setFogcol(uint64_t v);
    void setTexclut(uint64_t v);
    void setClamp(int which, uint64_t v);
    void setTex1(int which, uint64_t v);
    void setFrame(int which, uint64_t v);
    void setZbuf(int which, uint64_t v);
    void setXYOffset(int which, uint64_t v);
    void setScissor(int which, uint64_t v);
    uint64_t getTex0(int which) const;
    void uploadTexture(const uint8_t* data, size_t size, uint32_t addr);
    void setBitbltbuf(uint64_t v);
    void setTrxpos(uint64_t v);
    void setTrxreg(uint64_t v);
    void setTrxdir(uint64_t v);
    uint32_t getTrxDir() const;
    uint32_t getTrxDest() const;
    uint32_t getBitbltDest() const;
    uint32_t getTexCbp() const;
    void setTexa(uint64_t v);
    void setAlpha(uint64_t v);
    void setTest(uint64_t v);
    uint32_t sampleTex(float u, float v) const;
    int getOfx() const;
    int getOfy() const;
    const std::vector<uint32_t>& framebuffer() const;
private:
    std::vector<uint32_t> fb;
    std::vector<uint32_t> fbBack;
    std::vector<uint32_t> zb;
    int zTest = 1;
    int scX0 = 0, scY0 = 0, scX1 = 639, scY1 = 447;
    bool scissorOn = false;
    uint64_t tex0_1 = 0, tex0_2 = 0, tex1_1 = 0, tex1_2 = 0;
    uint64_t clamp_1 = 0, clamp_2 = 0;
    uint32_t fogColor = 0xFF000000;
    uint32_t clutCbw = 64, clutCou = 0, clutCov = 0;
    uint64_t texaReg = 0, alphaReg = 0, testReg = 0;
    uint64_t frame_1 = 0, frame_2 = 0, zbuf_1 = 0, zbuf_2 = 0;
    uint64_t scissor_1 = 0, scissor_2 = 0;
    int ofx = 0, ofy = 0;
    std::vector<uint8_t> texMem;
    int texW = 0, texH = 0;
    uint32_t texTbp = 0;
    uint32_t texPsm = 0;
    uint32_t texCbp = 0;
    uint32_t texCpsm = 0;
    uint32_t bitbltDbp = 0;
    uint32_t trxDbx = 0, trxDby = 0, trxRrw = 0, trxRrh = 0, trxDir = 0;
    bool texSet = false;
    std::vector<uint32_t> clut;
    void setPixel(int x, int y, uint32_t color);
    uint32_t applyBlend(int x, int y, uint32_t src, uint32_t srcA, bool& skip) const;
    void setPixelZ(int x, int y, uint32_t color, uint32_t z);
};
