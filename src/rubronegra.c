#include <stdio.h>
#include <stdlib.h>
#include "rubronegra.h"

static Cor cor_de(const NoFLA *n) { return n ? n->cor : PRETO; }

static NoFLA *novo_no(int chave) {
    NoFLA *n = (NoFLA *)malloc(sizeof(NoFLA));
    if (!n) return NULL;
    n->chave = chave;
    n->cor = VERMELHO;
    n->esq = n->dir = n->pai = NULL;
    return n;
}

void rn_inicializar(ArvoreRN *t) {
    t->raiz = NULL;
    t->num_nos = 0;
    t->rotacoes = 0;
}

static void liberar_rec(NoFLA *n) {
    if (!n) return;
    liberar_rec(n->esq);
    liberar_rec(n->dir);
    free(n);
}

void rn_liberar(ArvoreRN *t) {
    liberar_rec(t->raiz);
    rn_inicializar(t);
}

void rotacao_esquerda(ArvoreRN *t, NoFLA *x) {
    NoFLA *y = x->dir;
    if (!y) return;

    x->dir = y->esq;
    if (y->esq) y->esq->pai = x;

    y->pai = x->pai;
    if (!x->pai)            t->raiz = y;
    else if (x == x->pai->esq) x->pai->esq = y;
    else                       x->pai->dir = y;

    y->esq = x;
    x->pai = y;
    t->rotacoes++;
}

void rotacao_direita(ArvoreRN *t, NoFLA *y) {
    NoFLA *x = y->esq;
    if (!x) return;

    y->esq = x->dir;
    if (x->dir) x->dir->pai = y;

    x->pai = y->pai;
    if (!y->pai)            t->raiz = x;
    else if (y == y->pai->dir) y->pai->dir = x;
    else                       y->pai->esq = x;

    x->dir = y;
    y->pai = x;
    t->rotacoes++;
}

NoFLA *rn_buscar(const ArvoreRN *t, int chave) {
    NoFLA *n = t->raiz;
    while (n && n->chave != chave)
        n = (chave < n->chave) ? n->esq : n->dir;
    return n;
}

NoFLA *rn_minimo(NoFLA *no) {
    if (!no) return NULL;
    while (no->esq) no = no->esq;
    return no;
}

NoFLA *rn_maximo(NoFLA *no) {
    if (!no) return NULL;
    while (no->dir) no = no->dir;
    return no;
}

static void corrigir_insercao(ArvoreRN *t, NoFLA *z) {
    while (z->pai && z->pai->cor == VERMELHO) {
        NoFLA *pai = z->pai;
        NoFLA *avo = pai->pai;

        if (pai == avo->esq) {
            NoFLA *tio = avo->dir;
            if (cor_de(tio) == VERMELHO) {
                pai->cor = PRETO;
                tio->cor = PRETO;
                avo->cor = VERMELHO;
                z = avo;
            } else {
                if (z == pai->dir) {
                    z = pai;
                    rotacao_esquerda(t, z);
                    pai = z->pai;
                }
                pai->cor = PRETO;
                avo->cor = VERMELHO;
                rotacao_direita(t, avo);
            }
        } else {
            NoFLA *tio = avo->esq;
            if (cor_de(tio) == VERMELHO) {
                pai->cor = PRETO;
                tio->cor = PRETO;
                avo->cor = VERMELHO;
                z = avo;
            } else {
                if (z == pai->esq) {
                    z = pai;
                    rotacao_direita(t, z);
                    pai = z->pai;
                }
                pai->cor = PRETO;
                avo->cor = VERMELHO;
                rotacao_esquerda(t, avo);
            }
        }
    }
    t->raiz->cor = PRETO;
}

int rn_inserir(ArvoreRN *t, int chave) {
    NoFLA *pai = NULL, *atual = t->raiz, *z;

    if (chave == RN_MARCADOR_NULL) return RN_INVALIDA;

    while (atual) {
        pai = atual;
        if (chave == atual->chave) return RN_DUPLICADA;
        atual = (chave < atual->chave) ? atual->esq : atual->dir;
    }

    z = novo_no(chave);
    if (!z) return RN_SEM_MEMORIA;
    z->pai = pai;
    if (!pai)                  t->raiz = z;
    else if (chave < pai->chave) pai->esq = z;
    else                         pai->dir = z;

    t->num_nos++;
    corrigir_insercao(t, z);
    return RN_OK;
}

