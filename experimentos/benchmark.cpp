// Executa os experimentos do relatório. Uso: benchmark <diretório de saída>
//
// Gera um CSV por experimento, com uma linha por execução (dados brutos), e
// resumo.csv, com as medianas por configuração. Todo valor declarado ótimo é
// conferido com o oráculo de programação dinâmica.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "backtracking.hpp"
#include "branch_and_bound.hpp"
#include "gerador.hpp"
#include "oraculo.hpp"

namespace {

using namespace mochila;

constexpr std::uint64_t kSementes = 10;
constexpr Classe kClasses[] = {Classe::NaoCorrelacionada, Classe::FracamenteCorrelacionada,
                               Classe::FortementeCorrelacionada};

using Algoritmo = Resultado (*)(const Instancia&, const Limites&);

template <typename T>
double mediana(std::vector<T> dados) {
    std::sort(dados.begin(), dados.end());
    const std::size_t meio = dados.size() / 2;
    const double superior = static_cast<double>(dados[meio]);
    if (dados.size() % 2 == 1) return superior;
    return (static_cast<double>(dados[meio - 1]) + superior) / 2.0;
}

// Execuções curtas são repetidas 5 vezes para reduzir o ruído do relógio.
Resultado medir(Algoritmo algoritmo, const Instancia& instancia) {
    Resultado r = algoritmo(instancia, Limites{});
    if (r.milissegundos < 100.0) {
        std::vector<double> tempos{r.milissegundos};
        while (tempos.size() < 5) {
            tempos.push_back(algoritmo(instancia, Limites{}).milissegundos);
        }
        r.milissegundos = mediana(tempos);
    }
    return r;
}

std::ofstream abrir(const std::string& caminho) {
    std::ofstream saida(caminho);
    if (!saida) throw std::runtime_error("não foi possível criar " + caminho);
    saida << std::setprecision(10);
    return saida;
}

class Experimentos {
public:
    explicit Experimentos(const std::string& diretorio)
        : diretorio_(diretorio), resumo_(abrir(diretorio + "/resumo.csv")) {
        resumo_ << "experimento,algoritmo,classe,n,percentual,resolvidas,total,"
                   "mediana_ms,max_ms,mediana_nos,max_pico_fronteira\n";
    }

    // 1: os dois algoritmos nas mesmas instâncias pequenas (W = 50%).
    void comparacao() {
        std::ofstream bruto = iniciar("comparacao");
        for (const Classe classe : kClasses) {
            for (const std::size_t n : {10U, 14U, 18U, 22U, 26U, 30U}) {
                configurar(bruto, "comparacao", "bt", resolver_backtracking, classe, n, 50);
                configurar(bruto, "comparacao", "bb", resolver_branch_and_bound, classe, n, 50);
            }
        }
    }

    // 2: efeito de W sobre a poda de viabilidade (N = 24, não correlacionada).
    void capacidade() {
        std::ofstream bruto = iniciar("capacidade");
        for (const int p : {10, 25, 50, 75, 90, 100}) {
            const Classe classe = Classe::NaoCorrelacionada;
            configurar(bruto, "capacidade", "bt", resolver_backtracking, classe, 24, p);
            configurar(bruto, "capacidade", "bb", resolver_branch_and_bound, classe, 24, p);
        }
    }

    // 3: até onde o Branch-and-Bound escala em cada classe (W = 50%).
    void escalabilidade() {
        std::ofstream bruto = iniciar("escalabilidade");
        for (const Classe classe : kClasses) {
            for (const std::size_t n : {50U, 100U, 200U, 500U, 1000U, 2000U}) {
                configurar(bruto, "escalabilidade", "bb", resolver_branch_and_bound, classe, n, 50);
            }
        }
    }

private:
    std::ofstream iniciar(const std::string& experimento) const {
        std::ofstream bruto = abrir(diretorio_ + "/" + experimento + ".csv");
        bruto << "algoritmo,classe,n,percentual,semente,status,valor,otimo,ms,nos,"
                 "podas_viabilidade,podas_limitante,pico_fronteira\n";
        return bruto;
    }

    void configurar(std::ofstream& bruto, const std::string& experimento,
                    const std::string& nome, Algoritmo algoritmo, Classe classe, std::size_t n,
                    int percentual) {
        std::vector<double> tempos;
        std::vector<std::uint64_t> nos;
        std::size_t pico = 0;
        std::size_t resolvidas = 0;

        for (std::uint64_t semente = 1; semente <= kSementes; ++semente) {
            const Instancia in = gerar(classe, n, percentual, semente);
            const Resultado r = medir(algoritmo, in);
            const std::int64_t otimo = prog_dinamica(in.caixas, in.capacidade);
            const bool provou = r.status == Status::Otimo;
            if (r.valor > otimo || (provou && r.valor != otimo)) {
                throw std::logic_error("resultado divergente do oráculo: " + nome);
            }
            resolvidas += provou ? 1 : 0;
            tempos.push_back(r.milissegundos);
            nos.push_back(r.nos);
            pico = std::max(pico, r.pico_fronteira);
            bruto << nome << ',' << para_texto(classe) << ',' << n << ',' << percentual << ','
                  << semente << ',' << para_texto(r.status) << ',' << r.valor << ',' << otimo
                  << ',' << r.milissegundos << ',' << r.nos << ',' << r.podas_viabilidade << ','
                  << r.podas_limitante << ',' << r.pico_fronteira << '\n';
        }

        resumo_ << experimento << ',' << nome << ',' << para_texto(classe) << ',' << n << ','
                << percentual << ',' << resolvidas << ',' << kSementes << ',' << mediana(tempos)
                << ',' << *std::max_element(tempos.begin(), tempos.end()) << ',' << mediana(nos)
                << ',' << pico << std::endl;
        std::cout << experimento << ' ' << nome << ' ' << para_texto(classe) << " n=" << n
                  << " W=" << percentual << "% resolvidas=" << resolvidas << '/' << kSementes
                  << " mediana=" << mediana(tempos) << "ms" << std::endl;
    }

    std::string diretorio_;
    std::ofstream resumo_;
};

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "uso: benchmark <diretório de saída>\n";
        return 1;
    }
    try {
        std::filesystem::create_directories(argv[1]);
        Experimentos experimentos(argv[1]);
        experimentos.comparacao();
        experimentos.capacidade();
        experimentos.escalabilidade();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "erro: " << e.what() << '\n';
        return 1;
    }
}
