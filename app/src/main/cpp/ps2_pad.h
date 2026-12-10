#pragma once
#include <cstdint>
#include <string>
class PS2Pad {
public:
    static constexpr uint16_t BTN_SELECT = 0x0001;
    static constexpr uint16_t BTN_L3 = 0x0002;
    static constexpr uint16_t BTN_R3 = 0x0004;
    static constexpr uint16_t BTN_START = 0x0008;
    static constexpr uint16_t BTN_UP = 0x0010;
    static constexpr uint16_t BTN_RIGHT = 0x0020;
    static constexpr uint16_t BTN_DOWN = 0x0040;
    static constexpr uint16_t BTN_LEFT = 0x0080;
    static constexpr uint16_t BTN_L2 = 0x0100;
    static constexpr uint16_t BTN_R2 = 0x0200;
    static constexpr uint16_t BTN_L1 = 0x0400;
    static constexpr uint16_t BTN_R1 = 0x0800;
    static constexpr uint16_t BTN_TRIANGLE = 0x1000;
    static constexpr uint16_t BTN_CIRCLE = 0x2000;
    static constexpr uint16_t BTN_CROSS = 0x4000;
    static constexpr uint16_t BTN_SQUARE = 0x8000;
    PS2Pad();
    void press(const std::string& code);
    void release(const std::string& code);
    uint16_t getButtons() const;
    std::string getLastButton() const;
private:
    uint16_t buttons;
    std::string lastButton;
    uint16_t codeToBit(const std::string& code) const;
};