static void transplantar(ArvoreRN *t, NoFLA *u, NoFLA *v) {
    if (!u->pai)               t->raiz = v;
    else if (u == u->pai->esq) u->pai->esq = v;
    else                       u->pai->dir = v;
    if (v) v->pai = u->pai;
}

static void corrigir_remocao(ArvoreRN *t, NoFLA *x, NoFLA *pai) {
    while (x != t->raiz && cor_de(x) == PRETO) {
        if (x == pai->esq) {
            NoFLA *w = pai->dir;
            if (cor_de(w) == VERMELHO) {
                w->cor = PRETO;
                pai->cor = VERMELHO;
                rotacao_esquerda(t, pai);
                w = pai->dir;
            }
            if (cor_de(w->esq) == PRETO && cor_de(w->dir) == PRETO) {
                w->cor = VERMELHO;
                x = pai;
                pai = x->pai;
            } else {
                if (cor_de(w->dir) == PRETO) {
                    w->esq->cor = PRETO;
                    w->cor = VERMELHO;
                    rotacao_direita(t, w);
                    w = pai->dir;
                }
                w->cor = pai->cor;
                pai->cor = PRETO;
                if (w->dir) w->dir->cor = PRETO;
                rotacao_esquerda(t, pai);
                x = t->raiz;
                pai = NULL;
            }
        } else {
            NoFLA *w = pai->esq;
            if (cor_de(w) == VERMELHO) {
                w->cor = PRETO;
                pai->cor = VERMELHO;
                rotacao_direita(t, pai);
                w = pai->esq;
            }
            if (cor_de(w->esq) == PRETO && cor_de(w->dir) == PRETO) {
                w->cor = VERMELHO;
                x = pai;
                pai = x->pai;
            } else {
                if (cor_de(w->esq) == PRETO) {
                    w->dir->cor = PRETO;
                    w->cor = VERMELHO;
                    rotacao_esquerda(t, w);
                    w = pai->esq;
                }
                w->cor = pai->cor;
                pai->cor = PRETO;
                if (w->esq) w->esq->cor = PRETO;
                rotacao_direita(t, pai);
                x = t->raiz;
                pai = NULL;
            }
        }
    }
    if (x) x->cor = PRETO;
}

int rn_remover(ArvoreRN *t, int chave) {
    NoFLA *z = rn_buscar(t, chave);
    NoFLA *y, *x, *x_pai;
    Cor cor_original;

    if (!z) return RN_NAO_ENCONTRADA;

    y = z;
    cor_original = y->cor;

    if (!z->esq) {
        x = z->dir;
        x_pai = z->pai;
        transplantar(t, z, z->dir);
    } else if (!z->dir) {
        x = z->esq;
        x_pai = z->pai;
        transplantar(t, z, z->esq);
    } else {
        y = rn_minimo(z->dir);
        cor_original = y->cor;
        x = y->dir;
        if (y->pai == z) {
            x_pai = y;
        } else {
            x_pai = y->pai;
            transplantar(t, y, y->dir);
            y->dir = z->dir;
            y->dir->pai = y;
        }
        transplantar(t, z, y);
        y->esq = z->esq;
        y->esq->pai = y;
        y->cor = z->cor;
    }

    free(z);
    t->num_nos--;

    if (cor_original == PRETO)
        corrigir_remocao(t, x, x_pai);
    return RN_OK;
}

static void em_ordem_rec(const NoFLA *n, int *primeiro) {
    if (!n) return;
    em_ordem_rec(n->esq, primeiro);
    printf(*primeiro ? "%d" : " %d", n->chave);
    *primeiro = 0;
    em_ordem_rec(n->dir, primeiro);
}

void rn_imprimir_em_ordem(const ArvoreRN *t) {
    int primeiro = 1;
    if (!t->raiz) { printf("(arvore vazia)\n"); return; }
    em_ordem_rec(t->raiz, &primeiro);
    printf("\n");
}

static void indentada_rec(const NoFLA *n, int nivel, char lado) {
    int i;
    for (i = 0; i < nivel; i++) printf("    ");
    if (nivel > 0) printf("(%c) ", lado);
    if (!n) { printf("NIL\n"); return; }
    printf("%d[%c]\n", n->chave, n->cor == PRETO ? 'P' : 'V');
    if (n->esq || n->dir) {
        indentada_rec(n->esq, nivel + 1, 'E');
        indentada_rec(n->dir, nivel + 1, 'D');
    }
}

