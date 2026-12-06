// Limitante superior pela relaxação fracionária (limitante de Dantzig).
#pragma once

#include "mochila.hpp"

namespace mochila {

// Índices das caixas em ordem não crescente de densidade v_i / w_i.
std::vector<std::size_t> ordenar_por_densidade(const std::vector<Caixa>& caixas);

class LimitanteFracionario {
public:
    // `ordenadas` deve estar em ordem não crescente de densidade e existir
    // enquanto este objeto for usado.
    explicit LimitanteFracionario(const std::vector<Caixa>& ordenadas);

    // Piso do valor ótimo da relaxação fracionária com as caixas i..N-1 e a
    // capacidade residual dada (>= 0). Custo: O(log N).
    std::int64_t calcular(std::size_t i, std::int64_t residual) const;

private:
    const std::vector<Caixa>& caixas_;
    std::vector<std::int64_t> soma_peso_;   // soma_peso_[k]  = w_0 + ... + w_{k-1}
    std::vector<std::int64_t> soma_valor_;  // soma_valor_[k] = v_0 + ... + v_{k-1}
};

}  // namespace mochila
