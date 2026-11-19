#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rubronegra.h"
#include "persistencia.h"
#include "abb.h"

static int total = 0, falhas = 0;

#define VERIFICA(cond, desc) do {                                   \
        total++;                                                    \
        if (!(cond)) { falhas++;                                    \
            printf("  [FALHOU] %s (linha %d)\n", desc, __LINE__); } \
    } while (0)

static unsigned long long semente = 12345ULL;
static unsigned long aleatorio(void) {
    semente = semente * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned long)(semente >> 33);
}

static const char *ARQ_TESTE = "teste_tmp.bin";

static void teste_arvore_vazia(void) {
    ArvoreRN t;
    printf("Teste: arvore vazia\n");
    rn_inicializar(&t);
    VERIFICA(rn_buscar(&t, 10) == NULL, "busca em arvore vazia");
    VERIFICA(rn_remover(&t, 10) == RN_NAO_ENCONTRADA, "remocao em arvore vazia");
    VERIFICA(rn_altura(&t) == 0, "altura da vazia = 0");
    VERIFICA(rn_contar_nos(&t) == 0, "contagem da vazia = 0");
    VERIFICA(rn_minimo(t.raiz) == NULL && rn_maximo(t.raiz) == NULL, "min/max da vazia");
    VERIFICA(rn_verificar(&t, NULL), "vazia e valida");
    rn_liberar(&t);
}

static void teste_insercao_casos(void) {
    ArvoreRN t;
    printf("Teste: casos de insercao e rotacoes\n");

    rn_inicializar(&t);
    rn_inserir(&t, 10); rn_inserir(&t, 20); rn_inserir(&t, 30);
    VERIFICA(t.raiz->chave == 20 && t.raiz->cor == PRETO, "raiz 20 preta");
    VERIFICA(t.raiz->esq->chave == 10 && t.raiz->esq->cor == VERMELHO, "10 vermelho a esquerda");
    VERIFICA(t.raiz->dir->chave == 30 && t.raiz->dir->cor == VERMELHO, "30 vermelho a direita");
    VERIFICA(t.rotacoes == 1, "uma rotacao (caso 3)");
    VERIFICA(t.raiz->esq->pai == t.raiz && t.raiz->pai == NULL, "ponteiros pai apos rotacao");

    rn_inserir(&t, 40);
    VERIFICA(t.rotacoes == 1, "caso 1 nao rotaciona");
    VERIFICA(t.raiz->esq->cor == PRETO && t.raiz->dir->cor == PRETO, "recoloracao do caso 1");
    VERIFICA(rn_buscar(&t, 40)->cor == VERMELHO, "40 vermelho");
    VERIFICA(rn_verificar(&t, NULL), "valida apos caso 1");
    rn_liberar(&t);

    rn_inicializar(&t);
    rn_inserir(&t, 30); rn_inserir(&t, 10); rn_inserir(&t, 20);
    VERIFICA(t.raiz->chave == 20, "zigue-zague: raiz 20");
    VERIFICA(t.rotacoes == 2, "duas rotacoes (caso 2 + caso 3)");
    VERIFICA(rn_verificar(&t, NULL), "valida apos zigue-zague");

    VERIFICA(rn_inserir(&t, 20) == RN_DUPLICADA, "insercao duplicada detectada");
    VERIFICA(rn_inserir(&t, -1) == RN_INVALIDA, "chave -1 rejeitada");
    VERIFICA(rn_contar_nos(&t) == 3 && t.num_nos == 3, "contagem nao muda");
    VERIFICA(rn_inserir(&t, -5) == RN_OK, "chaves negativas (exceto -1) aceitas");
    rn_liberar(&t);
}

