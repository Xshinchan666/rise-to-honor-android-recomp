#include "ps2_pad.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2Pad::PS2Pad() : buttons(0xFFFF), lastButton("") {}
uint16_t PS2Pad::codeToBit(const std::string& code) const {
    if (code == "SELECT") return BTN_SELECT;
    if (code == "START") return BTN_START;
    if (code == "UP") return BTN_UP;
    if (code == "RIGHT") return BTN_RIGHT;
    if (code == "DOWN") return BTN_DOWN;
    if (code == "LEFT") return BTN_LEFT;
    if (code == "L1") return BTN_L1;
    if (code == "R1") return BTN_R1;
    if (code == "L2") return BTN_L2;
    if (code == "R2") return BTN_R2;
    if (code == "TRIANGLE") return BTN_TRIANGLE;
    if (code == "CIRCLE") return BTN_CIRCLE;
    if (code == "CROSS") return BTN_CROSS;
    if (code == "SQUARE") return BTN_SQUARE;
    return 0;
}
void PS2Pad::press(const std::string& code) {
    uint16_t bit = codeToBit(code);
    if (bit == 0) return;
    buttons &= (uint16_t)~bit;
    lastButton = code;
    LOGI("PAD press %s mask=0x%04X", code.c_str(), buttons);
}
void PS2Pad::release(const std::string& code) {
    uint16_t bit = codeToBit(code);
    if (bit == 0) return;
    buttons |= bit;
}
uint16_t PS2Pad::getButtons() const { return buttons; }
std::string PS2Pad::getLastButton() const { return lastButton; }
