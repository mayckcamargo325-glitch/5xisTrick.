#ifndef OFFSETS_HPP
#define OFFSETS_HPP

#include <cstdint>

namespace Lucroffz {
namespace Offsets {

    // Estrutura de configuracao de exemplo
    struct ConfigOffsets {
        uintptr_t base_mira       = 0x0;
        uintptr_t precisao        = 0x0;
        uintptr_t recuo           = 0x0;
        uintptr_t velocidade      = 0x0;
        uintptr_t sensibilidade   = 0x0;
    };

    inline ConfigOffsets obter_padrao() {
        return ConfigOffsets{};
    }

} // namespace Offsets
} // namespace Lucroffz

#endif
