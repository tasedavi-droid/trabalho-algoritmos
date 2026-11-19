CC       = gcc
CFLAGS   = -std=c11 -O2 -Wall -Wextra -pedantic
CPPFLAGS = -Iinclude

NUCLEO = src/rubronegra.c src/persistencia.c
HDRS   = $(wildcard include/*.h)

ifeq ($(OS),Windows_NT)
  EXE = .exe
endif

all: bin/arvore$(EXE) bin/testes$(EXE) bin/experimentos$(EXE)

bin:
	mkdir -p bin

bin/arvore$(EXE): src/main.c src/menu.c $(NUCLEO) $(HDRS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ src/main.c src/menu.c $(NUCLEO)

bin/testes$(EXE): tests/testes.c $(NUCLEO) src/abb.c $(HDRS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/testes.c $(NUCLEO) src/abb.c

bin/experimentos$(EXE): experimentos/experimentos.c $(NUCLEO) src/abb.c src/cronometro.c $(HDRS) | bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ experimentos/experimentos.c $(NUCLEO) src/abb.c src/cronometro.c -lm

run: bin/arvore$(EXE)
	./bin/arvore$(EXE)

test: bin/testes$(EXE)
	./bin/testes$(EXE)

experimento: bin/experimentos$(EXE)
	mkdir -p resultados
	./bin/experimentos$(EXE)

clean:
	rm -rf bin teste_tmp.bin

.PHONY: all run test experimento clean
