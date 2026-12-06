// Oráculo por programação dinâmica, usado somente para conferir os resultados.
#pragma once

#include <algorithm>

#include "mochila.hpp"

namespace mochila {

// OPT(i, c) = max(OPT(i-1, c), v_i + OPT(i-1, c - w_i)), com uma única linha:
// tempo O(N*W) e memória O(W). Usa somente as caixas a partir de `inicio`.
inline std::int64_t prog_dinamica(const std::vector<Caixa>& caixas, std::int64_t capacidade,
                                  std::size_t inicio = 0) {
    std::vector<std::int64_t> opt(static_cast<std::size_t>(capacidade) + 1, 0);
    for (std::size_t i = inicio; i < caixas.size(); ++i) {
        for (std::int64_t c = capacidade; c >= caixas[i].peso; --c) {
            const auto sem_caixa = static_cast<std::size_t>(c - caixas[i].peso);
            std::int64_t& atual = opt[static_cast<std::size_t>(c)];
            atual = std::max(atual, opt[sem_caixa] + caixas[i].valor);
        }
    }
    return opt.back();
}

}  // namespace mochila
