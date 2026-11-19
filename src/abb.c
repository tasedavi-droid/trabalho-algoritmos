#include <stdlib.h>
#include "abb.h"

void abb_inicializar(ArvoreABB *t) { t->raiz = NULL; t->num_nos = 0; }

void abb_liberar(ArvoreABB *t) {
    NoABB *r = t->raiz;
    while (r) {
        if (r->esq) {
            NoABB *e = r->esq;
            r->esq = e->dir;
            e->dir = r;
            r = e;
        } else {
            NoABB *d = r->dir;
            free(r);
            r = d;
        }
    }
    abb_inicializar(t);
}

int abb_inserir(ArvoreABB *t, int chave) {
    NoABB *pai = NULL, *atual = t->raiz, *n;
    while (atual) {
        pai = atual;
        if (chave == atual->chave) return 1;
        atual = (chave < atual->chave) ? atual->esq : atual->dir;
    }
    n = (NoABB *)malloc(sizeof(NoABB));
    if (!n) return 2;
    n->chave = chave;
    n->esq = n->dir = NULL;
    n->pai = pai;
    if (!pai)                    t->raiz = n;
    else if (chave < pai->chave) pai->esq = n;
    else                         pai->dir = n;
    t->num_nos++;
    return 0;
}

NoABB *abb_buscar(const ArvoreABB *t, int chave) {
    NoABB *n = t->raiz;
    while (n && n->chave != chave)
        n = (chave < n->chave) ? n->esq : n->dir;
    return n;
}

static void transplantar(ArvoreABB *t, NoABB *u, NoABB *v) {
    if (!u->pai)               t->raiz = v;
    else if (u == u->pai->esq) u->pai->esq = v;
    else                       u->pai->dir = v;
    if (v) v->pai = u->pai;
}

int abb_remover(ArvoreABB *t, int chave) {
    NoABB *z = abb_buscar(t, chave);
    if (!z) return 1;
    if (!z->esq)      transplantar(t, z, z->dir);
    else if (!z->dir) transplantar(t, z, z->esq);
    else {
        NoABB *y = z->dir;
        while (y->esq) y = y->esq;
        if (y->pai != z) {
            transplantar(t, y, y->dir);
            y->dir = z->dir;
            y->dir->pai = y;
        }
        transplantar(t, z, y);
        y->esq = z->esq;
        y->esq->pai = y;
    }
    free(z);
    t->num_nos--;
    return 0;
}

int abb_altura(const ArvoreABB *t) {
    NoABB **fila;
    size_t ini = 0, fim = 0;
    int altura = 0;
    if (!t->raiz) return 0;
    fila = (NoABB **)malloc(t->num_nos * sizeof(NoABB *));
    if (!fila) return -1;
    fila[fim++] = t->raiz;
    while (ini < fim) {
        size_t nivel_fim = fim;
        altura++;
        while (ini < nivel_fim) {
            NoABB *n = fila[ini++];
            if (n->esq) fila[fim++] = n->esq;
            if (n->dir) fila[fim++] = n->dir;
        }
    }
    free(fila);
    return altura;
}
