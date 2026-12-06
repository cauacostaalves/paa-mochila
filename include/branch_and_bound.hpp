// Abordagem 2: Branch-and-Bound best-first com limitante fracionário.
#pragma once

#include "mochila.hpp"

namespace mochila {

Resultado resolver_branch_and_bound(const Instancia& instancia, const Limites& limites = {});

}  // namespace mochila
