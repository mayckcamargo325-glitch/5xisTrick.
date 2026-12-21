#pragma once
#include <sys/uio.h>
#include <unistd.h>
#include <cstdint>
#include <cstring>

class Memory {
public:
    static bool read(uintptr_t addr, void* buffer, size_t size) {
        struct iovec local{ buffer, size };
        struct iovec remote{ reinterpret_cast<void*>(addr), size };
        ssize_t n = process_vm_readv(getpid(), &local, 1, &remote, 1, 0);
        return n == static_cast<ssize_t>(size);
    }

    static bool write(uintptr_t addr, const void* buffer, size_t size) {
        struct iovec local{ const_cast<void*>(buffer), size };
        struct iovec remote{ reinterpret_cast<void*>(addr), size };
        ssize_t n = process_vm_writev(getpid(), &local, 1, &remote, 1, 0);
        return n == static_cast<ssize_t>(size);
    }

    template<typename T>
    static T readValue(uintptr_t addr) {
        T val{};
        read(addr, &val, sizeof(T));
        return val;
    }

    template<typename T>
    static void writeValue(uintptr_t addr, T val) {
        write(addr, &val, sizeof(T));
    }
};
