#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "menu.h"
#include "rubronegra.h"
#include "persistencia.h"

#define TAM_LINHA 256

static int ler_linha(char *buf, size_t tam) {
    size_t n;
    if (!fgets(buf, (int)tam, stdin)) return 0;
    n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\n') buf[--n] = '\0';
    else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    if (n > 0 && buf[n - 1] == '\r') buf[--n] = '\0';
    return 1;
}

static int ler_inteiro(const char *msg, int *valor) {
    char buf[TAM_LINHA];
    for (;;) {
        char *fim;
        long v;
        printf("%s", msg);
        fflush(stdout);
        if (!ler_linha(buf, sizeof buf)) return 0;
        errno = 0;
        v = strtol(buf, &fim, 10);
        while (*fim == ' ' || *fim == '\t') fim++;
        if (fim != buf && *fim == '\0' && errno == 0 && v >= INT_MIN && v <= INT_MAX) {
            *valor = (int)v;
            return 1;
        }
        printf("Entrada invalida. Digite um numero inteiro.\n");
    }
}

static void mostrar_menu(void) {
    printf("\n===== ARVORE RUBRO-NEGRA =====\n");
    printf("1. Inserir chave\n");
    printf("2. Buscar chave\n");
    printf("3. Remover chave\n");
    printf("4. Exibir em-ordem\n");
    printf("5. Exibir arvore (indentada)\n");
    printf("6. Minimo e Maximo\n");
    printf("7. Altura e numero de nos\n");
    printf("8. Verificar propriedades\n");
    printf("9. Salvar em arquivo binario\n");
    printf("10. Carregar de arquivo binario\n");
    printf("0. Sair\n");
    printf("==============================\n");
}

static const char *ok_falha(int v) { return v ? "OK" : "VIOLADA"; }

static void opcao_inserir(ArvoreRN *t) {
    int chave, r;
    if (!ler_inteiro("Chave a inserir: ", &chave)) return;
    r = rn_inserir(t, chave);
    switch (r) {
        case RN_OK:          printf("Chave %d inserida.\n", chave); break;
        case RN_DUPLICADA:   printf("Aviso: a chave %d ja existe na arvore.\n", chave); break;
        case RN_INVALIDA:    printf("Aviso: a chave -1 e reservada (marcador de NULL no arquivo).\n"); break;
        default:             printf("Erro: memoria insuficiente.\n"); break;
    }
}

static void opcao_buscar(const ArvoreRN *t) {
    int chave;
    NoFLA *n;
    if (!ler_inteiro("Chave a buscar: ", &chave)) return;
    n = rn_buscar(t, chave);
    if (n) printf("Chave %d encontrada (cor: %s).\n", chave, n->cor == PRETO ? "preta" : "vermelha");
    else   printf("Chave %d nao encontrada.\n", chave);
}

static void opcao_remover(ArvoreRN *t) {
    int chave;
    if (!ler_inteiro("Chave a remover: ", &chave)) return;
    if (rn_remover(t, chave) == RN_OK) printf("Chave %d removida.\n", chave);
    else                               printf("Aviso: a chave %d nao existe na arvore.\n", chave);
}

static void opcao_min_max(const ArvoreRN *t) {
    if (!t->raiz) { printf("Arvore vazia: nao ha minimo nem maximo.\n"); return; }
    printf("Minimo: %d\n", rn_minimo(t->raiz)->chave);
    printf("Maximo: %d\n", rn_maximo(t->raiz)->chave);
}

static void opcao_verificar(const ArvoreRN *t) {
    RelatorioRN r;
    int valida = rn_verificar(t, &r);
    printf("1. Todo no e vermelho ou preto ............ %s\n", ok_falha(r.p1_cores_validas));
    printf("2. A raiz e preta ......................... %s\n", ok_falha(r.p2_raiz_preta));
    printf("3. Toda folha (NULL) e preta .............. %s\n", ok_falha(r.p3_folhas_pretas));
    printf("4. Vermelho so tem filhos pretos .......... %s\n", ok_falha(r.p4_sem_vermelho_duplo));
    printf("5. Mesma altura negra em todo caminho ..... %s", ok_falha(r.p5_altura_negra));
    if (r.p5_altura_negra) printf(" (altura negra = %d)", r.altura_negra);
    printf("\n");
    printf("   (extra) Ordem de arvore de busca ....... %s\n", ok_falha(r.extra_ordem_abb));
    printf("   (extra) Ponteiros para o pai ........... %s\n", ok_falha(r.extra_ponteiros_pai));
    printf("Resultado: a arvore %s uma rubro-negra valida.\n", valida ? "E" : "NAO E");
}

static void opcao_salvar(const ArvoreRN *t) {
    char nome[TAM_LINHA];
    int r;
    printf("Nome do arquivo: ");
    fflush(stdout);
    if (!ler_linha(nome, sizeof nome) || nome[0] == '\0') { printf("Nome invalido.\n"); return; }
    r = rn_salvar(t, nome);
    if (r == PERS_OK) printf("Arvore salva em '%s' (%lu nos).\n", nome, (unsigned long)t->num_nos);
    else              printf("Erro ao salvar: %s.\n", pers_mensagem_erro(r));
}

static void opcao_carregar(ArvoreRN *t) {
    char nome[TAM_LINHA];
    int r;
    printf("Nome do arquivo: ");
    fflush(stdout);
    if (!ler_linha(nome, sizeof nome) || nome[0] == '\0') { printf("Nome invalido.\n"); return; }
    r = rn_carregar(t, nome);
    if (r == PERS_OK) {
        printf("Arvore carregada de '%s' (%lu nos).\n", nome, (unsigned long)t->num_nos);
        if (!rn_verificar(t, NULL))
            printf("Atencao: a arvore carregada NAO satisfaz as propriedades (use a opcao 8).\n");
    } else {
        printf("Erro ao carregar: %s. A arvore atual foi mantida.\n", pers_mensagem_erro(r));
    }
}

void menu_executar(void) {
    ArvoreRN arvore;
    int opcao;
    rn_inicializar(&arvore);

    for (;;) {
        mostrar_menu();
        if (!ler_inteiro("Escolha uma opcao: ", &opcao)) { printf("\n"); break; }
        switch (opcao) {
            case 1:  opcao_inserir(&arvore); break;
            case 2:  opcao_buscar(&arvore); break;
            case 3:  opcao_remover(&arvore); break;
            case 4:  printf("Em-ordem: "); rn_imprimir_em_ordem(&arvore); break;
            case 5:  rn_imprimir_indentada(&arvore); break;
            case 6:  opcao_min_max(&arvore); break;
            case 7:
                printf("Altura: %d\n", rn_altura(&arvore));
                printf("Numero de nos: %lu\n", (unsigned long)rn_contar_nos(&arvore));
                break;
            case 8:  opcao_verificar(&arvore); break;
            case 9:  opcao_salvar(&arvore); break;
            case 10: opcao_carregar(&arvore); break;
            case 0:
                rn_liberar(&arvore);
                printf("Memoria liberada. Ate mais!\n");
                return;
            default: printf("Opcao invalida.\n"); break;
        }
    }
    rn_liberar(&arvore);
}
