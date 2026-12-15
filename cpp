#include "hv/HttpServer.h"
#include "hv/json.hpp"
#include "injector.hpp"
#include "offsets.hpp"
#include <mutex>
#include <atomic>

using json = nlohmann::json;

// ========= ESTADO GLOBAL DAS FUNÇÕES (o que o HTML liga/desliga) =========
struct State {
    std::mutex mtx;
    // MIRA
    bool precision      = false;
    bool aumentarPrec  = false;
    bool reduzirInput  = false;
    bool delayZero     = false;
    bool grudarCabeca  = false;
    bool recuoZero     = false;
    bool efeitoIma     = false;
    bool miraCentral   = false;
    bool miraDescolaPe = false;
    std::string alvo   = "cabeca";
    // OTIMIZAR
    bool resfriarCpu   = false;
    bool resfriarGpu   = false;
    bool boostPerf     = false;
    bool antiTrav      = false;
    bool antiQuedaFps  = false;
    // ARMAS
    bool ump = false, xm8 = false, desert = false, uzi = false;
    // BONECO
    int bonecoNivel    = 1;
    // DPI
    int dpiMouse = 800, dpiEmu = 400;
    // SENSI
    json sensi = json::object();
    // INJEÇÃO
    std::string jogoAtual;
} g_state;

Injector g_inj;

// ========= worker que aplica os toggles no jogo =========
std::atomic<bool> g_running{true};

void applyLoop() {
    using namespace Offsets;
    while (g_running) {
        if (g_inj.isAttached()) {
            uintptr_t player = g_inj.getLocalPlayer();
            if (player) {
                std::lock_guard<std::mutex> lk(g_state.mtx);

                // ----- MIRA -----
                // Ex.: Recuo Zerado -> zera Player_IsFiring / trava flags de recuo
                if (g_state.recuoZero) {
                    // g_inj.write<uint8_t>(player + 0xXXX, 0);  // offset de recuo (você mapeia)
                }

                // Alvo da mira -> escolhe o bone
                uintptr_t boneOff = Bone_Head;
                if (g_state.alvo == "pescoco") boneOff = Bone_Breast;
                else if (g_state.alvo == "aleatorio") {
                    static const uintptr_t opts[] = {Bone_Head, Bone_Breast, Bone_Neck /*adicione se tiver*/};
                    boneOff = opts[rand() % 2];
                }
                uintptr_t boneNode = g_inj.readPtr(player + boneOff);
                // boneNode é ITransformNode -> aqui você lê Vector3 e usa no hook de aimbot
                (void)boneNode;

                // ----- ARMOS: aplica modificadores -----
                if (g_state.ump)    { /* write atributos */ }
                if (g_state.xm8)    { /* ... */ }
                if (g_state.desert) { /* ... */ }
                if (g_state.uzi)    { /* ... */ }

                // ----- CAMERA / MATRIX para ESP (opcional) -----
                uintptr_t cam = g_inj.readPtr(player + Player_Camera);
                if (cam) {
                    uintptr_t camNative = g_inj.readPtr(cam + Camera_IntPtr);
                    float mat[16];
                    if (camNative && g_inj.readMatrix(camNative + Camera_Matrix, mat)) {
                        // matriz pronta pro WorldToScreen (hook de desenho)
                    }
                }
            }
        }
        usleep(100000); // 10Hz
    }
}

// ========= helpers de resposta =========
int reply_json(HttpResponse* resp, const json& j, int code = 200) {
    resp->status_code = code;
    resp->content_type = APPLICATION_JSON;
    resp->body = j.dump();
    return code;
}

