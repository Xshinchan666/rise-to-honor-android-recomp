#include "ps2_gs.h"
PS2GS::PS2GS() : fb(WIDTH * HEIGHT, 0) {}
void PS2GS::clear(uint32_t color) {
    for (size_t i = 0; i < fb.size(); i++) fb[i] = color;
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
const std::vector<uint32_t>& PS2GS::framebuffer() const { return fb; }
