// Testes de correção: casos conhecidos e comparação com dois oráculos
// independentes (força bruta e programação dinâmica).
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

#include "../experimentos/gerador.hpp"
#include "../experimentos/oraculo.hpp"
#include "backtracking.hpp"
#include "branch_and_bound.hpp"
#include "limitante.hpp"

namespace {

using namespace mochila;

std::uint64_t verificacoes = 0;

void verificar(bool condicao, const std::string& mensagem) {
    ++verificacoes;
    if (!condicao) {
        std::cerr << "FALHOU: " << mensagem << '\n';
        std::exit(1);
    }
}

// Primeiro oráculo: enumera os 2^N subconjuntos. O segundo é prog_dinamica.
std::int64_t forca_bruta(const Instancia& in) {
    std::int64_t melhor = 0;
    for (std::uint32_t mascara = 0; mascara < (1U << in.caixas.size()); ++mascara) {
        std::int64_t peso = 0;
        std::int64_t valor = 0;
        for (std::size_t i = 0; i < in.caixas.size(); ++i) {
            if ((mascara >> i) & 1U) {
                peso += in.caixas[i].peso;
                valor += in.caixas[i].valor;
            }
        }
        if (peso <= in.capacidade) melhor = std::max(melhor, valor);
    }
    return melhor;
}

// Vale para qualquer execução, inclusive interrompida: x tem N posições, é
// viável e reproduz o valor e o peso informados.
void verificar_consistencia(const Instancia& in, const Resultado& r, const std::string& contexto) {
    verificar(r.x.size() == in.caixas.size(), contexto + ": tamanho de x");
    std::int64_t peso = 0;
    std::int64_t valor = 0;
    for (std::size_t i = 0; i < r.x.size(); ++i) {
        if (r.x[i]) {
            peso += in.caixas[i].peso;
            valor += in.caixas[i].valor;
        }
    }
    verificar(peso == r.peso && peso <= in.capacidade, contexto + ": peso de x");
    verificar(valor == r.valor, contexto + ": valor de x");
}

// Execução concluída: status Otimo e valor igual ao ótimo conhecido.
void verificar_otimalidade(const Resultado& r, std::int64_t otimo, const std::string& contexto) {
    verificar(r.status == Status::Otimo, contexto + ": status");
    verificar(r.valor == otimo, contexto + ": valor " + std::to_string(r.valor) +
                                    " != ótimo " + std::to_string(otimo));
}

void verificar_solucao(const Instancia& in, const Resultado& r, std::int64_t otimo,
                       const std::string& contexto) {
    verificar_otimalidade(r, otimo, contexto);
    verificar_consistencia(in, r, contexto);
}

void verificar_ambos(const Instancia& in, std::int64_t otimo, const std::string& contexto) {
    verificar_solucao(in, resolver_backtracking(in), otimo, contexto + " [bt]");
    verificar_solucao(in, resolver_branch_and_bound(in), otimo, contexto + " [bb]");
}

void testar_casos_conhecidos() {
    constexpr std::int64_t kMaxW = std::numeric_limits<std::int64_t>::max();
    constexpr std::int64_t kM = kMaxPesoValor;
    verificar_ambos({50, {{10, 60}, {20, 100}, {30, 120}}}, 220, "guloso por densidade falha");
    verificar_ambos({100, {{1, 2}, {100, 100}}}, 100, "guloso arbitrariamente ruim");
    verificar_ambos({0, {{1, 10}, {2, 20}}}, 0, "capacidade zero");
    verificar_ambos({5, {{6, 10}, {7, 20}}}, 0, "nenhuma caixa cabe");
    verificar_ambos({5, {{5, 7}}}, 7, "caixa única que cabe exatamente");
    verificar_ambos({100, {{1, 1}, {2, 2}, {3, 3}}}, 6, "todas as caixas cabem");
    verificar_ambos({4, {{2, 3}, {2, 3}, {2, 3}}}, 6, "caixas idênticas");
    verificar_ambos({kM, {{kM, kM}, {kM - 1, kM - 1}, {1, 1}}}, kM, "produtos sem overflow");
    verificar_ambos({kMaxW, {{kM, kM}, {1, 1}}}, kM + 1, "capacidade máxima sem overflow");
}

// Com folga de capacidade não há podas: a árvore tem 2^(N+1) - 1 nós.
void testar_arvore_completa() {
    for (std::size_t n = 1; n <= 16; ++n) {
        const Instancia in{static_cast<std::int64_t>(n), std::vector<Caixa>(n, {1, 1})};
        const Resultado r = resolver_backtracking(in);
        verificar(r.nos == (std::uint64_t{1} << (n + 1)) - 1, "árvore completa do backtracking");
        verificar(r.podas_viabilidade == 0, "sem podas com folga de capacidade");
    }
}

constexpr Classe kClasses[] = {Classe::NaoCorrelacionada, Classe::FracamenteCorrelacionada,
                               Classe::FortementeCorrelacionada};

void testar_contra_oraculos() {
    for (const Classe classe : kClasses) {
        for (const int p : {0, 10, 25, 50, 75, 90, 100}) {
            for (std::uint64_t s = 1; s <= 60; ++s) {
                const std::size_t n = 1 + s % 15;
                const Instancia in = gerar(classe, n, p, s);
                const std::int64_t otimo = forca_bruta(in);
                const std::string contexto = para_texto(classe) + " n=" + std::to_string(n) +
                                             " p=" + std::to_string(p) + " s=" + std::to_string(s);
                verificar(prog_dinamica(in.caixas, in.capacidade) == otimo, contexto + ": oráculos");
                verificar_ambos(in, otimo, contexto);
            }
        }
    }
}

void testar_bb_instancias_grandes() {
    for (const Classe classe : {Classe::NaoCorrelacionada, Classe::FracamenteCorrelacionada}) {
        for (const std::size_t n : {std::size_t{50}, std::size_t{100}, std::size_t{200}}) {
            for (std::uint64_t s = 1; s <= 5; ++s) {
                const Instancia in = gerar(classe, n, 50, s);
                verificar_solucao(in, resolver_branch_and_bound(in),
                                  prog_dinamica(in.caixas, in.capacidade),
                                  para_texto(classe) + " grande n=" + std::to_string(n));
            }
        }
    }
}

// Admissibilidade: o limitante nunca subestima o ótimo de um subproblema.
void testar_limitante() {
    for (const Classe classe : kClasses) {
        for (std::uint64_t s = 1; s <= 10; ++s) {
            const Instancia in = gerar(classe, 12, 50, s);
            std::vector<Caixa> ordenadas;
            for (const std::size_t i : ordenar_por_densidade(in.caixas)) {
                ordenadas.push_back(in.caixas[i]);
            }
            const LimitanteFracionario limitante(ordenadas);
            for (std::size_t i = 0; i <= ordenadas.size(); ++i) {
                for (std::int64_t c = 0; c <= in.capacidade; c += 97) {
                    verificar(limitante.calcular(i, c) >= prog_dinamica(ordenadas, c, i),
                              "limitante admissível");
                }
            }
        }
    }
}

// Execuções interrompidas não garantem o ótimo, mas a solução devolvida
// precisa ser viável, coerente e nunca melhor que o ótimo.
void testar_limites() {
    const Instancia dificil = gerar(Classe::FortementeCorrelacionada, 60, 50, 1);
    const std::int64_t otimo = prog_dinamica(dificil.caixas, dificil.capacidade);

    Limites curtos;
    curtos.segundos = 0.05;
    const Resultado bt = resolver_backtracking(dificil, curtos);
    verificar(bt.status == Status::LimiteTempo, "backtracking respeita o limite de tempo");
    verificar_consistencia(dificil, bt, "backtracking interrompido por tempo");
    verificar(bt.valor <= otimo, "backtracking interrompido: valor <= ótimo");

    for (const std::size_t orcamento : {std::size_t{1}, std::size_t{100}, std::size_t{10'000}}) {
        Limites limites;
        limites.nos_armazenados = orcamento;
        const Resultado bb = resolver_branch_and_bound(dificil, limites);
        const std::string contexto =
            "branch-and-bound com " + std::to_string(orcamento) + " nós armazenados";
        verificar(bb.status == Status::LimiteMemoria,
                  contexto + " respeita o limite de nós armazenados");
        verificar_consistencia(dificil, bb, contexto);
        verificar(bb.valor <= otimo, contexto + ": valor <= ótimo");
    }
}

void testar_leitura() {
    std::istringstream valida("2 10\n3 4\n5 6\n");
    const Instancia in = ler_instancia(valida);
    verificar(in.capacidade == 10 && in.caixas.size() == 2 && in.caixas[1].valor == 6,
              "leitura de entrada válida");

    for (const char* texto : {"", "0 10", "2 10\n1 1", "1 -5\n1 1", "1 10\n0 5", "1 10\n5 0",
                              "1 10\n5 x", "1 10\n1 1 9", "1 10\n2147483648 1"}) {
        bool rejeitou = false;
        try {
            std::istringstream entrada(texto);
            ler_instancia(entrada);
        } catch (const std::exception&) {
            rejeitou = true;
        }
        verificar(rejeitou, std::string("entrada inválida aceita: ") + texto);
    }
}

void testar_ler_segundos() {
    verificar(ler_segundos("10") == 10.0, "--limite 10 aceito");
    verificar(ler_segundos("0.5") == 0.5, "--limite 0.5 aceito");
    for (const char* texto : {"10abc", "nan", "inf", "-1", "0", "", " ", "1e999", "abc", "-inf"}) {
        bool rejeitou = false;
        try {
            ler_segundos(texto);
        } catch (const std::invalid_argument&) {
            rejeitou = true;
        }
        verificar(rejeitou, std::string("--limite inválido aceito: \"") + texto + "\"");
    }
}

// Com recursão, N grande estourava a pilha (segmentation fault). A versão
// iterativa precisa terminar por limite de tempo com um x válido.
void testar_backtracking_n_grande() {
    const Instancia in = gerar(Classe::NaoCorrelacionada, 100'000, 50, 1);
    Limites limites;
    limites.segundos = 1.0;
    const Resultado r = resolver_backtracking(in, limites);
    verificar(r.status == Status::LimiteTempo, "bt com N = 100000 termina por limite de tempo");
    verificar(r.x.size() == in.caixas.size(), "bt N grande: tamanho de x");
    std::int64_t peso = 0;
    std::int64_t valor = 0;
    for (std::size_t i = 0; i < r.x.size(); ++i) {
        if (r.x[i]) {
            peso += in.caixas[i].peso;
            valor += in.caixas[i].valor;
        }
    }
    verificar(peso == r.peso && peso <= in.capacidade && valor == r.valor,
              "bt N grande: x viável e coerente com valor e peso");
}

}  // namespace

int main() {
    testar_casos_conhecidos();
    testar_arvore_completa();
    testar_contra_oraculos();
    testar_bb_instancias_grandes();
    testar_limitante();
    testar_limites();
    testar_leitura();
    testar_ler_segundos();
    testar_backtracking_n_grande();
    std::cout << "OK: " << verificacoes << " verificações\n";
    return 0;
}
