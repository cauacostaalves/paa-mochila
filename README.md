# Mochila 0/1: Backtracking × Branch-and-Bound

Trabalho de Projeto e Análise de Algoritmos (PUC Minas, 2026/2), Prof. Silvio Jamil F. Guimarães.

**Grupo:** Iasmin Oliveira, Caua Costa, Felipe Unsonst, Davi Bernardes, Felipe Quites, Arthur Camargo e Daniel Matos.

Um caminhão com capacidade `W` deve transportar o subconjunto de `N` caixas, cada
uma com peso `w_i` e frete `v_i`, que maximiza o frete total. Duas abordagens
exatas resolvem a mesma instância:

1. **Backtracking** (`src/backtracking.cpp`): busca em profundidade que descarta
   apenas os ramos que excedem `W` (poda de viabilidade).
2. **Branch-and-Bound** (`src/branch_and_bound.cpp`): busca *best-first* com
   incumbente inicial guloso e poda pelo limitante superior da relaxação
   fracionária (`src/limitante.cpp`).

O código usa C++17 e somente a biblioteca padrão. Toda a aritmética é inteira.

## Compilação e uso

Requer `g++` com suporte a C++17 e `make` (`mingw32-make` no Windows com MinGW).

```sh
make                                    # compila tudo
./mochila ambos instancias/exemplo.txt  # executa os dois algoritmos
./mochila bb entrada.txt --limite 10    # só o Branch-and-Bound, com limite de 10 s
make test                               # executa os testes
make experimentos-completos             # refaz os experimentos (demorado)
```

O primeiro argumento é `bt`, `bb` ou `ambos`. Sem arquivo, a instância é lida da
entrada padrão. O limite de tempo padrão é de 60 s por algoritmo. Se `status`
não for `otimo`, a solução exibida é viável, mas não há garantia de otimalidade.

### Formato da entrada

```
N W
w_1 v_1
...
w_N v_N
```

Restrições: `N >= 1`, `W >= 0` e `1 <= w_i, v_i <= 2^31 - 1`. Entradas inválidas
são rejeitadas com uma mensagem de erro.

## Testes

`tests/testes.cpp` compara os dois algoritmos com força bruta e programação
dinâmica. Também confere o vetor `x` devolvido, a admissibilidade do limitante, o
tamanho da árvore completa, os casos extremos, os limites de execução e a leitura
da entrada.

## Experimentos

`experimentos/benchmark.cpp` grava em `resultados/` os dados brutos de cada
experimento e as medianas por configuração (`resumo.csv`). As instâncias são
geradas com sementes fixas de 1 a 10, e todo valor declarado ótimo é conferido por
programação dinâmica. Os tempos variam com a máquina. As contagens de nós das
execuções concluídas são determinísticas.

## Relatório

`relatorio/` contém `main.tex` e `refs.bib`. Para compilar, coloque-os junto dos
arquivos do template da JBCS (`sbc2023.cls`, `apalike-sol.bst` e demais arquivos
de estilo e fonte) e use XeLaTeX ou LuaLaTeX.

## Estrutura

| Pasta           | Conteúdo                                          |
|-----------------|---------------------------------------------------|
| `include/`      | Interfaces                                        |
| `src/`          | Algoritmos, limitante, leitura e programa principal |
| `tests/`        | Testes automatizados                              |
| `experimentos/` | Gerador de instâncias, oráculo e benchmark        |
| `instancias/`   | Instância de exemplo                              |
| `resultados/`   | Resultados usados no relatório                    |
| `relatorio/`    | Fontes em LaTeX do relatório, no modelo da JBCS   |
