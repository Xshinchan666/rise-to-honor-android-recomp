#pragma once
#include "ps2_memory.h"
#include "ps2_ee.h"
#include "ps2_iso.h"
#include <string>
class PS2VM {
public:
    PS2VM();
    std::string boot(const std::string& isoPath, const std::string& biosPath, const std::string& cheats);
    std::string getStatus() const;
    void applyCheat(const std::string& cheats);
    void pressButton(const std::string& code);
private:
    PS2Memory mem;
    PS2EE ee;
    PS2Iso iso;
    std::string status;
    std::string cheatList;
    void applyCheatsToMemory();
};
