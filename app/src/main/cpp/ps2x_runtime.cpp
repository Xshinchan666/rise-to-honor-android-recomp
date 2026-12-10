#include <jni.h>
#include <cstdlib>
#include <cstring>
#include <string>
#include <dirent.h>
#include <android/log.h>
#include "ps2_vm.h"
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
static const char* kGameDir = "/storage/emulated/0/RiseToHonor";
static std::string gCheats;
static PS2VM gVm;
static std::string findFileWithSuffix(const std::string& dir, const char* suffix) {
    DIR* d = opendir(dir.c_str());
    if (!d) return "";
    struct dirent* entry;
    std::string result;
    size_t suffixLen = strlen(suffix);
    while ((entry = readdir(d)) != nullptr) {
        std::string name = entry->d_name;
        if (name.size() > suffixLen) {
            std::string lower = name;
            for (char& c : lower) c = (char)tolower((unsigned char)c);
            if (lower.compare(lower.size() - suffixLen, suffixLen, suffix) == 0) {
                result = dir + "/" + name;
                break;
            }
        }
    }
    closedir(d);
    return result;
}
static std::string resolvePath(const char* envName, const char* suffix) {
    const char* fromEnv = getenv(envName);
    if (fromEnv != nullptr && fromEnv[0] != '\0') {
        return std::string(fromEnv);
    }
    return findFileWithSuffix(kGameDir, suffix);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_rise_honor_MainActivity_nativeInit(JNIEnv* env, jobject thiz) {
    std::string isoPath = resolvePath("RISE_ISO_PATH", ".iso");
    std::string biosPath = resolvePath("RISE_BIOS_PATH", ".bin");
    const char* gameDir = getenv("RISE_GAME_DIR");
    if (gameDir == nullptr || gameDir[0] == '\0') {
        gameDir = kGameDir;
    }
    const char* cheats = getenv("RISE_CHEATS");
    if (cheats != nullptr) gCheats = cheats;
    LOGI("RISE_GAME_DIR=%s", gameDir);
    LOGI("RISE_ISO_PATH=%s", isoPath.c_str());
    LOGI("RISE_BIOS_PATH=%s", biosPath.c_str());
    LOGI("RISE_CHEATS=%s", gCheats.c_str());
    std::string vmStatus;
    if (!isoPath.empty()) {
        vmStatus = gVm.boot(isoPath, biosPath, gCheats);
    } else {
        vmStatus = "VM FINAL: menunggu ISO di /storage/emulated/0/RiseToHonor";
    }
    std::string info = "Native ps2xRuntime FINAL (dari nol): ISO=" + isoPath + " BIOS=" + biosPath + " CHEATS=" + gCheats + "\n" + vmStatus;
    return env->NewStringUTF(info.c_str());
}
extern "C" JNIEXPORT jshortArray JNICALL
Java_com_rise_honor_MainActivity_nativeGetAudioSamples(JNIEnv* env, jobject thiz, jint count) {
    if (count <= 0 || count > 65536) count = 4096;
    std::vector<int16_t> samples((size_t)count);
    gVm.generateAudio(samples.data(), (int)count);
    jshortArray arr = env->NewShortArray(count);
    if (arr == nullptr) return nullptr;
    env->SetShortArrayRegion(arr, 0, count, samples.data());
    return arr;
}
extern "C" JNIEXPORT jintArray JNICALL
Java_com_rise_honor_MainActivity_nativeGetFrame(JNIEnv* env, jobject thiz) {
    const std::vector<uint32_t>& fb = gVm.getFramebuffer();
    jintArray arr = env->NewIntArray((jsize)fb.size());
    if (arr == nullptr) return nullptr;
    env->SetIntArrayRegion(arr, 0, (jsize)fb.size(), (const jint*)fb.data());
    return arr;
}
extern "C" JNIEXPORT void JNICALL Java_com_rise_honor_MainActivity_nativeButton(JNIEnv* env, jobject thiz, jstring code) {
    const char* c = env->GetStringUTFChars(code, nullptr);
    std::string s = c == nullptr ? "" : c;
    LOGI("Button pressed: %s", s.c_str());
    gVm.pressButton(s);
    env->ReleaseStringUTFChars(code, c);
}
extern "C" JNIEXPORT void JNICALL Java_com_rise_honor_MainActivity_nativeCheat(JNIEnv* env, jobject thiz, jstring cheats) {
    const char* c = env->GetStringUTFChars(cheats, nullptr);
    gCheats = c == nullptr ? "" : c;
    LOGI("Cheats updated: %s", gCheats.c_str());
    gVm.applyCheat(gCheats);
    env->ReleaseStringUTFChars(cheats, c);
}
