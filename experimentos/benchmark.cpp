// Executa os experimentos do relatório. Uso: benchmark <diretório de saída>
//
// Gera um CSV por experimento, com uma linha por execução (dados brutos), e
// resumo.csv, com as medianas por configuração. Toda execução tem o vetor x
// conferido, e todo valor é comparado com o oráculo de programação dinâmica.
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

// Confere o resultado fora da medição de tempo: x tem N posições, é viável e
// reproduz o peso e o valor informados; o valor nunca supera o ótimo e é igual
// a ele quando o status é Otimo.
void conferir(const Instancia& in, const Resultado& r, std::int64_t otimo,
              const std::string& contexto) {
    const auto falhar = [&](const std::string& motivo) {
        throw std::logic_error(contexto + ": " + motivo);
    };
    if (r.x.size() != in.caixas.size()) falhar("x com tamanho diferente de N");
    std::int64_t peso = 0;
    std::int64_t valor = 0;
    for (std::size_t i = 0; i < r.x.size(); ++i) {
        if (r.x[i]) {
            peso += in.caixas[i].peso;
            valor += in.caixas[i].valor;
        }
    }
    if (peso > in.capacidade) falhar("x excede a capacidade");
    if (peso != r.peso) falhar("peso de x diferente do informado");
    if (valor != r.valor) falhar("valor de x diferente do informado");
    if (r.valor > otimo) falhar("valor acima do ótimo da programação dinâmica");
    if (r.status == Status::Otimo && r.valor != otimo) falhar("valor declarado ótimo diverge do oráculo");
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
            conferir(in, r, otimo,
                     experimento + ' ' + nome + ' ' + para_texto(classe) + " n=" +
                         std::to_string(n) + " p=" + std::to_string(percentual) +
                         " s=" + std::to_string(semente));
            const bool provou = r.status == Status::Otimo;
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
