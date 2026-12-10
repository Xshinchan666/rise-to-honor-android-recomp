#include "ps2_driver.h"
#include <dirent.h>
#include <cstring>
#include <dlfcn.h>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
const char* PS2Driver::kDriverDir = "/storage/emulated/0/RiseToHonor/drivers";
std::vector<std::string> PS2Driver::listDrivers() {
    std::vector<std::string> out;
    DIR* d = opendir(kDriverDir);
    if (!d) return out;
    struct dirent* entry;
    while ((entry = readdir(d)) != nullptr) {
        std::string name = entry->d_name;
        if (name.size() > 4) {
            std::string lower = name;
            for (char& c : lower) c = (char)tolower((unsigned char)c);
            if (lower.compare(lower.size() - 4, 4, ".zip") == 0) {
                out.push_back(std::string(kDriverDir) + "/" + name);
            }
        }
    }
    closedir(d);
    return out;
}
std::string PS2Driver::pickDriverForGpu(const std::string& gpuName) {
    std::string gpu = gpuName;
    for (char& c : gpu) c = (char)tolower((unsigned char)c);
    std::vector<std::string> drivers = listDrivers();
    if (drivers.empty()) return "";
    bool isAdreno = gpu.find("adreno") != std::string::npos;
    bool isMali = gpu.find("mali") != std::string::npos;
    for (const std::string& d : drivers) {
        std::string lower = d;
        for (char& c : lower) c = (char)tolower((unsigned char)c);
        if (isAdreno && lower.find("turnip") != std::string::npos) return d;
        if (isMali && (lower.find("malisx2") != std::string::npos || lower.find("panvk") != std::string::npos)) return d;
    }
    return drivers[0];
}
bool PS2Driver::loadDriver(const std::string& zipPath) {
    if (zipPath.empty()) return false;
    activeDriver = zipPath;
    LOGI("Driver GPU dipilih: %s (zip AdrenoTools, dimuat saat renderer Vulkan aktif)", zipPath.c_str());
    return true;
}
std::string PS2Driver::getActiveDriver() const { return activeDriver; }
