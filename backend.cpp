// backend.cpp
#include <jni.h>
#include <string>
#include <android/log.h>
#include <cstdlib>

#define LOG_TAG "LucroffzInjector"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static int g_progressPercent = 0;
static int g_fov = 90;
static bool g_precisionEnabled = false;

// Callback chamado pelo Java quando o HTML/JS envia a porcentagem
extern "C" JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_Backend_receberDadosDoHtml(
    JNIEnv* env,
    jobject /* this */,
    jstring jsonData
) {
    const char* jsonCStr = env->GetStringUTFChars(jsonData, nullptr);
    if (!jsonCStr) return;

    std::string payload(jsonCStr);
    LOGI("Recebido do HTML: %s", payload.c_str());

    // Parse simples da porcentagem (ex: "percent":75)
    size_t posPercent = payload.find("\"percent\":");
    if (posPercent != std::string::npos) {
        size_t start = payload.find_first_of("0123456789", posPercent);
        if (start != std::string::npos) {
            g_progressPercent = std::atoi(payload.c_str() + start);
            LOGI("Porcentagem extraída do HTML: %d%%", g_progressPercent);
        }
    }

    // Parse do FOV
    size_t posFov = payload.find("\"fov\":");
    if (posFov != std::string::npos) {
        size_t start = payload.find_first_of("0123456789", posFov);
        if (start != std::string::npos) {
            g_fov = std::atoi(payload.c_str() + start);
            LOGI("FOV extraído: %d", g_fov);
        }
    }

    // Parse do precision (true/false)
    if (payload.find("\"precision\":true") != std::string::npos) {
        g_precisionEnabled = true;
    } else if (payload.find("\"precision\":false") != std::string::npos) {
        g_precisionEnabled = false;
    }

    // Ativa a lógica interna quando a % do HTML passar de 60%
    if (g_progressPercent >= 60) {
        LOGI("Gatilho atingido (%d%%). Aplicando FOV %d e Precision %s...",
             g_progressPercent, g_fov, g_precisionEnabled ? "ON" : "OFF");

        // Chama a função que aplica as offsets no jogo
        // Exemplo: aplicarFovEPrecision(g_fov, g_precisionEnabled);
    }
}

// Exemplo de função para aplicar FOV/Precision nos offsets do jogo
void aplicarFovEPrecision(int fov, bool precision) {
    // Aqui você usa os offsets definidos em offsets.hpp
    // Ex: *(float*)(addr_fov) = (float)fov;
    // if (precision) *(bool*)(addr_precision) = true;
    LOGI("FOV %d e Precision %s aplicados no jogo.", fov, precision ? "ativo" : "inativo");
}
