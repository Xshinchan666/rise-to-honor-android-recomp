#include "ps2_gs.h"
#include <algorithm>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2GS::PS2GS() : fb(WIDTH * HEIGHT, 0) {}
void PS2GS::clear(uint32_t color) {
    for (size_t i = 0; i < fb.size(); i++) fb[i] = color;
}
void PS2GS::setPixel(int x, int y, uint32_t color) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    fb[(size_t)y * WIDTH + x] = color;
}
void PS2GS::drawBootPattern(uint32_t seed) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            uint32_t r = (uint32_t)((x * 255) / WIDTH);
            uint32_t g = (uint32_t)((y * 255) / HEIGHT);
            uint32_t b = (uint32_t)((seed >> 8) & 0xFF);
            fb[(size_t)y * WIDTH + x] = 0xFF000000 | (r << 16) | (g << 8) | b;
        }
    }
}
void PS2GS::drawRect(int x, int y, int w, int h, uint32_t color) {
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) setPixel(xx, yy, color);
    }
}
static int edgeFunc(int ax, int ay, int bx, int by, int cx, int cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}
void PS2GS::drawTriangle(GSVertex a, GSVertex b, GSVertex c) {
    int minX = std::max(0, std::min(a.x, std::min(b.x, c.x)));
    int maxX = std::min(WIDTH - 1, std::max(a.x, std::max(b.x, c.x)));
    int minY = std::max(0, std::min(a.y, std::min(b.y, c.y)));
    int maxY = std::min(HEIGHT - 1, std::max(a.y, std::max(b.y, c.y)));
    int area = edgeFunc(a.x, a.y, b.x, b.y, c.x, c.y);
    if (area == 0) return;
    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {
            int w0 = edgeFunc(b.x, b.y, c.x, c.y, x, y);
            int w1 = edgeFunc(c.x, c.y, a.x, a.y, x, y);
            int w2 = edgeFunc(a.x, a.y, b.x, b.y, x, y);
            if ((area > 0 && w0 >= 0 && w1 >= 0 && w2 >= 0) || (area < 0 && w0 <= 0 && w1 <= 0 && w2 <= 0)) {
                float f0 = (float)w0 / (float)area;
                float f1 = (float)w1 / (float)area;
                float f2 = (float)w2 / (float)area;
                uint32_t r0 = (a.color >> 16) & 0xFF, g0 = (a.color >> 8) & 0xFF, b0 = a.color & 0xFF;
                uint32_t r1 = (b.color >> 16) & 0xFF, g1 = (b.color >> 8) & 0xFF, b1 = b.color & 0xFF;
                uint32_t r2 = (c.color >> 16) & 0xFF, g2 = (c.color >> 8) & 0xFF, b2 = c.color & 0xFF;
                uint32_t r = (uint32_t)(r0 * f0 + r1 * f1 + r2 * f2);
                uint32_t g = (uint32_t)(g0 * f0 + g1 * f1 + g2 * f2);
                uint32_t bl = (uint32_t)(b0 * f0 + b1 * f1 + b2 * f2);
                setPixel(x, y, 0xFF000000 | (r << 16) | (g << 8) | bl);
            }
        }
    }
}
void PS2GS::setTex0(int which, uint64_t v) {
    if (which == 1) tex0_1 = v; else tex0_2 = v;
    uint32_t tbp = (uint32_t)(v & 0x3FFF);
    uint32_t tbw = (uint32_t)((v >> 14) & 0x3F);
    uint32_t psm = (uint32_t)((v >> 20) & 0x3F);
    LOGI("GS TEX0_%d: tbp=0x%X tbw=%u psm=%u", which, tbp, tbw, psm);
}
void PS2GS::setTex1(int which, uint64_t v) {
    if (which == 1) tex1_1 = v; else tex1_2 = v;
    LOGI("GS TEX1_%d: 0x%llX", which, (unsigned long long)v);
}
void PS2GS::setFrame(int which, uint64_t v) {
    if (which == 1) frame_1 = v; else frame_2 = v;
    LOGI("GS FRAME_%d: fbp=0x%X fbw=%u psm=%u", which, (uint32_t)(v & 0x1FF), (uint32_t)((v >> 16) & 0x3F), (uint32_t)((v >> 24) & 0x3F));
}
void PS2GS::setZbuf(int which, uint64_t v) {
    if (which == 1) zbuf_1 = v; else zbuf_2 = v;
}
void PS2GS::setXYOffset(int which, uint64_t v) {
    ofx = (int)(v & 0xFFFF);
    ofy = (int)((v >> 16) & 0xFFFF);
    LOGI("GS XYOFFSET_%d: ofx=%d ofy=%d", which, ofx, ofy);
}
void PS2GS::setScissor(int which, uint64_t v) {
    if (which == 1) scissor_1 = v; else scissor_2 = v;
}
uint64_t PS2GS::getTex0(int which) const { return which == 1 ? tex0_1 : tex0_2; }
int PS2GS::getOfx() const { return ofx; }
int PS2GS::getOfy() const { return ofy; }
const std::vector<uint32_t>& PS2GS::framebuffer() const { return fb; }