static void teste_rotacoes_diretas(void) {
    ArvoreRN t;
    printf("Teste: rotacoes chamadas diretamente\n");
    rn_inicializar(&t);
    rn_inserir(&t, 20); rn_inserir(&t, 10); rn_inserir(&t, 30);
    rotacao_esquerda(&t, t.raiz);
    VERIFICA(t.raiz->chave == 30 && t.raiz->esq->chave == 20 && t.raiz->esq->esq->chave == 10,
             "rotacao a esquerda na raiz");
    rotacao_direita(&t, t.raiz);
    VERIFICA(t.raiz->chave == 20 && t.raiz->esq->chave == 10 && t.raiz->dir->chave == 30,
             "rotacao a direita desfaz a esquerda");
    VERIFICA(t.raiz->pai == NULL && t.raiz->dir->pai == t.raiz, "pais corretos");
    rn_liberar(&t);
}

static void teste_busca_min_max_altura(void) {
    ArvoreRN t;
    int i, v[1000];
    size_t k;
    printf("Teste: busca, minimo, maximo, em-ordem, altura e contagem\n");
    rn_inicializar(&t);
    for (i = 1; i <= 1000; i++) rn_inserir(&t, i * 3);
    VERIFICA(rn_buscar(&t, 300) != NULL, "busca chave existente");
    VERIFICA(rn_buscar(&t, 301) == NULL, "busca chave inexistente");
    VERIFICA(rn_minimo(t.raiz)->chave == 3, "minimo = 3");
    VERIFICA(rn_maximo(t.raiz)->chave == 3000, "maximo = 3000");
    VERIFICA(rn_contar_nos(&t) == 1000, "1000 nos");
    k = rn_em_ordem_vetor(&t, v, 1000);
    {
        int ordenado = (k == 1000);
        for (i = 1; i < 1000 && ordenado; i++) if (v[i - 1] >= v[i]) ordenado = 0;
        VERIFICA(ordenado, "em-ordem crescente");
    }

    VERIFICA(rn_altura(&t) <= 19, "altura respeita 2*log2(n+1)");
    VERIFICA(rn_verificar(&t, NULL), "valida apos 1000 insercoes crescentes");
    rn_liberar(&t);
}

static void teste_remocao_casos(void) {
    ArvoreRN t;
    int i;
    printf("Teste: remocao (folha, um filho, dois filhos, raiz)\n");
    rn_inicializar(&t);
    for (i = 1; i <= 15; i++) rn_inserir(&t, i * 10);

    VERIFICA(rn_remover(&t, 999) == RN_NAO_ENCONTRADA, "remover inexistente");
    VERIFICA(rn_remover(&t, 150) == RN_OK && rn_buscar(&t, 150) == NULL, "remover folha");
    VERIFICA(rn_verificar(&t, NULL), "valida apos remover folha");
    VERIFICA(rn_remover(&t, 140) == RN_OK, "remover no com um filho");
    VERIFICA(rn_verificar(&t, NULL), "valida apos remover no com um filho");
    VERIFICA(rn_remover(&t, 40) == RN_OK, "remover no com dois filhos");
    VERIFICA(rn_verificar(&t, NULL), "valida apos remover no com dois filhos");
    VERIFICA(rn_remover(&t, t.raiz->chave) == RN_OK, "remover a raiz");
    VERIFICA(rn_verificar(&t, NULL), "valida apos remover a raiz");
    VERIFICA(rn_contar_nos(&t) == 11 && t.num_nos == 11, "restam 11 nos");

    for (i = 1; i <= 15; i++) rn_remover(&t, i * 10);
    VERIFICA(t.raiz == NULL && rn_contar_nos(&t) == 0, "arvore vazia apos remover tudo");
    rn_liberar(&t);
}

