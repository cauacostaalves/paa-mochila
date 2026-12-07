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
entrada padrão. `--limite` aceita apenas um número de segundos finito e positivo
(por exemplo, `10` ou `0.5`); valores como `0`, `-1`, `nan`, `inf` ou `10abc` são
rejeitados.

### Limites de execução

- **Tempo (padrão: 60 s por algoritmo).** O limite é aproximado: para não pesar
  na busca, o relógio só é consultado a cada 2²⁰ nós no Backtracking e a cada
  4.096 expansões no Branch-and-Bound. A execução pode, portanto, passar um pouco
  do limite antes de parar com `status: limite_tempo`.
- **Nós armazenados no Branch-and-Bound (padrão: 2×10⁷).** É um orçamento de nós
  guardados ao mesmo tempo; conta nós, não mede a RAM usada. Ao atingi-lo, a
  execução para com `status: limite_nos`. O Backtracking não tem esse limite:
  usa memória O(N) e é iterativo (pilha explícita), então aceita N grande sem
  estourar a pilha de chamadas.

Se `status` não for `otimo`, a solução exibida é viável, mas não há garantia de
otimalidade.

### Exemplo

`instancias/exemplo.txt` tem 3 caixas e `W = 50`. Com `./mochila ambos
instancias/exemplo.txt`, os dois algoritmos devem informar:

```
status: otimo
valor: 220
peso: 50
caixas: 2 3
x: 0 1 1
```

As demais linhas (nós, podas, pico da fronteira e tempo) variam entre os
algoritmos, e o tempo também varia com a máquina.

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
tamanho da árvore completa, os casos extremos, a leitura da entrada e de
`--limite`, e os limites de execução: execuções interrompidas por tempo ou por
nós armazenados precisam devolver um `x` viável, coerente e com valor até o
ótimo. Há ainda um teste do Backtracking com N = 100.000.

## Experimentos

`experimentos/benchmark.cpp` grava em `resultados/` os dados brutos de cada
experimento e as medianas por configuração (`resumo.csv`). As instâncias são
geradas com sementes fixas de 1 a 10. Fora da medição de tempo, o resultado
registrado de cada instância tem o vetor `x` conferido (viável e coerente com o
peso e o valor informados) e o valor comparado com a programação dinâmica: nunca
acima do ótimo, e igual a ele quando o status é `otimo`. As repetições adicionais
servem apenas para a mediana do tempo. Os tempos variam com a máquina. As contagens de nós das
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
