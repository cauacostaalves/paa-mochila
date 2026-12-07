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
        buscar();
        resultado_.milissegundos = cronometro_.milissegundos();
        return resultado_;
    }

private:
    // Máscara que define de quantos em quantos nós o relógio é consultado.
    static constexpr std::uint64_t kMascaraRelogio = (1ULL << 20) - 1;

    // Busca em profundidade iterativa (sem recursão, para não estourar a pilha
    // de chamadas com N grande). O próprio vetor atual_ funciona como a pilha
    // explícita de profundidade N: atual_[j] == true indica que, no nível j, o
    // ramo x_j = 1 está em andamento e o ramo x_j = 0 ainda precisa ser
    // explorado; atual_[j] == false indica que o nível j já está no ramo
    // x_j = 0 (o último). A ordem de visita e as contagens são idênticas às
    // da versão recursiva: primeiro x_i = 1, depois x_i = 0.
    // Invariante: as caixas 0..i-1 já foram decididas e peso <= W.
    void buscar() {
        std::size_t i = 0;
        std::int64_t peso = 0;
        std::int64_t valor = 0;
        while (true) {
            // Visita do nó no nível i.
            ++resultado_.nos;
            if ((resultado_.nos & kMascaraRelogio) == 0 && cronometro_.estourou()) {
                resultado_.status = Status::LimiteTempo;
                return;
            }

            if (i < n_) {
                const Caixa& caixa = instancia_.caixas[i];
                if (caixa.peso <= instancia_.capacidade - peso) {  // ramo x_i = 1
                    atual_[i] = true;
                    peso += caixa.peso;
                    valor += caixa.valor;
                } else {
                    ++resultado_.podas_viabilidade;  // segue direto para x_i = 0
                }
                ++i;
                continue;
            }

            // Folha: todas as caixas decididas.
            if (valor > resultado_.valor) {
                resultado_.valor = valor;
                resultado_.peso = peso;
                resultado_.x = atual_;
            }

            // Backtrack: sobe até o nível mais profundo cujo ramo x_j = 1 está
            // em andamento, desfaz essa decisão e desce pelo ramo x_j = 0.
            while (i > 0 && !atual_[i - 1]) --i;
            if (i == 0) return;  // árvore inteira explorada
            --i;
            atual_[i] = false;
            peso -= instancia_.caixas[i].peso;
            valor -= instancia_.caixas[i].valor;
            ++i;
        }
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
