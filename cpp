// cpp
#include <jni.h>
#include <string>
#include <android/log.h>
#include "backend.cpp"

#define LOG_TAG "LucroffzEntry"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

extern "C" JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM* vm, void* reserved) {
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) {
        return JNI_ERR;
    }
    LOGI("Lib LucroffzInjector carregada. Base OB 56 AMRV7A 2019121489");
    return JNI_VERSION_1_6;
}

// Wrapper JNI exposto ao Java/JS
extern "C" JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_Backend_receberDadosDoHtmlNative(
    JNIEnv* env, jobject thiz, jstring jsonData
) {
    // Repassa para a implementação em backend.cpp
    Java_com_lucroffz_optimizer_Backend_receberDadosDoHtmlNative_impl(env, thiz, jsonData);
}
