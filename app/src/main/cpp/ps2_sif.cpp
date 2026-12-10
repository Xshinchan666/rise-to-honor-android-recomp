#include "ps2_sif.h"
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
void PS2Sif::reset() {
    bound.clear();
    calls = 0;
    padButtons = 0xFFFF;
}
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
    for (auto& b : bound) {
        if (b.rpcId == rpcId) {
            b.funcNo = funcNo;
            calls++;
            if (b.name == "padman" && funcNo == 1) {
                LOGI("SIF padman baca: tombol=0x%04X", padButtons);
            }
            return true;
        }
    }
    return false;
}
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
