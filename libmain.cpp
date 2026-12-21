#include "memory.hpp"
#include "offsets.hpp"
#include "injector.hpl"
#include <cmath>
#include <algorithm>
#include <thread>
#include <atomic>
#include <chrono>
#include <string>
#include <sstream>
#include <jni.h>
#include <android/log.h>

#define LOG_TAG "5xisTrick"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace ff {

struct Vec3 { float x, y, z; };
static inline Vec3 sub(const Vec3& a, const Vec3& b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
static inline float dot(const Vec3& a, const Vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline float len(const Vec3& a) { return std::sqrt(dot(a,a)); }
static inline float deg(float r) { return r * 57.2957795f; }

struct Config {
    std::atomic<bool>  aimEnabled{false};
    std::atomic<bool>  precisionLegit{false};
    std::atomic<bool>  stickyHead{false};
    std::atomic<bool>  magnet{false};
    std::atomic<bool>  centralize{false};
    std::atomic<bool>  noRecoil{false};
    std::atomic<bool>  zeroDelayTouch{false};
    std::atomic<bool>  reduceInputLag{false};
    std::atomic<int>   targetBone{0};
    std::atomic<float> fov{60.0f};
    std::atomic<float> smooth{0.0f};
    std::atomic<float> magnetStrength{0.35f};
    std::atomic<int>   delayMs{1200};
};

Config   g_cfg;
Memory   g_mem;
std::atomic<bool> g_running{false};
std::thread g_worker;

static uintptr_t boneOffset(int which) {
    switch (which) {
        case 0: return Head;
        case 1: return Neck;
        case 2: return Spine;
        default: return Head;
    }
}

static Vec3 boneWorldPos(const Memory& m, uintptr_t xpose, uintptr_t off) {
    uintptr_t tr = m.read<uintptr_t>(xpose + off);
    if (tr > 0x10000) {
        Vec3 p = m.read<Vec3>(tr + Transform_Position);
        if (std::fabs(p.x) > 0.001f || std::fabs(p.y) > 0.001f || std::fabs(p.z) > 0.001f)
            return p;
    }
    return m.read<Vec3>(xpose + off);
}

static void worldToAngles(const Vec3& cam, const Vec3& tgt, float& yaw, float& pitch) {
    Vec3 d = sub(tgt, cam);
    yaw   = deg(std::atan2(d.x, d.z));
    pitch = deg(std::atan2(d.y, std::hypot(d.x, d.z)));
}

static float lerpAngle(float a, float b, float t) {
    float d = b - a;
    while (d >  180.0f) d -= 360.0f;
    while (d < -180.0f) d += 360.0f;
    return a + d * t;
}

static float angularDist(float y1, float p1, float y2, float p2) {
    float dy = y1 - y2;
    while (dy >  180.0f) dy -= 360.0f;
    while (dy < -180.0f) dy += 360.0f;
    float dp = p1 - p2;
    return std::sqrt(dy*dy + dp*dp);
}

static void tick() {
    if (!g_cfg.aimEnabled.load()) return;

    const uintptr_t libBase = g_mem.libBase;
    if (!libBase || g_mem.fd < 0) return;

    uintptr_t il2cpp     = libBase + InitBase;
    uintptr_t staticCls  = g_mem.read<uintptr_t>(il2cpp + StaticClass);
    uintptr_t match      = g_mem.read<uintptr_t>(staticCls + CurrentMatch);
    if (!match) return;

    uintptr_t local = g_mem.read<uintptr_t>(match + LocalPlayer);
    if (!local || g_mem.read<bool>(local + Player_IsDead)) return;

    uintptr_t followCam = g_mem.read<uintptr_t>(local + FollowCamera);
    uintptr_t cam       = g_mem.read<uintptr_t>(followCam + Camera);
    uintptr_t camTr     = g_mem.read<uintptr_t>(cam + MainCameraTransform);
    Vec3 camPos         = g_mem.read<Vec3>(camTr + Transform_Position);

    uintptr_t rotAddr = local + AimRotation;
    float curYaw      = g_mem.read<float>(rotAddr);
    float curPitch    = g_mem.read<float>(rotAddr + 4);

    uintptr_t dict = g_mem.read<uintptr_t>(match + DictionaryEntities);
    if (!dict) return;

    int       count   = g_mem.read<int>(dict + 0x20);
    uintptr_t entries = g_mem.read<uintptr_t>(dict + 0x18);
    if (count <= 0 || count > 256 || !entries) return;

    uintptr_t bestPlayer = 0;
    float     bestAng    = g_cfg.fov.load();
    float     bestYaw = 0, bestPitch = 0;

    for (int i = 0; i < count; ++i) {
        uintptr_t entry  = entries + (uintptr_t)i * 0x20;
        uintptr_t player = g_mem.read<uintptr_t>(entry + 0x10);
        if (!player || player == local) continue;
        if (g_mem.read<bool>(player + Player_IsDead)) continue;

        uintptr_t shadow = g_mem.read<uintptr_t>(player + Player_ShadowBase);
        if (!shadow) continue;

        uintptr_t am = g_mem.read<uintptr_t>(shadow + AvatarManager);
        uintptr_t av = g_mem.read<uintptr_t>(am + Avatar);
        if (!av || !g_mem.read<bool>(av + Avatar_IsVisible)) continue;

        uintptr_t avData = g_mem.read<uintptr_t>(av + Avatar_Data);
        if (!avData || g_mem.read<bool>(avData + Avatar_Data_IsTeam)) continue;

        uintptr_t xpose = g_mem.read<uintptr_t>(shadow + XPose);
        if (!xpose) continue;

        Vec3 tgt = boneWorldPos(g_mem, xpose, boneOffset(g_cfg.targetBone.load()));
        Vec3 d   = sub(tgt, camPos);
        float dist = len(d);
        if (dist < 1.0f || dist > 450.0f) continue;

        float yaw, pitch;
        worldToAngles(camPos, tgt, yaw, pitch);
        float ang = angularDist(yaw, pitch, curYaw, curPitch);
        if (ang < bestAng) {
            bestAng   = ang;
            bestPlayer = player;
            bestYaw   = yaw;
            bestPitch = pitch;
        }
    }

    if (!bestPlayer) return;

    float alpha = 1.0f;
    if (g_cfg.smooth.load() > 0.0f)
        alpha = std::clamp(1.0f / g_cfg.smooth.load(), 0.02f, 1.0f);
    if (g_cfg.magnet.load())
        alpha = std::min(alpha, g_cfg.magnetStrength.load());

    float newYaw   = lerpAngle(curYaw, bestYaw, alpha);
    float newPitch = curPitch + (bestPitch - curPitch) * alpha;
    newPitch = std::clamp(newPitch, -85.0f, 85.0f);

    g_mem.write<float>(rotAddr,     newYaw);
    g_mem.write<float>(rotAddr + 4, newPitch);
}

static void workerLoop() {
    while (g_running.load()) {
        tick();
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
}

} // namespace ff

// ---------- JNI ----------
using namespace ff;

extern "C" {

JNIEXPORT jint JNICALL
Java_com_lucroffz_optimizer_NativeBridge_attach(JNIEnv* env, jobject, jstring pkg) {
    const char* s = env->GetStringUTFChars(pkg, nullptr);
    bool ok = g_mem.attach(s);
    if (ok) {
        g_mem.write<uint8_t>(0, 0); // no-op; mantém fd aberto
    }
    env->ReleaseStringUTFChars(pkg, s);
    return ok ? 1 : 0;
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_detach(JNIEnv*, jobject) {
    g_running.store(false);
    if (g_worker.joinable()) g_worker.join();
    g_mem.detach();
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_start(JNIEnv*, jobject) {
    if (g_running.exchange(true)) return;
    g_worker = std::thread(workerLoop);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_stop(JNIEnv*, jobject) {
    g_running.store(false);
    if (g_worker.joinable()) g_worker.join();
}

JNIEXPORT jboolean JNICALL
Java_com_lucroffz_optimizer_NativeBridge_isAttached(JNIEnv*, jobject) {
    return (g_mem.fd >= 0 && g_mem.libBase != 0) ? JNI_TRUE : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setAim(JNIEnv*, jobject, jboolean on) {
    g_cfg.aimEnabled.store(on);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setPrecision(JNIEnv*, jobject, jboolean on) {
    g_cfg.precisionLegit.store(on);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setStickyHead(JNIEnv*, jobject, jboolean on) {
    g_cfg.stickyHead.store(on);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setMagnet(JNIEnv*, jobject, jboolean on) {
    g_cfg.magnet.store(on);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setCentralize(JNIEnv*, jobject, jboolean on) {
    g_cfg.centralize.store(on);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setNoRecoil(JNIEnv*, jobject, jboolean on) {
    g_cfg.noRecoil.store(on);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setBone(JNIEnv*, jobject, jint bone) {
    g_cfg.targetBone.store(bone);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setFov(JNIEnv*, jobject, jfloat fov) {
    g_cfg.fov.store(fov);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setSmooth(JNIEnv*, jobject, jfloat s) {
    g_cfg.smooth.store(s);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_setMagnetStrength(JNIEnv*, jobject, jfloat s) {
    g_cfg.magnetStrength.store(s);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_applySensitivity(JNIEnv* env, jobject, jstring name) {
    const char* s = env->GetStringUTFChars(name, nullptr);
    LOGI("applySensitivity(%s)", s ? s : "null");
    // Aplicação real depende de localizar a struct de sensibilidade no match;
    // por ora registra e usa os presets como referência de config.
    if (s && strcmp(s, "Dini FF") == 0) {
        g_cfg.fov.store(75.0f);
        g_cfg.smooth.store(1.2f);
    } else if (s && strcmp(s, "MandelaFov") == 0) {
        g_cfg.fov.store(90.0f);
        g_cfg.smooth.store(1.0f);
        g_cfg.magnet.store(true);
    } else {
        g_cfg.fov.store(80.0f);
        g_cfg.smooth.store(1.2f);
    }
    env->ReleaseStringUTFChars(name, s);
}

JNIEXPORT void JNICALL
Java_com_lucroffz_optimizer_NativeBridge_pushConfig(JNIEnv* env, jobject, jstring json) {
    const char* s = env->GetStringUTFChars(json, nullptr);
    if (s) {
        LOGI("pushConfig: %s", s);
    }
    env->ReleaseStringUTFChars(json, s);
}

JNIEXPORT jstring JNICALL
Java_com_lucroffz_optimizer_NativeBridge_getVersion(JNIEnv* env, jobject) {
    return env->NewStringUTF("5xisTrick/1.0");
}

} // extern "C"
