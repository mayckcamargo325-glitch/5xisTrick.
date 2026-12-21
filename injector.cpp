// injector.cpp — wrapper que localiza o processo do jogo, valida a lib e
// inicializa o Memory. Compilado no mesmo módulo JNI do libmain.cpp.
#include "memory.hpp"
#include "offsets.hpp"
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <android/log.h>

#define LOG_TAG "5xisInjector"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace ff {

struct InjectResult {
    bool      ok      = false;
    pid_t     pid     = 0;
    uintptr_t base    = 0;
    const char* error = nullptr;
};

// Tenta FF normal e depois FF MAX
static const char* kPackages[] = {
    "com.dts.freefireth",
    "com.dts.freefiremax",
};

InjectResult injectIntoGame() {
    InjectResult res;
    Memory m;
    for (const char* pkg : kPackages) {
        if (m.attach(pkg)) {
            res.ok   = true;
            res.pid  = m.pid;
            res.base = m.libBase;
            LOGI("Anexado em %s pid=%d base=0x%lx", pkg, (int)m.pid, (unsigned long)m.libBase);
            return res;
        }
    }
    res.error = "Jogo não encontrado ou libil2cpp.so não mapeada";
    LOGE("%s", res.error);
    return res;
}

bool validateOffsets(const Memory& m) {
    uintptr_t il2cpp = m.libBase + InitBase;
    if (!il2cpp) return false;
    uintptr_t sc = m.read<uintptr_t>(il2cpp + StaticClass);
    if (!sc || sc < 0x10000) return false;
    return true;
}

} // namespace ff
