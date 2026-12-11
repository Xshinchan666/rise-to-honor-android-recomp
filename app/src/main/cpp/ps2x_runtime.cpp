#include <jni.h>
#include <cstdlib>
#include <cstring>
#include <string>
#include <dirent.h>
#include <thread>
#include <atomic>
#include <unistd.h>
#include <android/log.h>
#include "ps2_vm.h"
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
static const char* kGameDir = "/storage/emulated/0/RiseToHonor";
static std::string gCheats;
static PS2VM gVm;
static std::thread gLoopThread;
static std::atomic<bool> gLoopRunning(false);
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
extern "C" JNIEXPORT jstring JNICALL
Java_com_rise_honor_MainActivity_nativeInit(JNIEnv* env, jobject thiz) {
    const char* isoEnv = getenv("RISE_ISO_PATH");
    const char* biosEnv = getenv("RISE_BIOS_PATH");
    const char* gameEnv = getenv("RISE_GAME_DIR");
    const char* cheatEnv = getenv("RISE_CHEATS");
    std::string isoPath = isoEnv ? std::string(isoEnv) : resolvePath("RISE_TO_HONOR_ISO", ".iso");
    std::string biosPath = biosEnv ? std::string(biosEnv) : resolvePath("RISE_TO_HONOR_BIOS", ".bin");
    std::string gameDir = gameEnv ? std::string(gameEnv) : kGameDir;
    if (cheatEnv) gCheats = cheatEnv;
    if (isoPath.empty()) return env->NewStringUTF("Tidak ada ISO di /storage/emulated/0/RiseToHonor");
    if (biosPath.empty()) return env->NewStringUTF("Tidak ada BIOS (.bin) di /storage/emulated/0/RiseToHonor");
    std::string out = gVm.boot(isoPath, biosPath, gCheats);
    LOGI("nativeInit: iso=%s bios=%s gameDir=%s cheats=%s out=%s", isoPath.c_str(), biosPath.c_str(), gameDir.c_str(), gCheats.c_str(), out.c_str());
    return env->NewStringUTF(out.c_str());
}
extern "C" JNIEXPORT jshortArray JNICALL
Java_com_rise_honor_MainActivity_nativeGetAudioSamples(JNIEnv* env, jobject thiz, jint count) {
    if (count <= 0) return env->NewShortArray(0);
    if (count > 4096) count = 4096;
    std::vector<int16_t> samples((size_t)count);
    gVm.generateAudio(samples.data(), count);
    jshortArray arr = env->NewShortArray(count);
    env->SetShortArrayRegion(arr, 0, count, samples.data());
    return arr;
}
extern "C" JNIEXPORT void JNICALL
Java_com_rise_honor_MainActivity_nativeStartLoop(JNIEnv* env, jobject thiz) {
    if (gLoopRunning.load()) return;
    gLoopRunning.store(true);
    gLoopThread = std::thread([]() {
        while (gLoopRunning.load()) {
            gVm.runFrame();
            usleep(16666);
        }
    });
    LOGI("Loop emulasi dimulai");
}
extern "C" JNIEXPORT void JNICALL
Java_com_rise_honor_MainActivity_nativeStopLoop(JNIEnv* env, jobject thiz) {
    if (!gLoopRunning.load()) return;
    gLoopRunning.store(false);
    if (gLoopThread.joinable()) gLoopThread.join();
    LOGI("Loop emulasi berhenti");
}
extern "C" JNIEXPORT jintArray JNICALL
Java_com_rise_honor_MainActivity_nativeGetFrame(JNIEnv* env, jobject thiz) {
    const std::vector<uint32_t>& frame = gVm.getFramebuffer();
    jintArray arr = env->NewIntArray((jsize)frame.size());
    if (!frame.empty()) {
        env->SetIntArrayRegion(arr, 0, (jsize)frame.size(), (const jint*)frame.data());
    }
    return arr;
}
extern "C" JNIEXPORT jstring JNICALL
Java_com_rise_honor_MainActivity_nativeGetStatus(JNIEnv* env, jobject thiz) {
    std::string s = gVm.getStatus();
    return env->NewStringUTF(s.c_str());
}
extern "C" JNIEXPORT void JNICALL
Java_com_rise_honor_MainActivity_nativeButton(JNIEnv* env, jobject thiz, jstring code) {
    if (code == nullptr) return;
    const char* text = env->GetStringUTFChars(code, nullptr);
    if (text) gVm.pressButton(text);
    if (text) env->ReleaseStringUTFChars(code, text);
}
extern "C" JNIEXPORT void JNICALL
Java_com_rise_honor_MainActivity_nativeCheat(JNIEnv* env, jobject thiz, jstring cheats) {
    if (cheats == nullptr) {
        gCheats.clear();
        return;
    }
    const char* text = env->GetStringUTFChars(cheats, nullptr);
    gCheats = text ? text : "";
    if (text) env->ReleaseStringUTFChars(cheats, text);
    gVm.applyCheat(gCheats);
}
