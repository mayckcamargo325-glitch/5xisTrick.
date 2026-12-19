// ============================================================
//  Lucroffz Optimizer - Servidor Local (Backend)
//  Compilar: g++ -O2 -std=c++17 servidor.cpp -o servidor -lpthread
//  Rodar:    ./servidor
//  Porta:    5050
// ============================================================

#include <iostream>
#include <string>
#include <sstream>
#include <thread>
#include <mutex>
#include <chrono>
#include <cstring>
#include <atomic>
#include <vector>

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

// ------------------------------------------------------------
// Utilitários
// ------------------------------------------------------------
void log_msg(const string& msg) {
    lock_guard<mutex> lock(log_mutex);
    auto now = chrono::system_clock::now();
    time_t t = chrono::system_clock::to_time_t(now);
    cout << "[" << ctime(&t) << "] " << msg << endl;
}

string extrair_json(const string& body, const string& chave) {
    // Extrai valor de "chave":"valor" de forma simples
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

// ------------------------------------------------------------
// Respostas HTTP
// ------------------------------------------------------------
string resposta_http(int code, const string& status, const string& body) {
    ostringstream oss;
    oss << "HTTP/1.1 " << code << " " << status << "\r\n"
        << "Content-Type: application/json\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n"
        << "\r\n"
        << body;
    return oss.str();
}

string json_status_ok() {
    return "{\"status\":\"ok\",\"servidor\":\"Lucroffz\",\"versao\":\"1.0\"}";
}

string json_injetar_ok(const string& jogo) {
    return "{\"status\":\"ok\",\"msg\":\"Injecao concluida\",\"jogo\":\"" + jogo + "\"}";
}

string json_erro(const string& msg) {
    return "{\"status\":\"erro\",\"msg\":\"" + msg + "\"}";
}

// ------------------------------------------------------------
// Processamento de requisição
// ------------------------------------------------------------
string processar_requisicao(const string& req) {
    // Linha de requisição: METHOD PATH HTTP/1.1
    size_t primeira_linha_fim = req.find("\r\n");
    if (primeira_linha_fim == string::npos) return resposta_http(400, "Bad Request", json_erro("Requisicao invalida"));

    string linha = req.substr(0, primeira_linha_fim);
    istringstream iss(linha);
    string metodo, path, versao;
    iss >> metodo >> path >> versao;

    // Corpo (após \r\n\r\n)
    size_t corpo_pos = req.find("\r\n\r\n");
    string body = (corpo_pos != string::npos) ? req.substr(corpo_pos + 4) : "";

    log_msg("Requisicao: " + metodo + " " + path);

    // Pré-flight CORS
    if (metodo == "OPTIONS") {
        return resposta_http(204, "No Content", "");
    }

    // Rota: /api/status
    if (metodo == "GET" && path == "/api/status") {
        return resposta_http(200, "OK", json_status_ok());
    }

    // Rota: /api/injetar
    if (metodo == "POST" && path == "/api/injetar") {
        string jogo = extrair_json(body, "jogo");
        if (jogo.empty()) jogo = "Free Fire";

        if (jogo != "Free Fire" && jogo != "Free Fire Max") {
            return resposta_http(400, "Bad Request", json_erro("Jogo nao suportado"));
        }

        log_msg("Injetando em: " + jogo);

        // Simula o tempo de injeção (o front-end já tem a barra de progresso)
        this_thread::sleep_for(chrono::milliseconds(300));

        return resposta_http(200, "OK", json_injetar_ok(jogo));
    }

    // Rota não encontrada
    return resposta_http(404, "Not Found", json_erro("Rota nao encontrada"));
}

// ------------------------------------------------------------
// Handler de conexão
// ------------------------------------------------------------
void handle_client(int client_sock) {
    string req;
    char buffer[4096];
    ssize_t bytes;

    // Lê até encontrar \r\n\r\n (fim dos headers)
    while ((bytes = recv(client_sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes] = '\0';
        req += buffer;
        if (req.find("\r\n\r\n") != string::npos) {
            // Se for POST, tenta ler o corpo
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

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------
int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "Falha ao iniciar Winsock" << endl;
        return 1;
    }
#endif

    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        cerr << "Erro ao criar socket" << endl;
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(server_sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        cerr << "Erro no bind (porta " << PORT << " em uso?)" << endl;
        CLOSE_SOCKET(server_sock);
        return 1;
    }

    if (listen(server_sock, 10) < 0) {
        cerr << "Erro no listen" << endl;
        CLOSE_SOCKET(server_sock);
        return 1;
    }

    cout << "==============================================" << endl;
    cout << "  Lucroffz Optimizer - Servidor Local" << endl;
    cout << "  Porta: " << PORT << endl;
    cout << "  Endpoints: GET /api/status | POST /api/injetar" << endl;
    cout << "==============================================" << endl;

    while (rodando) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int client_sock = accept(server_sock, (sockaddr*)&client_addr, &client_len);
        if (client_sock < 0) {
            if (rodando) cerr << "Erro no accept" << endl;
            continue;
        }
        thread(handle_client, client_sock).detach();
    }

    CLOSE_SOCKET(server_sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