int main() {
    // CORS
    auto cors = [](HttpResponse* resp) {
        resp->headers["Access-Control-Allow-Origin"]  = "*";
        resp->headers["Access-Control-Allow-Headers"] = "Content-Type";
        resp->headers["Access-Control-Allow-Methods"] = "POST, GET, OPTIONS";
    };

    std::thread(applyLoop).detach();

    HttpService router;

    router.POST("/api/injetar", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"},{"msg","json inválido"}}, 400);

        std::string jogo = j.value("jogo", "");
        const char* pkg = (jogo == "Free Fire Max")
            ? "com.dts.freefiremax" : "com.dts.freefireth";

        bool ok = g_inj.attach(pkg);
        {
            std::lock_guard<std::mutex> lk(g_state.mtx);
            g_state.jogoAtual = jogo;
        }
        if (!ok) return reply_json(resp, {{"status","err"},{"msg","não anexou ao processo"}}, 500);
        return reply_json(resp, {{"status","ok"},{"jogo",jogo},{"base", g_inj.base()}});
    });

    // ====== FUNÇÕES DE MIRA ======
    router.POST("/api/mira", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"}}, 400);

        std::lock_guard<std::mutex> lk(g_state.mtx);
        g_state.precision      = j.value("precision", false);
        g_state.aumentarPrec   = j.value("aumentarPrecisao", false);
        g_state.reduzirInput   = j.value("reduzirInputLag", false);
        g_state.delayZero      = j.value("delayZero", false);
        g_state.grudarCabeca   = j.value("grudarCabeca", false);
        g_state.recuoZero      = j.value("recuoZero", false);
        g_state.efeitoIma      = j.value("efeitoIma", false);
        g_state.miraCentral    = j.value("miraCentral", false);
        g_state.miraDescolaPe  = j.value("miraDescolaPe", false);
        g_state.alvo           = j.value("alvo", "cabeca");

        return reply_json(resp, {{"status","ok"}});
    });

    // ====== OTIMIZAÇÃO ======
    router.POST("/api/otimizar", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"}}, 400);

        std::lock_guard<std::mutex> lk(g_state.mtx);
        g_state.resfriarCpu  = j.value("resfriarCpu", false);
        g_state.resfriarGpu  = j.value("resfriarGpu", false);
        g_state.boostPerf    = j.value("aumentarDesempenho", false);
        g_state.antiTrav     = j.value("antiTravamento", false);
        g_state.antiQuedaFps = j.value("antiQuedaFps", false);

        // TODO: aplicar via /sys/class/thermal, governor, cgroups, prioridade
        return reply_json(resp, {{"status","ok"}});
    });

    // ====== ARMAS ======
    router.POST("/api/armas", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"}}, 400);

        std::lock_guard<std::mutex> lk(g_state.mtx);
        g_state.ump    = j.value("ump", false);
        g_state.xm8    = j.value("xm8", false);
        g_state.desert = j.value("desert", false);
        g_state.uzi    = j.value("miniUzi", false);
        return reply_json(resp, {{"status","ok"}});
    });

    // ====== BONECO ======
    router.POST("/api/boneco", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"}}, 400);

        std::lock_guard<std::mutex> lk(g_state.mtx);
        g_state.bonecoNivel = j.value("nivel", 1);
        return reply_json(resp, {{"status","ok"}});
    });

    // ====== SENSI ======
    router.POST("/api/sensi", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"},{"msg","json inválido"}}, 400);

        std::lock_guard<std::mutex> lk(g_state.mtx);
        g_state.sensi = j;

        // Aqui você grava nos campos de sensibilidade do Player/MatchGame (offsets você mapeia)
        // Ex: player + SENS_OFFSET_X, SENS_OFFSET_Y, etc.

        return reply_json(resp, {
            {"status","ok"},
            {"aplicado", j.value("famoso","")},
            {"nivel", j.value("nivel","")}
        });
    });

    // ====== DPI ======
    router.POST("/api/dpi", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        auto j = json::parse(req->body, nullptr, false);
        if (j.is_discarded()) return reply_json(resp, {{"status","err"}}, 400);

        std::lock_guard<std::mutex> lk(g_state.mtx);
        g_state.dpiMouse = j.value("mouse", 800);
        g_state.dpiEmu   = j.value("emulador", 400);
        // setprop persist.sys.dpi etc.
        return reply_json(resp, {{"status","ok"},{"mouse",g_state.dpiMouse},{"emulador",g_state.dpiEmu}});
    });

    // ====== STATUS (para o HTML consultar) ======
    router.GET("/api/status", [&](HttpRequest* req, HttpResponse* resp) {
        cors(resp);
        std::lock_guard<std::mutex> lk(g_state.mtx);
        return reply_json(resp, {
            {"status","ok"},
            {"attached", g_inj.isAttached()},
            {"base", g_inj.base()},
            {"jogo", g_state.jogoAtual}
        });
    });

    router.OPTIONS("/api/{path}", [&](HttpRequest*, HttpResponse* resp){
        cors(resp); return 204;
    });

    http_server_t server;
    server.port = 5050;
    server.service = &router;
    server.run();

    g_running = false;
    return 0;
}