void rn_imprimir_indentada(const ArvoreRN *t) {
    if (!t->raiz) { printf("(arvore vazia)\n"); return; }
    printf("Legenda: [P] = preto, [V] = vermelho, (E)/(D) = filho esquerdo/direito\n");
    indentada_rec(t->raiz, 0, ' ');
}

static void em_ordem_vetor_rec(const NoFLA *n, int *v, size_t cap, size_t *k) {
    if (!n || *k >= cap) return;
    em_ordem_vetor_rec(n->esq, v, cap, k);
    if (*k < cap) v[(*k)++] = n->chave;
    em_ordem_vetor_rec(n->dir, v, cap, k);
}

size_t rn_em_ordem_vetor(const ArvoreRN *t, int *v, size_t cap) {
    size_t k = 0;
    em_ordem_vetor_rec(t->raiz, v, cap, &k);
    return k;
}

static void pre_ordem_vetor_rec(const NoFLA *n, int *c, int *cores, size_t cap, size_t *k) {
    if (!n || *k >= cap) return;
    c[*k] = n->chave;
    cores[*k] = (int)n->cor;
    (*k)++;
    pre_ordem_vetor_rec(n->esq, c, cores, cap, k);
    pre_ordem_vetor_rec(n->dir, c, cores, cap, k);
}

size_t rn_pre_ordem_vetor(const ArvoreRN *t, int *chaves, int *cores, size_t cap) {
    size_t k = 0;
    pre_ordem_vetor_rec(t->raiz, chaves, cores, cap, &k);
    return k;
}

static int altura_rec(const NoFLA *n) {
    int he, hd;
    if (!n) return 0;
    he = altura_rec(n->esq);
    hd = altura_rec(n->dir);
    return 1 + (he > hd ? he : hd);
}

int rn_altura(const ArvoreRN *t) { return altura_rec(t->raiz); }

static size_t contar_rec(const NoFLA *n) {
    if (!n) return 0;
    return 1 + contar_rec(n->esq) + contar_rec(n->dir);
}

size_t rn_contar_nos(const ArvoreRN *t) { return contar_rec(t->raiz); }

static int verificar_rec(const NoFLA *n, const NoFLA *pai_esperado,
                         long min, int tem_min, long max, int tem_max,
                         RelatorioRN *r) {
    int he, hd;
    if (!n) return 1;

    if (n->cor != VERMELHO && n->cor != PRETO) r->p1_cores_validas = 0;
    if (n->pai != pai_esperado)               r->extra_ponteiros_pai = 0;
    if ((tem_min && n->chave <= min) || (tem_max && n->chave >= max))
        r->extra_ordem_abb = 0;
    if (n->cor == VERMELHO && (cor_de(n->esq) == VERMELHO || cor_de(n->dir) == VERMELHO))
        r->p4_sem_vermelho_duplo = 0;

    he = verificar_rec(n->esq, n, min, tem_min, n->chave, 1, r);
    hd = verificar_rec(n->dir, n, n->chave, 1, max, tem_max, r);
    if (he < 0 || hd < 0 || he != hd) return -1;
    return he + (n->cor == PRETO ? 1 : 0);
}

int rn_verificar(const ArvoreRN *t, RelatorioRN *rel) {
    RelatorioRN r;
    r.p1_cores_validas = 1;
    r.p2_raiz_preta = (t->raiz == NULL) || (t->raiz->cor == PRETO);
    r.p3_folhas_pretas = 1;
    r.p4_sem_vermelho_duplo = 1;
    r.extra_ordem_abb = 1;
    r.extra_ponteiros_pai = 1;
    r.altura_negra = verificar_rec(t->raiz, NULL, 0, 0, 0, 0, &r);
    r.p5_altura_negra = (r.altura_negra >= 0);
    if (rel) *rel = r;
    return r.p1_cores_validas && r.p2_raiz_preta && r.p3_folhas_pretas &&
           r.p4_sem_vermelho_duplo && r.p5_altura_negra &&
           r.extra_ordem_abb && r.extra_ponteiros_pai;
}
