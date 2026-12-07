CXX      := g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow
CPPFLAGS += -Iinclude

NUCLEO     := src/mochila.cpp src/limitante.cpp src/backtracking.cpp src/branch_and_bound.cpp
CABECALHOS := $(wildcard include/*.hpp) $(wildcard experimentos/*.hpp)

# No Windows, evita carregar uma libstdc++ de outra versão encontrada no PATH.
ifeq ($(OS),Windows_NT)
LDFLAGS += -static
endif

.PHONY: all test experimentos-completos clean

all: mochila testes benchmark

mochila: src/main.cpp $(NUCLEO) $(CABECALHOS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/main.cpp $(NUCLEO) $(LDFLAGS) -o $@

testes: tests/testes.cpp $(NUCLEO) $(CABECALHOS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/testes.cpp $(NUCLEO) $(LDFLAGS) -o $@

benchmark: experimentos/benchmark.cpp $(NUCLEO) $(CABECALHOS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) experimentos/benchmark.cpp $(NUCLEO) $(LDFLAGS) -o $@

test: testes
	./testes

experimentos-completos: benchmark
	./benchmark resultados

clean:
ifeq ($(OS),Windows_NT)
	-del /Q mochila.exe testes.exe benchmark.exe 2>nul
else
	rm -f mochila testes benchmark
endif
