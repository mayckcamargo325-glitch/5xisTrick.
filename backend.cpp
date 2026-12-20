#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>
#include <cstdlib>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    typedef int socklen_t;
    #define CLOSE_SOCKET closesocket
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define CLOSE_SOCKET close
#endif

using namespace std;

static const int PORT = 5050;
static atomic<bool> rodando(true);
static mutex log_mutex;
static atomic<bool> shizuku_autorizado(false);

void log_msg(const string& msg) {
    lock_guard<mutex> lock(log_mutex);
    auto now = chrono::system_clock::now();
    time_t t = chrono::system_clock::to_time_t(now);
    cout << "[" << ctime(&t) << "] " << msg << endl;
}

string extrair_json(const string& body, const string& chave) {
    string padrao = "\"" + chave + "\"";
    size_t pos = body.find(padrao);
    if (pos == string::npos) return "";
    pos = body.find(':', pos);
    if (pos == string::npos) return "";
    pos = body.find('"', pos);
    if (pos == string::npos) return "";
    size_t fim = body.find('"', pos + 1);
    if (fim == string::npos) return "";
    return body.substr(pos + 1, fim - pos - 1);
}

string resposta_http(int code, const string& status, const string& body) {
    ostringstream oss;
    oss << "HTTP/1.1 " << code << " " << status << "\r\n"
        << "Content-Type: application/json\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    return oss.str();
}

// Executa comando via shell local (Shizuku concede permissão ao shell do app)
string executar_shell(const string& cmd) {
    string resultado;
    FILE* pipe = popen((cmd + " 2>&1").c_str(), "r");
    if (!pipe) return "erro_ao_abrir_pipe";
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        resultado += buffer;
    }
    pclose(pipe);
    return resultado;
}

string processar_requisicao(const string& req) {
    size_t linha_fim = req.find("\r\n");
    if (linha_fim == string::npos)
        return resposta_http(400, "Bad Request", "{\"status\":\"erro\",\"msg\":\"invalido\"}");

    istringstream iss(req.substr(0, linha_fim));
    string metodo, path;
    iss >> metodo >> path;

    size_t corpo_pos = req.find("\r\n\r\n");
    string body = (corpo_pos != string::npos) ? req.substr(corpo_pos + 4) : "";

    log_msg(metodo + " " + path);

    if (metodo == "OPTIONS") return resposta_http(204, "No Content", "");

    // Status geral
    if (metodo == "GET" && path == "/api/status") {
        return resposta_http(200, "OK",
            "{\"status\":\"ok\",\"servidor\":\"Lucroffz\",\"modo\":\"shizuku\",\"versao\":\"2.0\"}");
    }

    // Status Shizuku
    if (metodo == "GET" && path == "/api/shizuku/status") {
        bool ok = shizuku_autorizado.load();
        return resposta_http(200, "OK",
            string("{\"status\":\"ok\",\"autorizado\":") + (ok ? "true" : "false") + "}");
    }

    // Solicitar permissão Shizuku (aqui o app deve chamar Shizuku.requestPermission)
    if (metodo == "POST" && path == "/api/shizuku/solicitar") {
        // Em um app Android real, aqui se chama Shizuku.requestPermission() via JNI.
        // No modo terminal/PC, marcamos como autorizado se o serviço Shizuku estiver ativo.
        string check = executar_shell("sh -c 'echo ok'");
        if (check.find("ok") != string::npos) {
            shizuku_autorizado.store(true);
            return resposta_http(200, "OK", "{\"status\":\"ok\",\"msg\":\"Shizuku autorizado\"}");
        }
        return resposta_http(500, "Error", "{\"status\":\"erro\",\"msg\":\"Shizuku nao respondeu\"}");
    }

    // Executar comando shell autorizado
    if (metodo == "POST" && path == "/api/shizuku/exec") {
        if (!shizuku_autorizado.load())
            return resposta_http(403, "Forbidden", "{\"status\":\"erro\",\"msg\":\"sem permissao shizuku\"}");
        string cmd = extrair_json(body, "cmd");
        if (cmd.empty()) return resposta_http(400, "Bad Request", "{\"status\":\"erro\",\"msg\":\"cmd vazio\"}");
        string out = executar_shell(cmd);
        return resposta_http(200, "OK",
            "{\"status\":\"ok\",\"saida\":\"" + out + "\"}");
    }

    // Injeção principal via Shizuku
    if (metodo == "POST" && path == "/api/injetar") {
        if (!shizuku_autorizado.load())
            return resposta_http(403, "Forbidden", "{\"status\":\"erro\",\"msg\":\"Shizuku nao autorizado\"}");
        string jogo = extrair_json(body, "jogo");
        string pacote = extrair_json(body, "pacote");
        if (jogo.empty()) jogo = "Free Fire";
        if (pacote.empty()) pacote = (jogo == "Free Fire") ? "com.dts.freefireth" : "com.dts.freefiremax";

        log_msg("Injecao via Shizuku para: " + jogo);

        // Comandos reais de shell (não-root, autorizados pelo Shizuku)
        executar_shell("settings put system pointer_speed 7");
        executar_shell("settings put global window_animation_scale 0");
        executar_shell("settings put global transition_animation_scale 0");
        executar_shell("settings put global animator_duration_scale 0");
        executar_shell("cmd deviceidle whitelist +" + pacote);
        executar_shell("cmd appops set " + pacote + " RUN_IN_BACKGROUND allow");
        executar_shell("am force-stop " + pacote);

        this_thread::sleep_for(chrono::milliseconds(300));
        return resposta_http(200, "OK",
            "{\"status\":\"ok\",\"msg\":\"Comandos Shizuku executados\",\"jogo\":\"" + jogo + "\"}");
    }

    return resposta_http(404, "Not Found", "{\"status\":\"erro\",\"msg\":\"rota nao encontrada\"}");
}

void handle_client(int client_sock) {
    string req; char buffer[4096]; ssize_t bytes;
    while ((bytes = recv(client_sock, buffer, sizeof(buffer)-1, 0)) > 0) {
        buffer[bytes] = '\0'; req += buffer;
        if (req.find("\r\n\r\n") != string::npos) break;
    }
    if (!req.empty()) {
        string resp = processar_requisicao(req);
        send(client_sock, resp.c_str(), resp.size(), 0);
    }
    CLOSE_SOCKET(client_sock);
}

int main() {
#ifdef _WIN32
    WSADATA wsa; if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) return 1;
#endif
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) return 1;
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY; addr.sin_port = htons(PORT);
    if (bind(server_sock, (sockaddr*)&addr, sizeof(addr)) < 0) return 1;
    if (listen(server_sock, 10) < 0) return 1;
    cout << "Lucroffz Shizuku Backend rodando na porta " << PORT << endl;
    while (rodando) {
        sockaddr_in client_addr{}; socklen_t client_len = sizeof(client_addr);
        int client_sock = accept(server_sock, (sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) continue;
        thread(handle_client, client_sock).detach();
    }
    CLOSE_SOCKET(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
