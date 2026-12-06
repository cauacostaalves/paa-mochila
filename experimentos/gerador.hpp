// Gerador reprodutível de instâncias (classes clássicas da literatura).
#pragma once

#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>

#include "mochila.hpp"

namespace mochila {

enum class Classe { NaoCorrelacionada, FracamenteCorrelacionada, FortementeCorrelacionada };

inline std::string para_texto(Classe classe) {
    switch (classe) {
        case Classe::NaoCorrelacionada: return "nao";
        case Classe::FracamenteCorrelacionada: return "fraca";
        case Classe::FortementeCorrelacionada: return "forte";
    }
    throw std::invalid_argument("classe desconhecida");
}

// Pesos em [1, R], R = 1000, e W = piso(percentual/100 * soma dos pesos).
// Usa a saída de mt19937_64 diretamente: ao contrário das distribuições da
// biblioteca padrão, ela é idêntica em qualquer compilador.
inline Instancia gerar(Classe classe, std::size_t n, int percentual, std::uint64_t semente) {
    constexpr std::int64_t kR = 1000;
    std::mt19937_64 rng(semente);
    const auto sortear = [&rng](std::int64_t a, std::int64_t b) {
        return a + static_cast<std::int64_t>(rng() % static_cast<std::uint64_t>(b - a + 1));
    };

    Instancia instancia;
    std::int64_t soma = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const std::int64_t w = sortear(1, kR);
        std::int64_t v = 0;
        switch (classe) {
            case Classe::NaoCorrelacionada: v = sortear(1, kR); break;
            case Classe::FracamenteCorrelacionada:
                v = std::max<std::int64_t>(1, sortear(w - kR / 10, w + kR / 10));
                break;
            case Classe::FortementeCorrelacionada: v = w + kR / 10; break;
        }
        instancia.caixas.push_back({w, v});
        soma += w;
    }
    instancia.capacidade = soma * percentual / 100;
    return instancia;
}

}  // namespace mochila
