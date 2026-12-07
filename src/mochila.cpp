#include "mochila.hpp"

#include <cmath>
#include <istream>
#include <stdexcept>

namespace mochila {

void validar(const Instancia& instancia) {
    if (instancia.capacidade < 0) {
        throw std::invalid_argument("a capacidade W deve ser >= 0");
    }
    if (instancia.caixas.empty()) {
        throw std::invalid_argument("deve haver ao menos uma caixa");
    }
    for (const Caixa& c : instancia.caixas) {
        if (c.peso <= 0 || c.valor <= 0) {
            throw std::invalid_argument("pesos e valores devem ser inteiros positivos");
        }
        if (c.peso > kMaxPesoValor || c.valor > kMaxPesoValor) {
            throw std::invalid_argument("pesos e valores devem ser <= 2^31 - 1");
        }
    }
}

Instancia ler_instancia(std::istream& entrada) {
    std::int64_t n = 0;
    Instancia instancia;
    if (!(entrada >> n >> instancia.capacidade) || n <= 0) {
        throw std::runtime_error("cabeçalho inválido: esperado \"N W\" com N > 0");
    }
    for (std::int64_t i = 0; i < n; ++i) {
        Caixa c{};
        if (!(entrada >> c.peso >> c.valor)) {
            throw std::runtime_error("não foi possível ler a caixa " + std::to_string(i + 1));
        }
        instancia.caixas.push_back(c);
    }
    entrada >> std::ws;
    if (!entrada.eof()) {
        throw std::runtime_error("há dados além das N caixas declaradas");
    }
    validar(instancia);
    return instancia;
}

double ler_segundos(const std::string& texto) {
    const std::invalid_argument erro("--limite exige um número de segundos finito e positivo (recebido: \"" +
                                     texto + "\")");
    double segundos = 0.0;
    std::size_t pos = 0;
    try {
        segundos = std::stod(texto, &pos);
    } catch (const std::exception&) {  // invalid_argument ou out_of_range
        throw erro;
    }
    if (pos != texto.size() || !std::isfinite(segundos) || segundos <= 0.0) throw erro;
    return segundos;
}

std::string para_texto(Status status) {
    switch (status) {
        case Status::Otimo: return "otimo";
        case Status::LimiteTempo: return "limite_tempo";
        case Status::LimiteMemoria: return "limite_memoria";
    }
    return "desconhecido";
}

Cronometro::Cronometro(double limite_segundos)
    : inicio_(Relogio::now()), limite_segundos_(limite_segundos) {}

bool Cronometro::estourou() const {
    return milissegundos() >= limite_segundos_ * 1000.0;
}

double Cronometro::milissegundos() const {
    return std::chrono::duration<double, std::milli>(Relogio::now() - inicio_).count();
}

}  // namespace mochila
