#include "injector.hpl"
#include "memory.hpp"
#include "offsets.hpp"
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <unistd.h>
#include <fcntl.h>
#include <android/log.h>

#define LOG_TAG "5xisInjector"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace ff {

static const char* kPackages[] = {
    "com.dts.freefireth",
    "com.dts.freefiremax",
};

int checkMemoryPermission(pid_t pid) {
    if (pid <= 0) return -EINVAL;
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/mem", pid);
    int fd = open(path, O_RDWR);
    if (fd >= 0) { close(fd); return 0; }
    return -errno;
}

InjectResult injectIntoGame() {
    InjectResult res;
    Memory m;

    for (const char* pkg : kPackages) {
        if (m.attach(pkg)) {
            res.ok   = true;
            res.pid  = m.pid;
            res.base = m.libBase;
            LOGI("Anexado em %s pid=%d base=0x%lx", pkg, (int)m.pid, (unsigned long)m.libBase);
            m.detach();
            return res;
        }
        int err = checkMemoryPermission(m.pid);
        if (err != 0) {
            LOGE("Falha ao abrir /proc/%d/mem: %s (%d)", (int)m.pid, strerror(-err), err);
        }
    }

    res.error = "Jogo não encontrado ou libil2cpp.so não mapeada (sem permissão de /proc/<pid>/mem)";
    LOGE("%s", res.error);
    return res;
}

bool validateOffsets(const Memory& m) {
    uintptr_t il2cpp = m.libBase + InitBase;
    if (!il2cpp) return false;
    uintptr_t sc = m.read<uintptr_t>(il2cpp + StaticClass);
    return sc >= 0x10000;
}

} // namespace ff