static void teste_estresse(void) {
    enum { UNIVERSO = 2000, OPERACOES = 20000 };
    static char presente[UNIVERSO];
    ArvoreRN t;
    int i, consistente = 1, sempre_valida = 1;
    size_t esperados = 0;

    printf("Teste: estresse com %d operacoes aleatorias\n", OPERACOES);
    memset(presente, 0, sizeof presente);
    rn_inicializar(&t);
    for (i = 0; i < OPERACOES; i++) {
        int chave = (int)(aleatorio() % UNIVERSO);
        int op = (int)(aleatorio() % 3);
        if (op < 2) {
            int r = rn_inserir(&t, chave);
            if ((r == RN_DUPLICADA) != (presente[chave] == 1)) consistente = 0;
            if (r == RN_OK) { presente[chave] = 1; esperados++; }
        } else {
            int r = rn_remover(&t, chave);
            if ((r == RN_OK) != (presente[chave] == 1)) consistente = 0;
            if (r == RN_OK) { presente[chave] = 0; esperados--; }
        }
        if (i % 50 == 0 && !rn_verificar(&t, NULL)) sempre_valida = 0;
    }
    for (i = 0; i < UNIVERSO; i++)
        if ((rn_buscar(&t, i) != NULL) != (presente[i] == 1)) consistente = 0;

    VERIFICA(consistente, "resultados batem com o vetor de referencia");
    VERIFICA(sempre_valida, "propriedades mantidas durante todo o estresse");
    VERIFICA(rn_verificar(&t, NULL), "valida ao final");
    VERIFICA(rn_contar_nos(&t) == esperados && t.num_nos == esperados, "contagem correta");
    rn_liberar(&t);
}

static void teste_persistencia(void) {
    ArvoreRN a, b;
    int i, iguais = 1;
    int *ca, *cb, *ka, *kb;
    size_t na, nb;
    FILE *f;
    printf("Teste: persistencia em arquivo binario\n");

    rn_inicializar(&a);
    rn_inicializar(&b);
    for (i = 0; i < 5000; i++) rn_inserir(&a, (int)(aleatorio() % 100000));
    for (i = 0; i < 1000; i++) rn_remover(&a, (int)(aleatorio() % 100000));

    VERIFICA(rn_salvar(&a, ARQ_TESTE) == PERS_OK, "salvar");
    VERIFICA(rn_carregar(&b, ARQ_TESTE) == PERS_OK, "carregar");

    ka = (int *)malloc(a.num_nos * sizeof(int)); ca = (int *)malloc(a.num_nos * sizeof(int));
    kb = (int *)malloc(a.num_nos * sizeof(int)); cb = (int *)malloc(a.num_nos * sizeof(int));
    na = rn_pre_ordem_vetor(&a, ka, ca, a.num_nos);
    nb = rn_pre_ordem_vetor(&b, kb, cb, a.num_nos);
    if (na != nb || rn_contar_nos(&b) != na) iguais = 0;
    for (i = 0; iguais && (size_t)i < na; i++)
        if (ka[i] != kb[i] || ca[i] != cb[i]) iguais = 0;
    VERIFICA(iguais, "mesma estrutura e cores (pre-ordem)");
    VERIFICA(rn_altura(&a) == rn_altura(&b), "mesma altura");
    VERIFICA(rn_verificar(&b, NULL), "arvore carregada e valida (inclui pais)");
    VERIFICA(rn_inserir(&b, 100001) == RN_OK && rn_verificar(&b, NULL),
             "arvore carregada continua operavel");
    free(ka); free(ca); free(kb); free(cb);

    rn_liberar(&a);
    VERIFICA(rn_salvar(&a, ARQ_TESTE) == PERS_OK, "salvar arvore vazia");
    VERIFICA(rn_carregar(&b, ARQ_TESTE) == PERS_OK && b.raiz == NULL, "carregar arvore vazia");

    rn_inserir(&b, 7);
    f = fopen(ARQ_TESTE, "wb");
    i = 42; fwrite(&i, sizeof(int), 1, f);
    fclose(f);
    VERIFICA(rn_carregar(&b, ARQ_TESTE) == PERS_ERRO_FORMATO, "arquivo truncado detectado");
    VERIFICA(rn_buscar(&b, 7) != NULL, "arvore mantida apos erro de leitura");

    f = fopen(ARQ_TESTE, "wb");
    i = 42; fwrite(&i, sizeof(int), 1, f);
    i = 5;  fwrite(&i, sizeof(int), 1, f);
    fclose(f);
    VERIFICA(rn_carregar(&b, ARQ_TESTE) == PERS_ERRO_FORMATO, "cor invalida detectada");

    f = fopen(ARQ_TESTE, "wb");
    i = RN_MARCADOR_NULL; fwrite(&i, sizeof(int), 1, f);
    i = 99;               fwrite(&i, sizeof(int), 1, f);
    fclose(f);
    VERIFICA(rn_carregar(&b, ARQ_TESTE) == PERS_ERRO_FORMATO, "dados sobrando detectados");

    VERIFICA(rn_carregar(&b, "arquivo_que_nao_existe.bin") == PERS_ERRO_ABRIR, "arquivo inexistente");

    remove(ARQ_TESTE);
    rn_liberar(&a);
    rn_liberar(&b);
}

