#include "ps2_gif.h"
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
void PS2Gif::handleReg(uint32_t regId, uint64_t v0, uint64_t v1, PS2GS& gs) {
    switch (regId) {
        case 0x00: {
            primType = (uint32_t)(v0 & 0x7);
            gs.setPrimFlags(v0);
            verts.clear();
            break;
        }
        case 0x01: {
            uint32_t rr = (uint32_t)(v0 & 0xFF);
            uint32_t gg = (uint32_t)((v0 >> 8) & 0xFF);
            uint32_t bb = (uint32_t)((v0 >> 16) & 0xFF);
            uint32_t aa = (uint32_t)((v0 >> 24) & 0xFF);
            curColor = (aa << 24) | (rr << 16) | (gg << 8) | bb;
            if ((curColor >> 24) == 0) curColor |= 0xFF000000;
            break;
        }
        case 0x02: {
            float s = 0, t = 0;
            uint32_t slo = (uint32_t)(v0 & 0xFFFFFFFF);
            uint32_t thi = (uint32_t)((v0 >> 32) & 0xFFFFFFFF);
            memcpy(&s, &slo, 4);
            memcpy(&t, &thi, 4);
            curS = s;
            curT = t;
            curU = s;
            curV = t;
            break;
        }
        case 0x03: {
            curU = (float)((v0 & 0x3FFF) >> 4) / 1024.0f;
            curV = (float)(((v0 >> 16) & 0x3FFF) >> 4) / 1024.0f;
            break;
        }
        case 0x05:
        case 0x04: {
            int x = (int)(((int)(v0 & 0xFFFF) - gs.getOfx()) >> 4);
            int y = (int)(((int)((v0 >> 16) & 0xFFFF) - gs.getOfy()) >> 4);
            GSVertex v;
            v.x = x;
            v.y = y;
            v.z = (float)((v0 >> 32) & 0xFFFFFF);
            v.fog = (regId == 0x04) ? (float)((v0 >> 56) & 0xFF) : 0;
            v.color = curColor;
            v.u = curU;
            v.v = curV;
            addVertex(v, gs);
            break;
        }
        case 0x06: gs.setTex0(1, v0); break;
        case 0x08: gs.setClamp(1, v0); break;
        case 0x09: gs.setClamp(2, v0); break;
        case 0x07: gs.setTex0(2, v0); break;
        case 0x14: gs.setTex1(1, v0); break;
        case 0x15: gs.setTex1(2, v0); break;
        case 0x3B: gs.setTexa(v0); break;
        case 0x3D: gs.setFogcol(v0); break;
        case 0x3F: gs.setTexclut(v0); break;
        case 0x42: gs.setAlpha(v0); break;
        case 0x47: gs.setTest(v0); break;
        case 0x18: gs.setXYOffset(1, v0); break;
        case 0x22: gs.setScanmsk(v0); break;
        case 0x19: gs.setXYOffset(2, v0); break;
        case 0x40: gs.setScissor(1, v0); break;
        case 0x41: gs.setScissor(2, v0); break;
        case 0x50: gs.setBitbltbuf(v0); break;
        case 0x51: gs.setTrxpos(v0); break;
        case 0x52: gs.setTrxreg(v0); break;
        case 0x53: gs.setTrxdir(v0); break;
        case 0x4C: gs.setFrame(1, v0); break;
        case 0x4D: gs.setFrame(2, v0); break;
        case 0x4E: gs.setZbuf(1, v0); break;
        case 0x4F: gs.setZbuf(2, v0); break;
        case 0x61: LOGI("GIF FINISH"); break;
        default: break;
    }
}
uint64_t PS2Gif::getPackets() const { return packets; }
uint64_t PS2Gif::getTriangles() const { return triangles; }
void PS2Gif::flushTriangle(PS2GS& gs) {
    if (verts.size() < 3) return;
    gs.drawTriangle(verts[0], verts[1], verts[2]);
    triangles++;
    verts.clear();
}
void PS2Gif::addVertex(GSVertex v, PS2GS& gs) {
    verts.push_back(v);
    if (primType == 0) {
        if (verts.size() == 3) flushTriangle(gs);
    } else if (primType == 1) {
        if (verts.size() == 3) {
            gs.drawTriangle(verts[0], verts[1], verts[2]);
            triangles++;
            GSVertex a = verts[1];
            GSVertex b = verts[2];
            verts.clear();
            verts.push_back(a);
            verts.push_back(b);
        }
    } else if (primType == 2) {
        if (verts.size() == 3) {
            gs.drawTriangle(verts[0], verts[1], verts[2]);
            triangles++;
            GSVertex a = verts[0];
            GSVertex b = verts[2];
            verts.clear();
            verts.push_back(a);
            verts.push_back(b);
        }
    } else if (primType == 3) {
        if (verts.size() == 2) {
            gs.drawLine(verts[0], verts[1]);
            verts.clear();
        }
    } else if (primType == 4 || primType == 5) {
        if (verts.size() >= 2) {
            gs.drawLine(verts[verts.size() - 2], verts[verts.size() - 1]);
        }
    } else if (primType == 6) {
        if (verts.size() == 2) {
            gs.drawSprite(verts[0], verts[1]);
            verts.clear();
        }
    } else if (primType == 7) {
        gs.drawPoint(v);
        verts.clear();
    }
}
void PS2Gif::processPacket(const uint8_t* data, size_t size, PS2GS& gs) {
    if (!data || size < 16) return;
    packets++;
    uint64_t tagLo = 0;
    uint64_t tagHi = 0;
    memcpy(&tagLo, data, 8);
    memcpy(&tagHi, data + 8, 8);
    uint32_t nloop = (uint32_t)(tagLo & 0x7FFF);
    uint32_t eop = (uint32_t)((tagLo >> 15) & 0x1);
    uint32_t flg = (uint32_t)((tagLo >> 58) & 0x3);
    uint32_t nreg = (uint32_t)((tagHi >> 4) & 0xF);
    uint64_t regsField = tagHi >> 8;
    if (nreg == 0) nreg = 16;
    size_t off = 16;
    if (flg == 2) {
        uint32_t tbp = (uint32_t)(gs.getTex0(1) & 0x3FFF);
        uint32_t dest = gs.getBitbltDest() != 0 ? gs.getTrxDest() : tbp * 256;
        gs.uploadTexture(data + off, size - off, dest);
        LOGI("GIF IMAGE: %zu byte transfer ke GS (dest=0x%X tbp=0x%X)", size - off, dest, tbp);
        return;
    }
    for (uint32_t loop = 0; loop < nloop; loop++) {
        for (uint32_t r = 0; r < nreg; r++) {
            uint32_t regId = (uint32_t)((regsField >> (r * 4)) & 0xF);
            if (flg == 0) {
                if (off + 16 > size) return;
                uint64_t v0 = 0;
                uint64_t v1 = 0;
                memcpy(&v0, data + off, 8);
                memcpy(&v1, data + off + 8, 8);
                off += 16;
                handleReg(regId, v0, v1, gs);
            } else {
                if (off + 8 > size) return;
                uint64_t v0 = 0;
                memcpy(&v0, data + off, 8);
                off += 8;
                handleReg(regId, v0, 0, gs);
            }
        }
        if (eop) break;
    }
}
