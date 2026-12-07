// Uso: mochila <bt|bb|ambos> [arquivo] [--limite segundos]
// Sem arquivo, a instância é lida da entrada padrão.
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

#include "backtracking.hpp"
#include "branch_and_bound.hpp"

namespace {

using namespace mochila;

void imprimir(const std::string& nome, const Resultado& r) {
    std::cout << "== " << nome << " ==\n"
              << "status: " << para_texto(r.status) << '\n'
              << "valor: " << r.valor << '\n'
              << "peso: " << r.peso << '\n'
              << "caixas:";
    for (std::size_t i = 0; i < r.x.size(); ++i) {
        if (r.x[i]) std::cout << ' ' << i + 1;
    }
    std::cout << "\nx:";
    for (const bool xi : r.x) std::cout << ' ' << (xi ? 1 : 0);
    std::cout << "\nnos: " << r.nos
              << "\npodas por viabilidade: " << r.podas_viabilidade
              << "\npodas por limitante: " << r.podas_limitante
              << "\npico da fronteira: " << r.pico_fronteira
              << "\ntempo (ms): " << std::fixed << std::setprecision(3) << r.milissegundos
              << "\n\n";
}

void executar(int argc, char** argv) {
    std::string modo;
    std::string arquivo;
    Limites limites;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--limite") {
            if (++i == argc) throw std::invalid_argument("--limite exige um valor em segundos");
            limites.segundos = ler_segundos(argv[i]);
        } else if (modo.empty()) {
            modo = arg;
        } else if (arquivo.empty()) {
            arquivo = arg;
        } else {
            throw std::invalid_argument("argumento inesperado: " + arg);
        }
    }
    if (modo != "bt" && modo != "bb" && modo != "ambos") {
        throw std::invalid_argument("uso: mochila <bt|bb|ambos> [arquivo] [--limite segundos]");
    }

    Instancia instancia;
    if (arquivo.empty()) {
        instancia = ler_instancia(std::cin);
    } else {
        std::ifstream entrada(arquivo);
        if (!entrada) throw std::runtime_error("não foi possível abrir " + arquivo);
        instancia = ler_instancia(entrada);
    }

    if (modo != "bb") imprimir("Backtracking", resolver_backtracking(instancia, limites));
    if (modo != "bt") imprimir("Branch-and-Bound", resolver_branch_and_bound(instancia, limites));
}

}  // namespace

int main(int argc, char** argv) {
    try {
        executar(argc, argv);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << '\n';
        return 1;
    }
}
