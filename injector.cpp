#include "injector.hpl"
#include "offsets.hpp"
#include <android/log.h>
#include <cmath>

#define LOG_TAG "LucroffzInjector"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

static bool g_legitAtivo = false;
static bool g_rageAtivo  = false;
static int  g_fovAtual   = 90;

// Limite para o Precision Legit não passar do osso Neck (0x4E4)
static constexpr float LEGIT_MAX_PITCH_UP = -0.85f;   // trava abaixo do topo da cabeça
static constexpr float LEGIT_SMOOTH       = 0.35f;    // suavização legit

void Injector::aplicarPrecisionLegit(bool ativo) {
    g_legitAtivo = ativo;
    g_rageAtivo  = false;

    if (!ativo) {
        LOGI("[LEGIT] Precision desativado");
        return;
    }

    LOGI("[LEGIT] Precision ativado -> alvo Neck (0x4E4), limite Head (0x4DC)");
    // Exemplo de escrita no AimRotation (0x480) com suavização:
    // float* aim = reinterpret_cast<float*>(localPlayer + Offsets::AimRotation);
    // aim[0] += (targetPitch - aim[0]) * LEGIT_SMOOTH;
    // if (aim[0] < LEGIT_MAX_PITCH_UP) aim[0] = LEGIT_MAX_PITCH_UP;
}

void Injector::aplicarPrecisionRage(int fov, bool ativo) {
    g_rageAtivo  = ativo;
    g_legitAtivo = false;
    g_fovAtual   = fov;

    if (!ativo) {
        LOGI("[RAGE] Precision Rage desativado");
        return;
    }

    LOGI("[RAGE] FOV %d%% + Snap direto no Head (0x4DC) [Dini FF / MandelaFov]", fov);
    // Exemplo de escrita direta:
    // float* aim = reinterpret_cast<float*>(localPlayer + Offsets::AimRotation);
    // aim[0] = targetHeadPitch;
    // aim[1] = targetHeadYaw;
}

bool Injector::processarPorcentagem(int percent, int fov, bool rageMode) {
    LOGI("Recebido do HTML: %d%% | FOV=%d | Modo=%s",
         percent, fov, rageMode ? "RAGE (Dini/Mandela)" : "LEGIT (Precision)");

    if (percent < 60) {
        LOGI("Aguardando porcentagem >= 60%% para aplicar...");
        return false;
    }

    if (rageMode) {
        Injector::aplicarPrecisionRage(fov, true);
    } else {
        Injector::aplicarPrecisionLegit(true);
    }
    return true;
}
