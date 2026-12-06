#include "limitante.hpp"

#include <algorithm>
#include <numeric>

namespace mochila {

std::vector<std::size_t> ordenar_por_densidade(const std::vector<Caixa>& caixas) {
    std::vector<std::size_t> ordem(caixas.size());
    std::iota(ordem.begin(), ordem.end(), std::size_t{0});
    std::sort(ordem.begin(), ordem.end(), [&](std::size_t a, std::size_t b) {
        // v_a/w_a > v_b/w_b  <=>  v_a*w_b > v_b*w_a (pesos positivos).
        const std::int64_t esq = caixas[a].valor * caixas[b].peso;
        const std::int64_t dir = caixas[b].valor * caixas[a].peso;
        return esq != dir ? esq > dir : a < b;  // desempate determinístico
    });
    return ordem;
}

LimitanteFracionario::LimitanteFracionario(const std::vector<Caixa>& ordenadas)
    : caixas_(ordenadas), soma_peso_{0}, soma_valor_{0} {
    for (const Caixa& c : ordenadas) {
        soma_peso_.push_back(soma_peso_.back() + c.peso);
        soma_valor_.push_back(soma_valor_.back() + c.valor);
    }
}

std::int64_t LimitanteFracionario::calcular(std::size_t i, std::int64_t residual) const {
    // Todas as caixas restantes cabem. Testar por subtração evita o overflow
    // de soma_peso_[i] + residual quando W é próximo de 2^63.
    const std::int64_t peso_restante = soma_peso_.back() - soma_peso_[i];
    if (peso_restante <= residual) return soma_valor_.back() - soma_valor_[i];

    // k = caixa crítica: a primeira, a partir de i, que não cabe inteira.
    // Pesos positivos tornam soma_peso_ crescente, logo a busca binária é válida.
    const auto inicio = soma_peso_.begin() + static_cast<std::ptrdiff_t>(i);
    const auto depois = std::upper_bound(inicio, soma_peso_.end(), soma_peso_[i] + residual);
    const std::size_t k = static_cast<std::size_t>(depois - soma_peso_.begin()) - 1;

    // Como sobra < w_k, o produto cabe em 64 bits; a divisão inteira calcula o
    // piso exato, e arredondar para baixo é seguro porque todo valor é inteiro.
    const std::int64_t sobra = residual - (soma_peso_[k] - soma_peso_[i]);
    return soma_valor_[k] - soma_valor_[i] + sobra * caixas_[k].valor / caixas_[k].peso;
}

}  // namespace mochila
