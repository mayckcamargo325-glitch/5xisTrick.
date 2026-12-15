#include "injector.hpp"
#include "offsets.hpp"
#include <fstream>
#include <cstring>
#include <dirent.h>
#include <sys/uio.h>
#include <unistd.h>

struct MemHandle {
    int pid = -1;
    uintptr_t base = 0;
};

Injector::Injector() { m_h = new MemHandle(); }
Injector::~Injector() { delete m_h; }

bool Injector::attach(const std::string& name) {
    DIR* d = opendir("/proc");
    if (!d) return false;
    dirent* e;
    while ((e = readdir(d))) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9') continue;
        int pid = atoi(e->d_name);
        std::ifstream f(std::string("/proc/") + e->d_name + "/cmdline");
        std::string cmd; std::getline(f, cmd);
        if (cmd.find(name) != std::string::npos) {
            m_h->pid = pid;
            // base da libil2cpp.so (ou libgame.so)
            std::ifstream maps(std::string("/proc/") + e->d_name + "/maps");
            std::string line;
            while (std::getline(maps, line)) {
                if (line.find("libil2cpp.so") != std::string::npos) {
                    m_h->base = std::stoull(line.substr(0, line.find('-')), nullptr, 16);
                    break;
                }
            }
            closedir(d);
            return m_h->pid > 0 && m_h->base != 0;
        }
    }
    closedir(d);
    return false;
}

bool Injector::isAttached() const { return m_h->pid > 0; }
uintptr_t Injector::base() const { return m_h->base; }

bool Injector::readRaw(uintptr_t addr, void* buf, size_t len) {
    iovec local{buf, len}, remote{reinterpret_cast<void*>(addr), len};
    return process_vm_readv(m_h->pid, &local, 1, &remote, 1, 0) == (ssize_t)len;
}
bool Injector::writeRaw(uintptr_t addr, const void* buf, size_t len) {
    iovec local{const_cast<void*>(buf), len}, remote{reinterpret_cast<void*>(addr), len};
    return process_vm_writev(m_h->pid, &local, 1, &remote, 1, 0) == (ssize_t)len;
}

uintptr_t Injector::readPtr(uintptr_t addr) {
    return read<uintptr_t>(addr, 0);
}

std::string Injector::readString(uintptr_t strObj) {
    if (!strObj) return {};
    int len = read<int>(strObj + Offsets::String_Length, 0);
    if (len <= 0 || len > 128) return {};
    std::vector<uint16_t> buf(len);
    readRaw(strObj + Offsets::String_Chars, buf.data(), len * 2);
    std::string out; out.reserve(len);
    for (auto c : buf) out.push_back((char)(c & 0x7F));
    return out;
}

// ================== CADEIA ==================

uintptr_t Injector::getGameFacade() {
    // *(lib+off) -> Il2CppClass*, depois static_fields
    uintptr_t klass = readPtr(base() + Offsets::GameFacade);
    if (!klass) return 0;
    return readPtr(klass + Offsets::GameFacade_StaticFields);
}

uintptr_t Injector::getMatchGame() {
    uintptr_t facade = getGameFacade();
    if (!facade) return 0;
    uintptr_t matchGame = readPtr(facade + Offsets::GameFacade_CurrentMatch);
    if (!matchGame) return 0;
    return readPtr(matchGame + Offsets::BaseGame_Match);
}

uintptr_t Injector::getLocalPlayer() {
    uintptr_t match = getMatchGame();
    if (!match) return 0;
    return readPtr(match + Offsets::Match_LocalPlayer);
}

std::vector<uintptr_t> Injector::getEntityList() {
    std::vector<uintptr_t> out;
    uintptr_t match = getMatchGame();
    if (!match) return out;

    uintptr_t dict = readPtr(match + Offsets::Match_PlayerDict);
    if (!dict) return out;

    auto entries = readPtr(dict + Offsets::Dict_Entries);
    auto count   = read<int>(dict + Offsets::Dict_Count, 0);
    if (!entries || count <= 0 || count > 200) return out;

    auto arr = entries + Offsets::Dict_ArrayHeader;
    for (int i = 0; i < count; ++i) {
        auto ent = arr + i * Offsets::Dict_EntryStride;
        auto entity = readPtr(ent + Offsets::Dict_EntryValue);
        if (entity) out.push_back(entity);
    }
    return out;
}

uintptr_t Injector::getDropObjectsDict() {
    uintptr_t match = getMatchGame();
    if (!match) return 0;
    uintptr_t meta = readPtr(match + Offsets::Match_MetaManager);
    if (!meta) return 0;
    return readPtr(meta + Offsets::MetaManager_DropObjects);
}
