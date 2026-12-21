#include <jni.h>
#include <string>
#include <android/log.h>
#include <cstdlib>
#include "injector.hpl"

#define LOG_TAG "LucroffzBackend"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern "C" JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_Backend_receberDadosDoHtmlNative(
    JNIEnv* env, jobject, jstring jsonData
) {
    const char* jsonCStr = env->GetStringUTFChars(jsonData, nullptr);
    if (!jsonCStr) return;
    std::string payload(jsonCStr);
    env->ReleaseStringUTFChars(jsonData, jsonCStr);

    auto extrairInt = [&](const std::string& key) -> int {
        size_t pos = payload.find("\"" + key + "\":");
        if (pos == std::string::npos) return 0;
        size_t start = payload.find_first_of("0123456789", pos);
        return start != std::string::npos ? std::atoi(payload.c_str() + start) : 0;
    };

    int  percent   = extrairInt("percent");
    int  fov       = extrairInt("fov");
    bool precision = payload.find("\"precision\":true") != std::string::npos;
    bool rage      = payload.find("\"rage\":true") != std::string::npos;

    LOGI("HTML -> percent=%d fov=%d precision=%s rage=%s",
         percent, fov, precision ? "ON" : "OFF", rage ? "ON" : "OFF");

    // Se for Dini FF ou MandelaFov -> rage=true (fov 90)
    // Se for apenas Precision na aba Mira -> rage=false (legit)
    if (Injector::processarPorcentagem(percent, fov > 0 ? fov : 90, rage)) {
        LOGI("Aplicado com sucesso!");
    }
}
