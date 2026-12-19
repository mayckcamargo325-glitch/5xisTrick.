#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>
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

    if (metodo == "OPTIONS")
        return resposta_http(204, "No Content", "");

    if (metodo == "GET" && path == "/api/status") {
        return resposta_http(200, "OK",
            "{\"status\":\"ok\",\"servidor\":\"Lucroffz\",\"versao\":\"1.0\"}");
    }

    if (metodo == "POST" && path == "/api/injetar") {
        string jogo = extrair_json(body, "jogo");
        if (jogo.empty()) jogo = "Free Fire";

        if (jogo != "Free Fire" && jogo != "Free Fire Max")
            return resposta_http(400, "Bad Request",
                "{\"status\":\"erro\",\"msg\":\"jogo invalido\"}");

        log_msg("Injecao solicitada para: " + jogo);
        this_thread::sleep_for(chrono::milliseconds(300));

        return resposta_http(200, "OK",
            "{\"status\":\"ok\",\"msg\":\"Injecao concluida\",\"jogo\":\"" + jogo + "\"}");
    }

    return resposta_http(404, "Not Found",
        "{\"status\":\"erro\",\"msg\":\"rota nao encontrada\"}");
}

void handle_client(int client_sock) {
    string req;
    char buffer[4096];
    ssize_t bytes;

    while ((bytes = recv(client_sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes] = '\0';
        req += buffer;
        if (req.find("\r\n\r\n") != string::npos) {
            size_t corpo_pos = req.find("\r\n\r\n");
            string headers = req.substr(0, corpo_pos);
            size_t cl_pos = headers.find("Content-Length:");
            if (cl_pos != string::npos) {
                size_t cl_fim = headers.find("\r\n", cl_pos);
                int content_length = stoi(headers.substr(cl_pos + 15, cl_fim - cl_pos - 15));
                size_t body_atual = req.size() - (corpo_pos + 4);
                while ((int)body_atual < content_length) {
                    bytes = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
                    if (bytes <= 0) break;
                    buffer[bytes] = '\0';
                    req += buffer;
                    body_atual += bytes;
                }
            }
            break;
        }
    }

    if (!req.empty()) {
        string resp = processar_requisicao(req);
        send(client_sock, resp.c_str(), resp.size(), 0);
    }

    CLOSE_SOCKET(client_sock);
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;
#endif

    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) return 1;

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_sock, (sockaddr*)&addr, sizeof(addr)) < 0) return 1;
    if (listen(server_sock, 10) < 0) return 1;

    cout << "Lucroffz Backend rodando na porta " << PORT << endl;

    while (rodando) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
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
