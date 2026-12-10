#include "ps2_gs.h"
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
PS2GS::PS2GS() : fb(WIDTH * HEIGHT, 0), fbBack(WIDTH * HEIGHT, 0), zb(WIDTH * HEIGHT, 0), texMem(4 * 1024 * 1024, 0), clut(256, 0xFFFFFFFF) {}
void PS2GS::flip() {
    fb.swap(fbBack);
    LOGI("GS flip: buffer depan/belakang ditukar, DISPFB1 fbp=%u fbw=%u", dispfb1 & 0x1FFu, (dispfb1 >> 9) & 0x3Fu);
}
void PS2GS::setDispfb1(uint32_t v) { dispfb1 = v; }
void PS2GS::setDispfb2(uint32_t v) { dispfb2 = v; }
uint32_t PS2GS::getDispfb1() const { return dispfb1; }
uint32_t PS2GS::getDispfb2() const { return dispfb2; }
void PS2GS::clear(uint32_t color) {
    for (size_t i = 0; i < fbBack.size(); i++) { fbBack[i] = color; zb[i] = 0; }
}
void PS2GS::setPixel(int x, int y, uint32_t color) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    if (scissorOn && (x < scX0 || x > scX1 || y < scY0 || y > scY1)) return;
    fbBack[(size_t)y * WIDTH + x] = color;
}
void PS2GS::setPixelZ(int x, int y, uint32_t color, uint32_t z) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
    if (scissorOn && (x < scX0 || x > scX1 || y < scY0 || y > scY1)) return;
    size_t idx = (size_t)y * WIDTH + x;
    if (zTest == 0) return;
    if (zTest == 2 && z < zb[idx]) return;
    if (zTest == 3 && z <= zb[idx]) return;
    zb[idx] = z;
    fbBack[idx] = color;
}
void PS2GS::drawBootPattern(uint32_t seed) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            uint32_t r = (uint32_t)((x * 255) / WIDTH);
            uint32_t g = (uint32_t)((y * 255) / HEIGHT);
            uint32_t b = (uint32_t)((seed >> 8) & 0xFF);
            fbBack[(size_t)y * WIDTH + x] = 0xFF000000 | (r << 16) | (g << 8) | b;
        }
    }
}
void PS2GS::drawLine(GSVertex a, GSVertex b) {
    int dx = abs(b.x - a.x);
    int dy = -abs(b.y - a.y);
    int sx = a.x < b.x ? 1 : -1;
    int sy = a.y < b.y ? 1 : -1;
    int err = dx + dy;
    int x = a.x;
    int y = a.y;
    int steps = dx - dy + 1;
    if (steps <= 0) steps = 1;
    int n = 0;
    while (true) {
        float t = steps > 1 ? (float)n / (float)(steps - 1) : 0.0f;
        uint32_t zz = (uint32_t)(a.z + (b.z - a.z) * t);
        setPixelZ(x, y, a.color, zz);
        if (x == b.x && y == b.y) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
        n++;
        if (n > 2000) break;
    }
}
void PS2GS::drawSprite(GSVertex a, GSVertex b) {
    int x0 = std::min(a.x, b.x);
    int x1 = std::max(a.x, b.x);
    int y0 = std::min(a.y, b.y);
    int y1 = std::max(a.y, b.y);
    int w = x1 - x0;
    int h = y1 - y0;
    if (w <= 0) w = 1;
    if (h <= 0) h = 1;
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            float fu = (float)(x - x0) / (float)w;
            float fv = (float)(y - y0) / (float)h;
            float uu = a.u + (b.u - a.u) * fu;
            float vv = a.v + (b.v - a.v) * fv;
            uint32_t pix = a.color;
            if (texSet) {
                uint32_t tex = sampleTex(uu, vv);
                uint32_t r = ((a.color >> 16) & 0xFF) * ((tex >> 16) & 0xFF) / 255;
                uint32_t g = ((a.color >> 8) & 0xFF) * ((tex >> 8) & 0xFF) / 255;
                uint32_t bl = (a.color & 0xFF) * (tex & 0xFF) / 255;
                pix = 0xFF000000 | (r << 16) | (g << 8) | bl;
            }
            uint32_t sa = (a.color >> 24) & 0xFF;
            if (texSet) {
                uint32_t texA = (sampleTex(uu, vv) >> 24) & 0xFF;
                sa = sa * texA / 255;
            }
            bool skip = false;
            uint32_t out = applyBlend(x, y, pix, sa, skip);
            if (!skip) setPixelZ(x, y, out, (uint32_t)a.z);
        }
    }
}
void PS2GS::drawPoint(GSVertex v) {
    bool skip = false;
    uint32_t out = applyBlend(v.x, v.y, v.color, (v.color >> 24) & 0xFF, skip);
    if (!skip) setPixelZ(v.x, v.y, out, (uint32_t)v.z);
}
void PS2GS::setTexa(uint64_t v) {
    texaReg = v;
    LOGI("GS TEXA: ta0=%u ta1=%u aem=%u", (uint32_t)(v & 0xFF), (uint32_t)((v >> 8) & 0xFF), (uint32_t)((v >> 15) & 0x1));
}
void PS2GS::setAlpha(uint64_t v) {
    alphaReg = v;
    LOGI("GS ALPHA: a=%u b=%u c=%u d=%u fix=%u", (uint32_t)(v & 0x3), (uint32_t)((v >> 2) & 0x3), (uint32_t)((v >> 4) & 0x3), (uint32_t)((v >> 6) & 0x3), (uint32_t)((v >> 32) & 0xFF));
}
void PS2GS::setTest(uint64_t v) {
    testReg = v;
    LOGI("GS TEST: ate=%u atst=%u aref=%u afail=%u", (uint32_t)(v & 0x1), (uint32_t)((v >> 1) & 0x7), (uint32_t)((v >> 4) & 0xFF), (uint32_t)((v >> 15) & 0x1));
}
uint32_t PS2GS::applyBlend(int x, int y, uint32_t src, uint32_t srcA, bool& skip) const {
    skip = false;
    if (testReg & 0x1) {
        uint32_t atst = (uint32_t)((testReg >> 1) & 0x7);
        uint32_t aref = (uint32_t)((testReg >> 4) & 0xFF);
        bool pass = false;
        switch (atst) {
            case 0: pass = false; break;
            case 1: pass = true; break;
            case 2: pass = srcA < aref; break;
            case 3: pass = srcA <= aref; break;
            case 4: pass = srcA == aref; break;
            case 5: pass = srcA >= aref; break;
            case 6: pass = srcA > aref; break;
            case 7: pass = srcA != aref; break;
        }
        if (!pass) {
            uint32_t afail = (uint32_t)((testReg >> 15) & 0x1);
            if (afail == 0) { skip = true; return src; }
        }
    }
    if (!primAbe) return src;
    if (alphaReg == 0) return src;
    size_t idx = (size_t)y * WIDTH + x;
    if (idx >= fbBack.size()) return src;
    uint32_t dst = fbBack[idx];
    uint32_t af = (uint32_t)(alphaReg & 0x3);
    uint32_t bf = (uint32_t)((alphaReg >> 2) & 0x3);
    uint32_t cf = (uint32_t)((alphaReg >> 4) & 0x3);
    uint32_t df = (uint32_t)((alphaReg >> 6) & 0x3);
    uint32_t fix = (uint32_t)((alphaReg >> 32) & 0xFF);
    uint32_t dstA = (dst >> 24) & 0xFF;
    auto chan = [&](int shift) -> uint32_t {
        int cs = (int)((src >> shift) & 0xFF);
        int cd = (int)((dst >> shift) & 0xFF);
        int av = af == 0 ? cs : (af == 1 ? cd : 0);
        int bv = bf == 0 ? cs : (bf == 1 ? cd : 0);
        int cv = cf == 0 ? (int)srcA : (cf == 1 ? (int)dstA : (int)fix);
        int dv = df == 0 ? cs : (df == 1 ? cd : 0);
        int out = ((av - bv) * cv >> 7) + dv;
        if (out < 0) out = 0;
        if (out > 255) out = 255;
        return (uint32_t)out;
    };
    uint32_t r = chan(16), g = chan(8), b = chan(0);
    return (srcA << 24) | (r << 16) | (g << 8) | b;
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
        if (scanmsk == 1 && (y & 1)) continue;
        if (scanmsk == 2 && !(y & 1)) continue;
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
                uint32_t r, g, bl, sa;
                if (primIip) {
                    r = (uint32_t)(r0 * f0 + r1 * f1 + r2 * f2);
                    g = (uint32_t)(g0 * f0 + g1 * f1 + g2 * f2);
                    bl = (uint32_t)(b0 * f0 + b1 * f1 + b2 * f2);
                    sa = (uint32_t)(((a.color >> 24) & 0xFF) * f0 + ((b.color >> 24) & 0xFF) * f1 + ((c.color >> 24) & 0xFF) * f2);
                } else {
                    r = r0; g = g0; bl = b0;
                    sa = (a.color >> 24) & 0xFF;
                }
                uint32_t pix = 0xFF000000 | (r << 16) | (g << 8) | bl;
                if (primTme && texTbp != 0) {
                    float uu = a.u * f0 + b.u * f1 + c.u * f2;
                    float vv = a.v * f0 + b.v * f1 + c.v * f2;
                    uint32_t tex = sampleTex(uu, vv);
                    uint32_t tr = (tex >> 16) & 0xFF, tg = (tex >> 8) & 0xFF, tb = tex & 0xFF;
                    pix = 0xFF000000 | (((r * tr / 255) & 0xFF) << 16) | (((g * tg / 255) & 0xFF) << 8) | ((bl * tb / 255) & 0xFF);
                    sa = sa * ((tex >> 24) & 0xFF) / 255;
                }
                float ff = a.fog * f0 + b.fog * f1 + c.fog * f2;
                if (primFge && ff > 0) {
                    float k = ff / 255.0f;
                    if (k > 1) k = 1;
                    uint32_t pr = (pix >> 16) & 0xFF, pg = (pix >> 8) & 0xFF, pb = pix & 0xFF;
                    uint32_t fr = (fogColor >> 16) & 0xFF, fg = (fogColor >> 8) & 0xFF, fb = fogColor & 0xFF;
                    pr = (uint32_t)(pr * (1 - k) + fr * k);
                    pg = (uint32_t)(pg * (1 - k) + fg * k);
                    pb = (uint32_t)(pb * (1 - k) + fb * k);
                    pix = 0xFF000000 | (pr << 16) | (pg << 8) | pb;
                }
                uint32_t zz = (uint32_t)(a.z * f0 + b.z * f1 + c.z * f2);
                bool skip = false;
                uint32_t out = applyBlend(x, y, pix, sa, skip);
                if (!skip) setPixelZ(x, y, out, zz);
            }
        }
    }
}
void PS2GS::setFogcol(uint64_t v) {
    fogColor = 0xFF000000 | (uint32_t)(v & 0xFFFFFF);
    LOGI("GS FOGCOL: 0x%06X", (uint32_t)(v & 0xFFFFFF));
}
uint32_t PS2GS::getFogcol() const { return fogColor; }
void PS2GS::setScanmsk(uint64_t v) {
    scanmsk = (uint32_t)(v & 0x3);
    LOGI("GS SCANMSK: %u (0=semua baris, 1=genap saja, 2=ganjil saja)", scanmsk);
}
uint32_t PS2GS::getScanmsk() const { return scanmsk; }
void PS2GS::setPrimFlags(uint64_t v) {
    primIip = (v >> 3) & 0x1;
    primTme = (v >> 4) & 0x1;
    primFge = (v >> 5) & 0x1;
    primAbe = (v >> 6) & 0x1;
}
bool PS2GS::getPrimIip() const { return primIip; }
bool PS2GS::getPrimTme() const { return primTme; }
bool PS2GS::getPrimFge() const { return primFge; }
bool PS2GS::getPrimAbe() const { return primAbe; }
void PS2GS::setTex0(int which, uint64_t v) {
    if (which == 1) tex0_1 = v; else tex0_2 = v;
    uint32_t tbp = (uint32_t)(v & 0x3FFF);
    uint32_t tbw = (uint32_t)((v >> 14) & 0x3F);
    uint32_t psm = (uint32_t)((v >> 20) & 0x3F);
    if (which == 1) {
        texTbp = tbp;
        texPsm = psm;
        texCbp = (uint32_t)((v >> 37) & 0x3FFF);
        texCpsm = (uint32_t)((v >> 51) & 0xF);
        texSet = true;
        texW = 1 << ((v >> 26) & 0xF);
        texH = 1 << ((v >> 30) & 0xF);
        if (texW <= 0 || texW > 1024) texW = 256;
        if (texH <= 0 || texH > 1024) texH = 256;
    }
    LOGI("GS TEX0_%d: tbp=0x%X tbw=%u psm=%u tw=%d th=%d cbp=0x%X cpsm=%u", which, tbp, tbw, psm, texW, texH, (uint32_t)((v >> 37) & 0x3FFF), (uint32_t)((v >> 51) & 0xF));
}
uint64_t PS2GS::getTex1(int which) const { return which == 1 ? tex1_1 : tex1_2; }
void PS2GS::setTex1(int which, uint64_t v) {
    if (which == 1) tex1_1 = v; else tex1_2 = v;
    LOGI("GS TEX1_%d: 0x%llX", which, (unsigned long long)v);
}
void PS2GS::setFrame(int which, uint64_t v) {
    if (which == 1) frame_1 = v; else frame_2 = v;
    LOGI("GS FRAME_%d: fbp=0x%X fbw=%u psm=%u", which, (uint32_t)(v & 0x1FF), (uint32_t)((v >> 16) & 0x3F), (uint32_t)((v >> 24) & 0x3F));
}
uint64_t PS2GS::getFrame(int which) const { return which == 1 ? frame_1 : frame_2; }
uint64_t PS2GS::getZbuf(int which) const { return which == 1 ? zbuf_1 : zbuf_2; }
void PS2GS::setZbuf(int which, uint64_t v) {
    if (which == 1) zbuf_1 = v; else zbuf_2 = v;
    zTest = (int)((v >> 32) & 0x3);
    LOGI("GS ZBUF_%d: ztbp=0x%X zpsm=%u ztst=%d", which, (uint32_t)(v & 0x1FF), (uint32_t)((v >> 24) & 0xF), zTest);
}
void PS2GS::setXYOffset(int which, uint64_t v) {
    ofx = (int)(v & 0xFFFF);
    ofy = (int)((v >> 16) & 0xFFFF);
    LOGI("GS XYOFFSET_%d: ofx=%d ofy=%d", which, ofx, ofy);
}
void PS2GS::setScissor(int which, uint64_t v) {
    if (which == 1) scissor_1 = v; else scissor_2 = v;
    scX0 = (int)(v & 0x7FF);
    scX1 = (int)((v >> 16) & 0x7FF);
    scY0 = (int)((v >> 32) & 0x7FF);
    scY1 = (int)((v >> 48) & 0x7FF);
    if (scX0 < 0) scX0 = 0;
    if (scY0 < 0) scY0 = 0;
    if (scX1 >= WIDTH) scX1 = WIDTH - 1;
    if (scY1 >= HEIGHT) scY1 = HEIGHT - 1;
    scissorOn = true;
    LOGI("GS SCISSOR_%d: x=%d..%d y=%d..%d", which, scX0, scX1, scY0, scY1);
}
uint64_t PS2GS::getScissor(int which) const { return which == 1 ? scissor_1 : scissor_2; }
uint64_t PS2GS::getTex0(int which) const { return which == 1 ? tex0_1 : tex0_2; }
int PS2GS::getOfx() const { return ofx; }
int PS2GS::getOfy() const { return ofy; }
void PS2GS::setBitbltbuf(uint64_t v) {
    bitbltDbp = (uint32_t)(v & 0x3FFF);
    LOGI("GS BITBLTBUF: dbp=0x%X", bitbltDbp);
}
uint32_t PS2GS::getBitbltDest() const { return bitbltDbp; }
void PS2GS::setTrxpos(uint64_t v) {
    trxDbx = (uint32_t)((v >> 32) & 0x7FF);
    trxDby = (uint32_t)((v >> 48) & 0x7FF);
    LOGI("GS TRXPOS: dbx=%u dby=%u", trxDbx, trxDby);
}
uint32_t PS2GS::getTrxDbx() const { return trxDbx; }
uint32_t PS2GS::getTrxDby() const { return trxDby; }
uint32_t PS2GS::getTrxRrw() const { return trxRrw; }
uint32_t PS2GS::getTrxRrh() const { return trxRrh; }
void PS2GS::setTrxreg(uint64_t v) {
    trxRrw = (uint32_t)(v & 0xFFF);
    trxRrh = (uint32_t)((v >> 32) & 0xFFF);
    LOGI("GS TRXREG: rrw=%u rrh=%u", trxRrw, trxRrh);
}
void PS2GS::setTrxdir(uint64_t v) {
    trxDir = (uint32_t)(v & 0x3);
    LOGI("GS TRXDIR: %u (0=host->local, 1=local->host, 2=local->local)", trxDir);
}
uint32_t PS2GS::getTrxDir() const { return trxDir; }
uint32_t PS2GS::getTrxDest() const {
    uint32_t w = trxRrw != 0 ? trxRrw : 640;
    return bitbltDbp * 256 + (trxDby * w + trxDbx) * 4;
}
uint32_t PS2GS::getTexCbp() const { return texCbp; }
void PS2GS::setTexclut(uint64_t v) {
    clutCbw = (uint32_t)(v & 0x3F);
    clutCou = (uint32_t)((v >> 6) & 0x3FF);
    clutCov = (uint32_t)((v >> 16) & 0x3FF);
    if (clutCbw == 0) clutCbw = 64;
    LOGI("GS TEXCLUT: cbw=%u cou=%u cov=%u", clutCbw, clutCou, clutCov);
}
uint32_t PS2GS::getClutCbw() const { return clutCbw; }
uint32_t PS2GS::getClutCou() const { return clutCou; }
uint32_t PS2GS::getClutCov() const { return clutCov; }
void PS2GS::uploadTexture(const uint8_t* data, size_t size, uint32_t addr) {
    if (!data || size == 0) return;
    if (addr >= texMem.size()) return;
    size_t n = size;
    if ((size_t)addr + n > texMem.size()) n = texMem.size() - addr;
    memcpy(texMem.data() + addr, data, n);
    if (texSet && texCbp != 0 && addr == texCbp * 256) {
        size_t entries = 256;
        size_t start = (size_t)clutCov * clutCbw + clutCou;
        if (start >= 256) start = 0;
        if (texCpsm == 0) {
            for (size_t i = 0; i < entries && i * 4 + 4 <= n && start + i < 256; i++) {
                uint32_t c = 0;
                memcpy(&c, data + i * 4, 4);
                clut[start + i] = 0xFF000000 | c;
            }
        } else {
            for (size_t i = 0; i < entries && i * 2 + 2 <= n && start + i < 256; i++) {
                uint16_t c = 0;
                memcpy(&c, data + i * 2, 2);
                uint32_t r = ((c >> 0) & 0x1F) * 255 / 31;
                uint32_t g = ((c >> 5) & 0x1F) * 255 / 31;
                uint32_t b = ((c >> 10) & 0x1F) * 255 / 31;
                uint32_t a = (c & 0x8000) ? 0xFF000000 : 0x00000000;
                clut[start + i] = a | (r << 16) | (g << 8) | b;
            }
        }
        LOGI("GS CLUT dimuat %zu entri dari 0x%X cpsm=%u", entries, addr, texCpsm);
    }
    LOGI("GS tekstur diunggah %zu byte ke 0x%X", n, addr);
}
void PS2GS::setClamp(int which, uint64_t v) {
    if (which == 1) clamp_1 = v; else clamp_2 = v;
    LOGI("GS CLAMP_%d: wms=%u wmt=%u minu=%u maxu=%u minv=%u maxv=%u", which,
        (uint32_t)(v & 0x7), (uint32_t)((v >> 3) & 0x7),
        (uint32_t)((v >> 6) & 0x3FF), (uint32_t)((v >> 16) & 0x3FF),
        (uint32_t)((v >> 26) & 0x3FF), (uint32_t)((v >> 36) & 0x3FF));
}
uint64_t PS2GS::getClamp(int which) const { return which == 1 ? clamp_1 : clamp_2; }
static float applyWrap(float c, int size, uint32_t mode, uint32_t mn, uint32_t mx) {
    float s = c * (float)size;
    if (mode == 0) {
        s = fmodf(s, (float)size);
        if (s < 0) s += (float)size;
        return s;
    }
    if (mode == 1) {
        if (s < 0) s = 0;
        if (s > (float)(size - 1)) s = (float)(size - 1);
        return s;
    }
    if (mode == 2) {
        if (s < (float)mn) s = (float)mn;
        if (s > (float)mx) s = (float)mx;
        return s;
    }
    float span = (float)(mx - mn + 1);
    if (span <= 0) return (float)mn;
    s = (float)mn + fmodf(s - (float)mn, span);
    if (s < (float)mn) s += span;
    return s;
}
uint32_t PS2GS::sampleTex(float u, float v) const {
    if (texW <= 0 || texH <= 0 || !texSet) return 0xFFFFFFFF;
    uint32_t wms = (uint32_t)(clamp_1 & 0x7);
    uint32_t wmt = (uint32_t)((clamp_1 >> 3) & 0x7);
    uint32_t minu = (uint32_t)((clamp_1 >> 6) & 0x3FF);
    uint32_t maxu = (uint32_t)((clamp_1 >> 16) & 0x3FF);
    uint32_t minv = (uint32_t)((clamp_1 >> 26) & 0x3FF);
    uint32_t maxv = (uint32_t)((clamp_1 >> 36) & 0x3FF);
    if (maxu >= (uint32_t)texW) maxu = (uint32_t)texW - 1;
    if (maxv >= (uint32_t)texH) maxv = (uint32_t)texH - 1;
    float uu = applyWrap(u, texW, wms, minu, maxu);
    float vv = applyWrap(v, texH, wmt, minv, maxv);
    int x = (int)uu;
    int y = (int)vv;
    if (x < 0) x = 0; if (x >= texW) x = texW - 1;
    if (y < 0) y = 0; if (y >= texH) y = texH - 1;
    size_t base = (size_t)texTbp * 256;
    if (texPsm == 0x02) {
        size_t off = base + (size_t)(y * texW + x) * 2;
        if (off + 2 > texMem.size()) return 0xFFFFFFFF;
        uint16_t c = 0;
        memcpy(&c, texMem.data() + off, 2);
        uint32_t r = ((c >> 0) & 0x1F) * 255 / 31;
        uint32_t g = ((c >> 5) & 0x1F) * 255 / 31;
        uint32_t b = ((c >> 10) & 0x1F) * 255 / 31;
        return 0xFF000000 | (r << 16) | (g << 8) | b;
    }
    if (texPsm == 0x01) {
        size_t off = base + (size_t)(y * texW + x) * 3;
        if (off + 3 > texMem.size()) return 0xFFFFFFFF;
        uint32_t r = texMem[off];
        uint32_t g = texMem[off + 1];
        uint32_t b = texMem[off + 2];
        return 0xFF000000 | (r << 16) | (g << 8) | b;
    }
    if (texPsm == 0x13) {
        size_t off = base + (size_t)(y * texW + x);
        if (off >= texMem.size()) return 0xFFFFFFFF;
        return clut[texMem[off] & 0xFF];
    }
    if (texPsm == 0x14) {
        size_t off = base + (size_t)((y * texW + x) / 2);
        if (off >= texMem.size()) return 0xFFFFFFFF;
        uint8_t byte = texMem[off];
        uint32_t idx = (x & 1) ? (byte >> 4) & 0xF : byte & 0xF;
        return clut[idx];
    }
    size_t off = base + (size_t)(y * texW + x) * 4;
    if (off + 4 > texMem.size()) return 0xFFFFFFFF;
    uint32_t c = 0;
    memcpy(&c, texMem.data() + off, 4);
    return c;
}
const std::vector<uint32_t>& PS2GS::framebuffer() const { return fb; }
