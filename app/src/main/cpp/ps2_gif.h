#pragma once
#include "ps2_gs.h"
#include <cstdint>
#include <cstddef>
#include <vector>
class PS2Gif {
public:
    void processPacket(const uint8_t* data, size_t size, PS2GS& gs);
    uint64_t getPackets() const;
    uint64_t getTriangles() const;
private:
    uint64_t packets = 0;
    uint64_t triangles = 0;
    uint32_t primType = 0;
    uint32_t curColor = 0xFFFFFFFF;
    float curU = 0, curV = 0, curS = 0, curT = 0;
    std::vector<GSVertex> verts;
    void flushTriangle(PS2GS& gs);
    void addVertex(GSVertex v, PS2GS& gs);
    void handleReg(uint32_t regId, uint64_t v0, uint64_t v1, PS2GS& gs);
};
