// Abordagem 1: Backtracking (busca em profundidade com poda de viabilidade).
#pragma once

#include "mochila.hpp"

namespace mochila {

Resultado resolver_backtracking(const Instancia& instancia, const Limites& limites = {});

}  // namespace mochila
