#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <string>

namespace ff {

class Memory {
public:
    pid_t     pid     = 0;
    int       fd      = -1;
    uintptr_t libBase = 0;

    bool attach(const char* package) {
        pid = findPid(package);
        if (pid <= 0) return false;

        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/mem", pid);
        fd = open(path, O_RDWR);
        if (fd < 0) return false;

        libBase = findModule("libil2cpp.so");
        return libBase != 0;
    }

    void detach() {
        if (fd >= 0) close(fd);
        fd = -1;
        pid = 0;
        libBase = 0;
    }

    template<typename T>
    T read(uintptr_t addr) const {
        T v{};
        if (fd < 0 || addr == 0) return v;
        ssize_t n = pread64(fd, &v, sizeof(T), (off_t)addr);
        return (n == (ssize_t)sizeof(T)) ? v : T{};
    }

    template<typename T>
    void write(uintptr_t addr, const T& v) const {
        if (fd < 0 || addr == 0) return;
        pwrite64(fd, &v, sizeof(T), (off_t)addr);
    }

    bool readBytes(uintptr_t addr, void* out, size_t n) const {
        if (fd < 0 || addr == 0) return false;
        return pread64(fd, out, n, (off_t)addr) == (ssize_t)n;
    }

    uintptr_t findModule(const char* module) {
        char maps[64];
        snprintf(maps, sizeof(maps), "/proc/%d/maps", pid);
        FILE* f = fopen(maps, "r");
        if (!f) return 0;

        char line[512];
        uintptr_t base = 0;
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, module)) {
                uintptr_t start = 0;
                sscanf(line, "%lx-", &start);
                base = start;
                break;
            }
        }
        fclose(f);
        return base;
    }

private:
    static pid_t findPid(const char* package) {
        DIR* d = opendir("/proc");
        if (!d) return 0;
        struct dirent* e;
        pid_t found = 0;
        while ((e = readdir(d))) {
            pid_t p = atoi(e->d_name);
            if (p <= 0) continue;
            char cpath[64], cmd[512]{};
            snprintf(cpath, sizeof(cpath), "/proc/%d/cmdline", p);
            FILE* cf = fopen(cpath, "r");
            if (!cf) continue;
            size_t n = fread(cmd, 1, sizeof(cmd) - 1, cf);
            fclose(cf);
            if (n && strstr(cmd, package)) { found = p; break; }
        }
        closedir(d);
        return found;
    }
};

} // namespace ff
