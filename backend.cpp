#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <mutex>
#include <unordered_map>
#include <android/log.h>

#define LOG_TAG "5xisBackend"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)

namespace ff {

struct State {
    std::mutex mu;
    std::unordered_map<std::string,std::string> kv;
} g_state;

static void handleClient(int fd) {
    char buf[4096]{};
    ssize_t n = read(fd, buf, sizeof(buf)-1);
    if (n <= 0) { close(fd); return; }
    std::string req(buf);

    std::string body = "{\"ok\":true}";
    if (req.find("POST /api/cfg") == 0) {
        auto p = req.find("\r\n\r\n");
        std::string payload = (p != std::string::npos) ? req.substr(p + 4) : "";
        {
            std::lock_guard<std::mutex> lk(g_state.mu);
            g_state.kv["last_cfg"] = payload;
        }
        body = "{\"ok\":true,\"stored\":true}";
    } else if (req.find("GET /api/status") == 0) {
        body = "{\"ok\":true,\"engine\":\"5xisTrick\",\"intent\":\"active\"}";
    } else if (req.find("POST /api/sens") == 0) {
        body = "{\"ok\":true,\"applied\":true}";
    }

    std::string resp =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
    write(fd, resp.c_str(), resp.size());
    close(fd);
}

void runBackend(int port = 8787) {
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) return;
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons((uint16_t)port);
    if (bind(srv, (sockaddr*)&a, sizeof(a)) < 0) { close(srv); return; }
    listen(srv, 8);
    LOGI("Backend escutando em 127.0.0.1:%d", port);
    while (true) {
        int c = accept(srv, nullptr, nullptr);
        if (c >= 0) std::thread(handleClient, c).detach();
    }
}

} // namespace ff
