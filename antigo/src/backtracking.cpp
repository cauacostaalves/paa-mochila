#include "backtracking.hpp"

namespace mochila {
namespace {

class Backtracking {
public:
    Backtracking(const Instancia& instancia, const Limites& limites)
        : instancia_(instancia),
          n_(instancia.caixas.size()),
          cronometro_(limites.segundos),
          atual_(n_, false) {
        resultado_.x.assign(n_, false);  // incumbente inicial: nenhuma caixa
    }

    Resultado executar() {
        visitar(0, 0, 0);
        resultado_.milissegundos = cronometro_.milissegundos();
        return resultado_;
    }

private:
    // Máscara que define de quantos em quantos nós o relógio é consultado.
    static constexpr std::uint64_t kMascaraRelogio = (1ULL << 20) - 1;

    // As caixas 0..i-1 já foram decididas, com o peso e o valor informados.
    // Invariante: peso <= W.
    void visitar(std::size_t i, std::int64_t peso, std::int64_t valor) {
        ++resultado_.nos;
        if ((resultado_.nos & kMascaraRelogio) == 0 && cronometro_.estourou()) {
            resultado_.status = Status::LimiteTempo;
        }
        if (resultado_.status != Status::Otimo) return;

        if (i == n_) {
            if (valor > resultado_.valor) {
                resultado_.valor = valor;
                resultado_.peso = peso;
                resultado_.x = atual_;
            }
            return;
        }

        const Caixa& caixa = instancia_.caixas[i];
        if (caixa.peso <= instancia_.capacidade - peso) {  // ramo x_i = 1
            atual_[i] = true;
            visitar(i + 1, peso + caixa.peso, valor + caixa.valor);
            atual_[i] = false;  // desfaz a decisão (backtrack)
            if (resultado_.status != Status::Otimo) return;
        } else {
            ++resultado_.podas_viabilidade;
        }
        visitar(i + 1, peso, valor);  // ramo x_i = 0: sempre viável
    }

    const Instancia& instancia_;
    std::size_t n_;
    Cronometro cronometro_;
    std::vector<bool> atual_;
    Resultado resultado_;
};

}  // namespace

Resultado resolver_backtracking(const Instancia& instancia, const Limites& limites) {
    validar(instancia);
    return Backtracking(instancia, limites).executar();
}

}  // namespace mochila