static void teste_verificacao_detecta_erros(void) {
    ArvoreRN t;
    RelatorioRN r;
    printf("Teste: verificacao detecta violacoes\n");
    rn_inicializar(&t);
    rn_inserir(&t, 20); rn_inserir(&t, 10); rn_inserir(&t, 30); rn_inserir(&t, 5);

    t.raiz->cor = VERMELHO;
    VERIFICA(!rn_verificar(&t, &r) && !r.p2_raiz_preta, "detecta raiz vermelha");
    t.raiz->cor = PRETO;

    t.raiz->esq->cor = VERMELHO;
    VERIFICA(!rn_verificar(&t, &r) && !r.p4_sem_vermelho_duplo, "detecta vermelho-vermelho");
    t.raiz->esq->cor = PRETO;

    t.raiz->dir->cor = VERMELHO;
    VERIFICA(!rn_verificar(&t, &r) && !r.p5_altura_negra, "detecta altura negra desigual");
    t.raiz->dir->cor = PRETO;

    t.raiz->esq->chave = 25;
    VERIFICA(!rn_verificar(&t, &r) && !r.extra_ordem_abb, "detecta quebra de ordem");
    t.raiz->esq->chave = 10;

    t.raiz->esq->esq->pai = t.raiz;
    VERIFICA(!rn_verificar(&t, &r) && !r.extra_ponteiros_pai, "detecta ponteiro pai errado");
    t.raiz->esq->esq->pai = t.raiz->esq;

    VERIFICA(rn_verificar(&t, NULL), "volta a ser valida");
    rn_liberar(&t);
}

static void teste_abb(void) {
    ArvoreABB a;
    int i;
    printf("Teste: ABB simples (base de comparacao)\n");
    abb_inicializar(&a);
    for (i = 1; i <= 1000; i++) abb_inserir(&a, i);
    VERIFICA(abb_altura(&a) == 1000, "ABB degenera com chaves crescentes");
    VERIFICA(abb_inserir(&a, 500) == 1, "ABB detecta duplicada");
    VERIFICA(abb_buscar(&a, 777) != NULL && abb_buscar(&a, 0) == NULL, "ABB busca");
    for (i = 1; i <= 1000; i += 2) abb_remover(&a, i);
    VERIFICA(a.num_nos == 500 && abb_buscar(&a, 3) == NULL && abb_buscar(&a, 4) != NULL, "ABB remocao");
    abb_liberar(&a);
    VERIFICA(a.raiz == NULL, "ABB liberada");
}

int main(void) {
    teste_arvore_vazia();
    teste_insercao_casos();
    teste_rotacoes_diretas();
    teste_busca_min_max_altura();
    teste_remocao_casos();
    teste_estresse();
    teste_persistencia();
    teste_verificacao_detecta_erros();
    teste_abb();
    printf("\n%d verificacoes, %d falha(s).\n", total, falhas);
    if (falhas == 0) printf("TODOS OS TESTES PASSARAM.\n");
    return falhas == 0 ? 0 : 1;
}
