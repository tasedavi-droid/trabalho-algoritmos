#ifndef RUBRONEGRA_H
#define RUBRONEGRA_H

#include <stddef.h>

typedef enum Cor { VERMELHO = 0, PRETO = 1 } Cor;

typedef struct NoFLA {
    int chave;
    Cor cor;
    struct NoFLA *esq;
    struct NoFLA *dir;
    struct NoFLA *pai;
} NoFLA;

typedef struct ArvoreRN {
    NoFLA *raiz;
    size_t num_nos;
    unsigned long rotacoes;
} ArvoreRN;

enum {
    RN_OK = 0,
    RN_DUPLICADA,
    RN_NAO_ENCONTRADA,
    RN_INVALIDA,
    RN_SEM_MEMORIA
};

#define RN_MARCADOR_NULL (-1)

typedef struct RelatorioRN {
    int p1_cores_validas;
    int p2_raiz_preta;
    int p3_folhas_pretas;
    int p4_sem_vermelho_duplo;
    int p5_altura_negra;
    int extra_ordem_abb;
    int extra_ponteiros_pai;
    int altura_negra;
} RelatorioRN;

void  rn_inicializar(ArvoreRN *t);
void  rn_liberar(ArvoreRN *t);

int    rn_inserir(ArvoreRN *t, int chave);
NoFLA *rn_buscar(const ArvoreRN *t, int chave);
int    rn_remover(ArvoreRN *t, int chave);

void   rotacao_esquerda(ArvoreRN *t, NoFLA *x);
void   rotacao_direita(ArvoreRN *t, NoFLA *y);

void   rn_imprimir_em_ordem(const ArvoreRN *t);
void   rn_imprimir_indentada(const ArvoreRN *t);

NoFLA *rn_minimo(NoFLA *no);
NoFLA *rn_maximo(NoFLA *no);

int    rn_altura(const ArvoreRN *t);
size_t rn_contar_nos(const ArvoreRN *t);

int    rn_verificar(const ArvoreRN *t, RelatorioRN *rel);

size_t rn_em_ordem_vetor(const ArvoreRN *t, int *v, size_t cap);

size_t rn_pre_ordem_vetor(const ArvoreRN *t, int *chaves, int *cores, size_t cap);

#endif
