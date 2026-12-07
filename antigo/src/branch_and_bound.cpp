#include "branch_and_bound.hpp"

#include <algorithm>
#include <limits>
#include <queue>

#include "limitante.hpp"

namespace mochila {
namespace {

class BranchAndBound {
public:
    BranchAndBound(const Instancia& instancia, const Limites& limites)
        : capacidade_(instancia.capacidade),
          n_(instancia.caixas.size()),
          limites_(limites),
          cronometro_(limites.segundos),
          ordem_(ordenar_por_densidade(instancia.caixas)),
          caixas_(aplicar_ordem(instancia.caixas, ordem_)),
          limitante_(caixas_) {
        resultado_.x.assign(n_, false);
    }

    // limitante_ referencia caixas_: copiar o objeto invalidaria a referência.
    BranchAndBound(const BranchAndBound&) = delete;
    BranchAndBound& operator=(const BranchAndBound&) = delete;

    Resultado executar() {
        construir_incumbente_guloso();
        buscar();
        resultado_.milissegundos = cronometro_.milissegundos();
        return resultado_;
    }

private:
    // Máscara que define de quantas em quantas expansões o relógio é consultado.
    static constexpr std::uint64_t kMascaraRelogio = (1ULL << 12) - 1;
    static constexpr std::size_t kSemPai = std::numeric_limits<std::size_t>::max();

    // Nó da árvore: as caixas 0..nivel-1 (na ordem de densidade) já foram
    // decididas. O vetor x parcial é recuperado subindo pelos pais, o que evita
    // guardar uma cópia de O(N) bits em cada nó.
    struct No {
        std::int64_t peso;
        std::int64_t valor;
        std::size_t pai;
        std::size_t nivel;
        bool incluiu;  // decisão tomada para a caixa nivel-1
    };

    struct Aberto {
        std::int64_t ub;
        std::size_t nivel;
        std::size_t indice;  // posição em nos_

        // std::priority_queue devolve o maior elemento: maior UB primeiro;
        // empates favorecem o nó mais profundo e depois o mais antigo.
        bool operator<(const Aberto& outro) const {
            if (ub != outro.ub) return ub < outro.ub;
            if (nivel != outro.nivel) return nivel < outro.nivel;
            return indice > outro.indice;
        }
    };

    static std::vector<Caixa> aplicar_ordem(const std::vector<Caixa>& caixas,
                                            const std::vector<std::size_t>& ordem) {
        std::vector<Caixa> ordenadas;
        ordenadas.reserve(caixas.size());
        for (const std::size_t i : ordem) ordenadas.push_back(caixas[i]);
        return ordenadas;
    }

    // Percorre as caixas por densidade e embarca toda caixa que ainda couber.
    void construir_incumbente_guloso() {
        for (std::size_t i = 0; i < n_; ++i) {
            if (caixas_[i].peso <= capacidade_ - resultado_.peso) {
                resultado_.peso += caixas_[i].peso;
                resultado_.valor += caixas_[i].valor;
                resultado_.x[ordem_[i]] = true;
            }
        }
    }

    void buscar() {
        avaliar({0, 0, kSemPai, 0, false});
        std::uint64_t expandidos = 0;

        while (!fila_.empty()) {
            const Aberto topo = fila_.top();
            if (topo.ub <= resultado_.valor) {
                // Best-first: nenhum nó aberto tem UB maior que o do topo, logo
                // nenhum pode superar o incumbente, que portanto é ótimo.
                resultado_.podas_limitante += fila_.size();
                return;
            }
            if ((++expandidos & kMascaraRelogio) == 0 && cronometro_.estourou()) {
                resultado_.status = Status::LimiteTempo;
                return;
            }
            if (nos_.size() + 2 > limites_.nos_armazenados) {
                resultado_.status = Status::LimiteMemoria;
                return;
            }
            fila_.pop();
            ramificar(topo.indice);
        }
    }

    void ramificar(std::size_t indice) {
        const No pai = nos_[indice];  // cópia: avaliar() pode realocar nos_
        const Caixa& caixa = caixas_[pai.nivel];

        if (caixa.peso <= capacidade_ - pai.peso) {  // ramo x_i = 1
            avaliar({pai.peso + caixa.peso, pai.valor + caixa.valor, indice, pai.nivel + 1, true});
        } else {
            ++resultado_.podas_viabilidade;
        }
        avaliar({pai.peso, pai.valor, indice, pai.nivel + 1, false});  // ramo x_i = 0
    }

    // Atualiza o incumbente e só enfileira o nó se ele puder superá-lo. Folhas
    // nunca são enfileiradas, pois nelas UB = valor <= incumbente.
    void avaliar(const No& no) {
        ++resultado_.nos;
        // Todo nó é uma solução viável: basta deixar no galpão as caixas restantes.
        if (no.valor > resultado_.valor) atualizar_incumbente(no);

        const std::int64_t ub = no.valor + limitante_.calcular(no.nivel, capacidade_ - no.peso);
        if (ub <= resultado_.valor) {
            ++resultado_.podas_limitante;
            return;
        }
        nos_.push_back(no);
        fila_.push({ub, no.nivel, nos_.size() - 1});
        resultado_.pico_fronteira = std::max(resultado_.pico_fronteira, fila_.size());
    }

    void atualizar_incumbente(const No& no) {
        resultado_.valor = no.valor;
        resultado_.peso = no.peso;
        resultado_.x.assign(n_, false);
        for (No atual = no; atual.pai != kSemPai; atual = nos_[atual.pai]) {
            if (atual.incluiu) resultado_.x[ordem_[atual.nivel - 1]] = true;
        }
    }

    std::int64_t capacidade_;
    std::size_t n_;
    Limites limites_;
    Cronometro cronometro_;
    std::vector<std::size_t> ordem_;  // ordem_[k] = índice original da k-ésima caixa
    std::vector<Caixa> caixas_;       // caixas em ordem de densidade
    LimitanteFracionario limitante_;
    std::vector<No> nos_;
    std::priority_queue<Aberto> fila_;
    Resultado resultado_;
};

}  // namespace

Resultado resolver_branch_and_bound(const Instancia& instancia, const Limites& limites) {
    validar(instancia);
    return BranchAndBound(instancia, limites).executar();
}

}  // namespace mochila
