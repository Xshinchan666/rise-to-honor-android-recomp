#include <jni.h>
#include <cstdlib>
#include <cstring>
#include <string>
#include <dirent.h>
#include <android/log.h>
#define LOG_TAG "ps2xRuntime"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
static const char* kGameDir = "/storage/emulated/0/RiseToHonor";
static std::string gCheats;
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
static bool cheatEnabled(const char* name) {
    if (gCheats.empty()) {
        const char* envCheats = getenv("RISE_CHEATS");
        if (envCheats != nullptr) gCheats = envCheats;
    }
    return gCheats.find(name) != std::string::npos;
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
    LOGI("Cheats: god=%d health=%d chi=%d onehit=%d unlock=%d", cheatEnabled("god"), cheatEnabled("health"), cheatEnabled("chi"), cheatEnabled("onehit"), cheatEnabled("unlock"));
    std::string info = "Native ps2xRuntime: ISO=" + isoPath + " BIOS=" + biosPath + " CHEATS=" + gCheats;
    return env->NewStringUTF(info.c_str());
}
extern "C" JNIEXPORT void JNICALL Java_com_rise_honor_MainActivity_nativeButton(JNIEnv* env, jobject thiz, jstring code) {
    const char* c = env->GetStringUTFChars(code, nullptr);
    LOGI("Button pressed: %s", c == nullptr ? "" : c);
    env->ReleaseStringUTFChars(code, c);
}
extern "C" JNIEXPORT void JNICALL Java_com_rise_honor_MainActivity_nativeCheat(JNIEnv* env, jobject thiz, jstring cheats) {
    const char* c = env->GetStringUTFChars(cheats, nullptr);
    gCheats = c == nullptr ? "" : c;
    LOGI("Cheats updated: %s", gCheats.c_str());
    env->ReleaseStringUTFChars(cheats, c);
}
