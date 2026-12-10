#pragma once
#include <cstdint>
#include <string>
#include <vector>
struct SifRpc {
    uint32_t rpcId = 0;
    uint32_t funcNo = 0;
    std::string name;
};
class PS2Sif {
public:
    void reset();
    bool bind(const std::string& name, uint32_t rpcId);
    bool call(uint32_t rpcId, uint32_t funcNo);
    int32_t callWithResult(uint32_t rpcId, uint32_t funcNo);
    uint32_t getLastPadResult() const;
    void tick();
    void setPadButtons(uint16_t buttons);
    uint16_t getPadButtons() const;
    uint32_t getBoundCount() const;
    uint32_t getCalls() const;
    std::string getBoundNames() const;
private:
    std::vector<SifRpc> bound;
    uint32_t calls = 0;
    uint16_t padButtons = 0xFFFF;
    uint32_t lastPadResult = 0;
};
