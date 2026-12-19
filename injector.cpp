#include <iostream>
#include <string>
#include <thread>
#include <chrono>

struct InjectRequest {
    std::string jogo;
    bool validar() const {
        return jogo == "Free Fire" || jogo == "Free Fire Max";
    }
};

class Injector {
public:
    bool preparar(const std::string& jogo) {
        InjectRequest req{jogo};
        if (!req.validar()) {
            std::cerr << "[ERRO] Jogo nao suportado: " << jogo << std::endl;
            return false;
        }
        std::cout << "[INJECTOR] Preparando pacote para: " << jogo << std::endl;
        return true;
    }

    bool executar(const std::string& jogo) {
        if (!preparar(jogo)) return false;

        std::cout << "[INJECTOR] Conectando ao backend local..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        std::cout << "[INJECTOR] Aplicando configuracao..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(300));

        std::cout << "[INJECTOR] Processo finalizado para " << jogo << std::endl;
        return true;
    }
};

int main(int argc, char** argv) {
    std::string jogo = (argc > 1) ? argv[1] : "Free Fire";
    Injector inj;
    return inj.executar(jogo) ? 0 : 1;
}
