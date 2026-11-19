#ifndef ABB_H
#define ABB_H

#include <stddef.h>

typedef struct NoABB {
    int chave;
    struct NoABB *esq;
    struct NoABB *dir;
    struct NoABB *pai;
} NoABB;

typedef struct ArvoreABB {
    NoABB *raiz;
    size_t num_nos;
} ArvoreABB;

void   abb_inicializar(ArvoreABB *t);
void   abb_liberar(ArvoreABB *t);
int    abb_inserir(ArvoreABB *t, int chave);
NoABB *abb_buscar(const ArvoreABB *t, int chave);
int    abb_remover(ArvoreABB *t, int chave);
int    abb_altura(const ArvoreABB *t);

#endif
