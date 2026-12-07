// Tipos compartilhados pelos dois algoritmos exatos da Mochila 0/1.
#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace mochila {

struct Caixa {
    std::int64_t peso;   // w_i, em kg
    std::int64_t valor;  // v_i, em reais
};

struct Instancia {
    std::int64_t capacidade = 0;  // W, em kg
    std::vector<Caixa> caixas;    // caixas[i] corresponde à caixa i + 1 do enunciado
};

// Pesos e valores limitados a 2^31 - 1: produtos w*v cabem em 64 bits, o que
// permite comparar densidades e calcular o limitante sem ponto flutuante.
inline constexpr std::int64_t kMaxPesoValor = 2147483647;

// Lança std::invalid_argument se a instância violar o enunciado.
void validar(const Instancia& instancia);

// Formato: "N W" seguido de N pares "w_i v_i". Lança uma exceção se inválido.
Instancia ler_instancia(std::istream& entrada);

struct Limites {
    double segundos = 60.0;
    // Nós armazenados pelo Branch-and-Bound (o Backtracking só usa O(N) memória).
    std::size_t nos_armazenados = 20'000'000;
};

// Converte o valor de --limite em segundos. Aceita apenas um número finito e
// positivo, sem caracteres sobrando; caso contrário lança std::invalid_argument.
double ler_segundos(const std::string& texto);

enum class Status { Otimo, LimiteTempo, LimiteMemoria };
std::string para_texto(Status status);

struct Resultado {
    Status status = Status::Otimo;  // só Status::Otimo garante otimalidade
    std::int64_t valor = 0;
    std::int64_t peso = 0;
    std::vector<bool> x;  // vetor de decisão, na ordem original das caixas

    std::uint64_t nos = 0;                // nós viáveis gerados (inclui a raiz)
    std::uint64_t podas_viabilidade = 0;  // filhos descartados por exceder W
    std::uint64_t podas_limitante = 0;    // nós descartados por UB <= incumbente
    std::size_t pico_fronteira = 0;       // máx. de nós abertos na fila (só B&B)
    double milissegundos = 0.0;
};

// Cronômetro com prazo, consultado periodicamente pelos algoritmos.
class Cronometro {
public:
    explicit Cronometro(double limite_segundos);
    bool estourou() const;
    double milissegundos() const;

private:
    using Relogio = std::chrono::steady_clock;
    Relogio::time_point inicio_;
    double limite_segundos_;
};

}  // namespace mochila
