#include <stdio.h>
#include <stdlib.h>
#include "persistencia.h"

static int gravar_int(FILE *f, int v) { return fwrite(&v, sizeof(int), 1, f) == 1; }

static int salvar_rec(FILE *f, const NoFLA *n) {
    if (!n) return gravar_int(f, RN_MARCADOR_NULL);
    return gravar_int(f, n->chave) &&
           gravar_int(f, (int)n->cor) &&
           salvar_rec(f, n->esq) &&
           salvar_rec(f, n->dir);
}

int rn_salvar(const ArvoreRN *t, const char *nome_arquivo) {
    FILE *f = fopen(nome_arquivo, "wb");
    int ok;
    if (!f) return PERS_ERRO_ABRIR;
    ok = salvar_rec(f, t->raiz);
    if (fclose(f) != 0) ok = 0;
    return ok ? PERS_OK : PERS_ERRO_ESCRITA;
}

static void liberar_sub(NoFLA *n) {
    if (!n) return;
    liberar_sub(n->esq);
    liberar_sub(n->dir);
    free(n);
}

static NoFLA *carregar_rec(FILE *f, int profundidade, size_t *contador, int *erro) {
    int chave, cor;
    NoFLA *n;

    if (*erro) return NULL;
    if (profundidade > 128) { *erro = PERS_ERRO_FORMATO; return NULL; }
    if (fread(&chave, sizeof(int), 1, f) != 1) { *erro = PERS_ERRO_FORMATO; return NULL; }
    if (chave == RN_MARCADOR_NULL) return NULL;
    if (fread(&cor, sizeof(int), 1, f) != 1 || (cor != VERMELHO && cor != PRETO)) {
        *erro = PERS_ERRO_FORMATO;
        return NULL;
    }

    n = (NoFLA *)malloc(sizeof(NoFLA));
    if (!n) { *erro = PERS_SEM_MEMORIA; return NULL; }
    n->chave = chave;
    n->cor = (Cor)cor;
    n->pai = NULL;
    n->esq = carregar_rec(f, profundidade + 1, contador, erro);
    n->dir = carregar_rec(f, profundidade + 1, contador, erro);
    if (*erro) {
        liberar_sub(n->esq);
        liberar_sub(n->dir);
        free(n);
        return NULL;
    }
    (*contador)++;
    return n;
}

static void recalcular_pais(NoFLA *n, NoFLA *pai) {
    if (!n) return;
    n->pai = pai;
    recalcular_pais(n->esq, n);
    recalcular_pais(n->dir, n);
}

int rn_carregar(ArvoreRN *t, const char *nome_arquivo) {
    FILE *f = fopen(nome_arquivo, "rb");
    int erro = PERS_OK, extra;
    size_t contador = 0;
    NoFLA *raiz;

    if (!f) return PERS_ERRO_ABRIR;
    raiz = carregar_rec(f, 0, &contador, &erro);

    if (!erro && fread(&extra, sizeof(int), 1, f) == 1) erro = PERS_ERRO_FORMATO;
    fclose(f);

    if (erro) { liberar_sub(raiz); return erro; }

    recalcular_pais(raiz, NULL);
    rn_liberar(t);
    t->raiz = raiz;
    t->num_nos = contador;
    t->rotacoes = 0;
    return PERS_OK;
}

const char *pers_mensagem_erro(int codigo) {
    switch (codigo) {
        case PERS_OK:           return "operacao concluida";
        case PERS_ERRO_ABRIR:   return "nao foi possivel abrir o arquivo";
        case PERS_ERRO_ESCRITA: return "falha ao gravar o arquivo";
        case PERS_ERRO_FORMATO: return "arquivo corrompido ou em formato invalido";
        case PERS_SEM_MEMORIA:  return "memoria insuficiente";
        default:                return "erro desconhecido";
    }
}
