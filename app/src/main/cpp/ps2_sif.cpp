#include "ps2_sif.h"
#include <algorithm>
#include <cstring>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
void PS2Sif::reset() {
    bound.clear();
    calls = 0;
    padButtons = 0xFFFF;
    sif0Buf.clear();
    sif1Buf.clear();
}
void PS2Sif::sendSif0(const uint8_t* data, size_t size) {
    if (!data || size == 0) return;
    sif0Buf.insert(sif0Buf.end(), data, data + size);
}
size_t PS2Sif::recvSif0(uint8_t* out, size_t size) {
    size_t n = std::min(size, sif0Buf.size());
    if (n > 0) {
        memcpy(out, sif0Buf.data(), n);
        sif0Buf.erase(sif0Buf.begin(), sif0Buf.begin() + (long)n);
    }
    return n;
}
void PS2Sif::sendSif1(const uint8_t* data, size_t size) {
    if (!data || size == 0) return;
    sif1Buf.insert(sif1Buf.end(), data, data + size);
}
size_t PS2Sif::recvSif1(uint8_t* out, size_t size) {
    size_t n = std::min(size, sif1Buf.size());
    if (n > 0) {
        memcpy(out, sif1Buf.data(), n);
        sif1Buf.erase(sif1Buf.begin(), sif1Buf.begin() + (long)n);
    }
    return n;
}
size_t PS2Sif::sif0Size() const { return sif0Buf.size(); }
size_t PS2Sif::sif1Size() const { return sif1Buf.size(); }
void PS2Sif::setPadButtons(uint16_t buttons) { padButtons = buttons; }
uint16_t PS2Sif::getPadButtons() const { return padButtons; }
bool PS2Sif::bind(const std::string& name, uint32_t rpcId) {
    for (const auto& b : bound) {
        if (b.rpcId == rpcId) return true;
    }
    SifRpc r;
    r.rpcId = rpcId;
    r.funcNo = 0;
    r.name = name;
    bound.push_back(r);
    LOGI("SIF bind: %s rpc=0x%08X", name.c_str(), rpcId);
    return true;
}
bool PS2Sif::call(uint32_t rpcId, uint32_t funcNo) {
    return callWithResult(rpcId, funcNo) != -1;
}
int32_t PS2Sif::callWithResult(uint32_t rpcId, uint32_t funcNo) {
    for (auto& b : bound) {
        if (b.rpcId == rpcId) {
            b.funcNo = funcNo;
            calls++;
            if (b.name == "padman") {
                lastPadResult = 1;
                LOGI("SIF padman func=%u: tombol=0x%04X hasil=1", funcNo, padButtons);
                return 1;
            }
            if (b.name == "cdvdman") {
                LOGI("SIF cdvdman func=%u: hasil=1 (disc ready)", funcNo);
                return 1;
            }
            if (b.name == "mcman") {
                LOGI("SIF mcman func=%u: hasil=0 (card ok)", funcNo);
                return 0;
            }
            if (b.name == "sio2man") {
                LOGI("SIF sio2man func=%u: hasil=1", funcNo);
                return 1;
            }
            if (b.name == "spu2man") {
                int32_t r = (funcNo == 0) ? 1 : 0;
                LOGI("SIF spu2man func=%u: hasil=%d", funcNo, r);
                return r;
            }
            if (b.name == "ioman") {
                int32_t r = 0;
                if (funcNo == 4) r = -1;
                LOGI("SIF ioman func=%u: hasil=%d", funcNo, r);
                return r;
            }
            return 0;
        }
    }
    return -1;
}
uint32_t PS2Sif::getLastPadResult() const { return lastPadResult; }
void PS2Sif::tick() {
    if (!bound.empty()) calls++;
}
uint32_t PS2Sif::getBoundCount() const { return (uint32_t)bound.size(); }
uint32_t PS2Sif::getCalls() const { return calls; }
std::string PS2Sif::getBoundNames() const {
    std::string out;
    for (size_t i = 0; i < bound.size(); i++) {
        if (i > 0) out += ",";
        out += bound[i].name;
    }
    return out;
}
