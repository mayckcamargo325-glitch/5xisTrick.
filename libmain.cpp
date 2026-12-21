#include <jni.h>
#include <android/log.h>
#include "memory.hpp"
#include "../offsets.hpp"
#include "../injector.hpl"

#define LOG_TAG "LucroffzDLL"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern "C" JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_Backend_receberDadosDoHtmlNative_impl(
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

    int  percent = extrairInt("percent");
    int  fov     = extrairInt("fov");
    bool rage    = payload.find("\"rage\":true") != std::string::npos;

    LOGI("DLL recebeu: percent=%d fov=%d rage=%s", percent, fov, rage ? "ON" : "OFF");

    // Aplica memória via injetor
    Injector::processarPorcentagem(percent, fov > 0 ? fov : 90, rage);
}
