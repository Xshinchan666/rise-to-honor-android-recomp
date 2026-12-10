#include "ps2_gs.h"
PS2GS::PS2GS() : fb(WIDTH * HEIGHT, 0) {}
void PS2GS::clear(uint32_t color) {
    for (size_t i = 0; i < fb.size(); i++) fb[i] = color;
}
const std::vector<uint32_t>& PS2GS::framebuffer() const { return fb; }
