#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rubronegra.h"
#include "persistencia.h"
#include "abb.h"
#include "cronometro.h"

#define REPETICOES 3

#define AMOSTRA_ABB 5000
#define DIR_RESULTADOS "resultados/"

static unsigned long long semente;
static unsigned long aleatorio(void) {
    semente = semente * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned long)(semente >> 33);
}

static void embaralhar(int *v, int n) {
    int i;
    for (i = n - 1; i > 0; i--) {
        int j = (int)(aleatorio() % (unsigned long)(i + 1));
        int tmp = v[i]; v[i] = v[j]; v[j] = tmp;
    }
}

typedef enum { CRESCENTE, DECRESCENTE, ALEATORIA } Ordem;
static const char *NOME_ORDEM[] = { "crescente", "decrescente", "aleatoria" };

static void gerar_chaves(int *v, int n, Ordem o) {
    int i;
    for (i = 0; i < n; i++) v[i] = (o == DECRESCENTE) ? n - i : i + 1;
    if (o == ALEATORIA) embaralhar(v, n);
}

typedef struct {
    int n;
    Ordem ordem;
    double altura_rn, altura_abb;
    double t_ins_rn, t_bus_rn, t_rem_rn;
    double t_ins_abb, t_bus_abb, t_rem_abb;
    double rotacoes_total;
    double rot_por_insercao;
    int verif_ok, verif_total;
} Resultado;

static Resultado medir(int n, Ordem ordem) {
    Resultado r;
    int rep, reps_abb = 0;
    int *chaves = (int *)malloc((size_t)n * sizeof(int));
    int *ordem_busca = (int *)malloc((size_t)n * sizeof(int));
    int *ordem_remocao = (int *)malloc((size_t)n * sizeof(int));

    memset(&r, 0, sizeof r);
    r.n = n;
    r.ordem = ordem;

    for (rep = 0; rep < REPETICOES; rep++) {
        ArvoreRN rn;
        ArvoreABB abb;
        double t0;
        int i;

        semente = 1000ULL + (unsigned long long)rep * 7919ULL + (unsigned long long)n;
        gerar_chaves(chaves, n, ordem);
        memcpy(ordem_busca, chaves, (size_t)n * sizeof(int));
        embaralhar(ordem_busca, n);
        memcpy(ordem_remocao, chaves, (size_t)n * sizeof(int));
        embaralhar(ordem_remocao, n);

        rn_inicializar(&rn);
        t0 = cronometro_agora_us();
        for (i = 0; i < n; i++) rn_inserir(&rn, chaves[i]);
        r.t_ins_rn += (cronometro_agora_us() - t0) / n;
        r.rotacoes_total += (double)rn.rotacoes;
        r.altura_rn += rn_altura(&rn);
        r.verif_total++; r.verif_ok += rn_verificar(&rn, NULL);

        t0 = cronometro_agora_us();
        for (i = 0; i < n; i++) if (!rn_buscar(&rn, ordem_busca[i])) printf("ERRO: chave perdida\n");
        r.t_bus_rn += (cronometro_agora_us() - t0) / n;
        r.verif_total++; r.verif_ok += rn_verificar(&rn, NULL);

        t0 = cronometro_agora_us();
        for (i = 0; i < n / 2; i++) rn_remover(&rn, ordem_remocao[i]);
        r.t_rem_rn += cronometro_agora_us() - t0;
        r.verif_total++; r.verif_ok += rn_verificar(&rn, NULL) && rn.num_nos == (size_t)(n - n / 2);
        t0 = cronometro_agora_us();
        for (; i < n; i++) rn_remover(&rn, ordem_remocao[i]);
        r.t_rem_rn += cronometro_agora_us() - t0;
        r.verif_total++; r.verif_ok += rn_verificar(&rn, NULL) && rn.raiz == NULL;
        rn_liberar(&rn);

        if (n < 100000 || rep == 0) {
            int amostra = n < AMOSTRA_ABB ? n : AMOSTRA_ABB;
            abb_inicializar(&abb);
            t0 = cronometro_agora_us();
            for (i = 0; i < n; i++) abb_inserir(&abb, chaves[i]);
            r.t_ins_abb += (cronometro_agora_us() - t0) / n;
            r.altura_abb += abb_altura(&abb);

            t0 = cronometro_agora_us();
            for (i = 0; i < amostra; i++)
                if (!abb_buscar(&abb, ordem_busca[i])) printf("ERRO: chave perdida (ABB)\n");
            r.t_bus_abb += (cronometro_agora_us() - t0) / amostra;

            t0 = cronometro_agora_us();
            for (i = 0; i < amostra; i++) abb_remover(&abb, ordem_remocao[i]);
            r.t_rem_abb += (cronometro_agora_us() - t0) / amostra;
            reps_abb++;
            abb_liberar(&abb);
        }
    }

    r.altura_rn /= REPETICOES;   r.altura_abb /= reps_abb;
    r.t_ins_rn /= REPETICOES;    r.t_bus_rn /= REPETICOES;
    r.t_rem_rn /= (double)REPETICOES * n;
    r.t_ins_abb /= reps_abb;     r.t_bus_abb /= reps_abb;     r.t_rem_abb /= reps_abb;
    r.rotacoes_total /= REPETICOES;
    r.rot_por_insercao = r.rotacoes_total / n;

    free(chaves); free(ordem_busca); free(ordem_remocao);
    return r;
}

static int experimento_persistencia(FILE *md) {
    const int N = 10000;
    const char *arquivo = DIR_RESULTADOS "arvore_10000.bin";
    ArvoreRN a, b;
    int *ka = (int *)malloc(N * sizeof(int)), *kb = (int *)malloc(N * sizeof(int));
    int *pa = (int *)malloc(N * sizeof(int)), *pb = (int *)malloc(N * sizeof(int));
    int *ca = (int *)malloc(N * sizeof(int)), *cb = (int *)malloc(N * sizeof(int));
    int *chaves = (int *)malloc(N * sizeof(int));
    int i, em_ordem_igual = 1, cores_iguais = 1, sucesso;
    size_t na, nb;
    FILE *f;
    long tamanho = -1;
    int verm = 0;

    semente = 2026ULL;
    gerar_chaves(chaves, N, ALEATORIA);
    rn_inicializar(&a);
    rn_inicializar(&b);
    for (i = 0; i < N; i++) rn_inserir(&a, chaves[i]);

    rn_salvar(&a, arquivo);
    rn_carregar(&b, arquivo);
    f = fopen(arquivo, "rb");
    if (f) { fseek(f, 0, SEEK_END); tamanho = ftell(f); fclose(f); }

    na = rn_em_ordem_vetor(&a, ka, N);
    nb = rn_em_ordem_vetor(&b, kb, N);
    if (na != nb) em_ordem_igual = 0;
    for (i = 0; em_ordem_igual && (size_t)i < na; i++) if (ka[i] != kb[i]) em_ordem_igual = 0;

    na = rn_pre_ordem_vetor(&a, pa, ca, N);
    nb = rn_pre_ordem_vetor(&b, pb, cb, N);
    if (na != nb) cores_iguais = 0;
    for (i = 0; cores_iguais && (size_t)i < na; i++) {
        if (pa[i] != pb[i] || ca[i] != cb[i]) cores_iguais = 0;
        if (ca[i] == VERMELHO) verm++;
    }

    sucesso = em_ordem_igual && cores_iguais && rn_altura(&a) == rn_altura(&b) &&
              rn_contar_nos(&b) == (size_t)N && rn_verificar(&b, NULL);

    printf("\n=== Experimento 5: Persistencia (N = %d) ===\n", N);
    printf("Tamanho do arquivo: %ld bytes (esperado: (3N+1)*4 = %d)\n", tamanho, (3 * N + 1) * 4);
    printf("Mesma em-ordem: %s | Mesma estrutura e cores: %s | Altura: %d x %d | Valida apos carga: %s\n",
           em_ordem_igual ? "sim" : "nao", cores_iguais ? "sim" : "nao",
           rn_altura(&a), rn_altura(&b), rn_verificar(&b, NULL) ? "sim" : "nao");
    printf("Resultado: %s\n", sucesso ? "ARVORE CARREGADA IDENTICA A ORIGINAL" : "DIFERENCA ENCONTRADA");

    fprintf(md, "\n## Experimento 5 - Persistencia (N = %d)\n\n", N);
    fprintf(md, "| Item | Original | Carregada |\n|---|---|---|\n");
    fprintf(md, "| Numero de nos | %lu | %lu |\n", (unsigned long)rn_contar_nos(&a), (unsigned long)rn_contar_nos(&b));
    fprintf(md, "| Altura | %d | %d |\n", rn_altura(&a), rn_altura(&b));
    fprintf(md, "| Nos vermelhos | %d | %d |\n", verm, verm);
    fprintf(md, "| Mesma em-ordem | - | %s |\n", em_ordem_igual ? "sim" : "nao");
    fprintf(md, "| Mesma pre-ordem e cores | - | %s |\n", cores_iguais ? "sim" : "nao");
    fprintf(md, "| 5 propriedades validas | %s | %s |\n",
            rn_verificar(&a, NULL) ? "sim" : "nao", rn_verificar(&b, NULL) ? "sim" : "nao");
    fprintf(md, "\nTamanho do arquivo: %ld bytes ((3N+1) x 4 bytes = %d).\n", tamanho, (3 * N + 1) * 4);

    rn_liberar(&a); rn_liberar(&b);
    free(ka); free(kb); free(pa); free(pb); free(ca); free(cb); free(chaves);
    return sucesso;
}

int main(void) {
    const int tamanhos[] = { 1000, 10000, 100000 };
    const Ordem ordens[] = { CRESCENTE, DECRESCENTE, ALEATORIA };
    Resultado res[9];
    int i, j, k = 0, ok_total = 0, verif_total = 0, pers;
    FILE *csv = fopen(DIR_RESULTADOS "resultados.csv", "w");
    FILE *md = fopen(DIR_RESULTADOS "resultados.md", "w");

    if (!csv || !md) {
        printf("Erro: crie a pasta '%s' antes de executar.\n", DIR_RESULTADOS);
        return 1;
    }

    printf("Executando experimentos (%d repeticoes por instancia)...\n", REPETICOES);
    for (j = 0; j < 3; j++)
        for (i = 0; i < 3; i++) {
            printf("  N = %6d, ordem %-11s ... ", tamanhos[i], NOME_ORDEM[ordens[j]]);
            fflush(stdout);
            res[k] = medir(tamanhos[i], ordens[j]);
            printf("ok\n");
            k++;
        }

    fprintf(csv, "n,ordem,altura_rn,altura_abb,limite_2log2,t_ins_rn_us,t_bus_rn_us,t_rem_rn_us,"
                 "t_ins_abb_us,t_bus_abb_us,t_rem_abb_us,rotacoes,rot_por_insercao,verif_ok,verif_total\n");
    for (k = 0; k < 9; k++) {
        Resultado *r = &res[k];
        fprintf(csv, "%d,%s,%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.1f,%.4f,%d,%d\n",
                r->n, NOME_ORDEM[r->ordem], r->altura_rn, r->altura_abb, 2.0 * log2(r->n + 1.0),
                r->t_ins_rn, r->t_bus_rn, r->t_rem_rn, r->t_ins_abb, r->t_bus_abb, r->t_rem_abb,
                r->rotacoes_total, r->rot_por_insercao, r->verif_ok, r->verif_total);
        ok_total += r->verif_ok;
        verif_total += r->verif_total;
    }

    printf("\n=== Experimento 1: Altura (RN vs. ABB) ===\n");
    printf("%-12s %8s %10s %10s %12s\n", "Ordem", "N", "Altura RN", "Altura ABB", "2*log2(N+1)");
    fprintf(md, "# Resultados experimentais\n\nMedia de %d repeticoes por instancia (ABB com N = 10^5: 1 execucao). Altura em niveis (no unico = 1).\n"
                 "Na ABB, busca e remocao sao cronometradas sobre uma amostra aleatoria de ate %d chaves; na RN, sobre todas as N chaves.\n", REPETICOES, AMOSTRA_ABB);
    fprintf(md, "\n## Experimento 1 - Altura (RN vs. ABB)\n\n| Ordem | N | Altura RN | Altura ABB | 2 log2(N+1) |\n|---|---|---|---|---|\n");
    for (k = 0; k < 9; k++) {
        Resultado *r = &res[k];
        printf("%-12s %8d %10.1f %10.1f %12.1f\n", NOME_ORDEM[r->ordem], r->n, r->altura_rn, r->altura_abb, 2.0 * log2(r->n + 1.0));
        fprintf(md, "| %s | %d | %.1f | %.1f | %.1f |\n", NOME_ORDEM[r->ordem], r->n, r->altura_rn, r->altura_abb, 2.0 * log2(r->n + 1.0));
    }

    printf("\n=== Experimento 2: Tempo por operacao (us) ===\n");
    printf("%-12s %8s | %9s %9s %9s | %9s %9s %9s\n", "Ordem", "N", "Ins RN", "Bus RN", "Rem RN", "Ins ABB", "Bus ABB", "Rem ABB");
    fprintf(md, "\n## Experimento 2 - Tempo medio por operacao (us)\n\n| Ordem | N | Insercao RN | Busca RN | Remocao RN | Insercao ABB | Busca ABB | Remocao ABB |\n|---|---|---|---|---|---|---|---|\n");
    for (k = 0; k < 9; k++) {
        Resultado *r = &res[k];
        printf("%-12s %8d | %9.4f %9.4f %9.4f | %9.4f %9.4f %9.4f\n", NOME_ORDEM[r->ordem], r->n,
               r->t_ins_rn, r->t_bus_rn, r->t_rem_rn, r->t_ins_abb, r->t_bus_abb, r->t_rem_abb);
        fprintf(md, "| %s | %d | %.4f | %.4f | %.4f | %.4f | %.4f | %.4f |\n", NOME_ORDEM[r->ordem], r->n,
                r->t_ins_rn, r->t_bus_rn, r->t_rem_rn, r->t_ins_abb, r->t_bus_abb, r->t_rem_abb);
    }

    printf("\n=== Experimento 3: Rotacoes nas insercoes ===\n");
    printf("%-12s %8s %12s %14s\n", "Ordem", "N", "Rotacoes", "Rot/insercao");
    fprintf(md, "\n## Experimento 3 - Rotacoes durante as insercoes\n\n| Ordem | N | Rotacoes (total) | Rotacoes por insercao |\n|---|---|---|---|\n");
    for (k = 0; k < 9; k++) {
        Resultado *r = &res[k];
        printf("%-12s %8d %12.0f %14.4f\n", NOME_ORDEM[r->ordem], r->n, r->rotacoes_total, r->rot_por_insercao);
        fprintf(md, "| %s | %d | %.0f | %.4f |\n", NOME_ORDEM[r->ordem], r->n, r->rotacoes_total, r->rot_por_insercao);
    }

    printf("\n=== Experimento 4: Verificacao das propriedades ===\n");
    printf("Verificacoes apos insercoes, buscas, remocao de metade e remocao total.\n");
    fprintf(md, "\n## Experimento 4 - Verificacao das 5 propriedades\n\nVerificado apos as insercoes, apos as buscas, apos remover metade das chaves e apos remover todas.\n\n| Ordem | N | Verificacoes OK |\n|---|---|---|\n");
    for (k = 0; k < 9; k++) {
        Resultado *r = &res[k];
        printf("%-12s %8d %6d/%d\n", NOME_ORDEM[r->ordem], r->n, r->verif_ok, r->verif_total);
        fprintf(md, "| %s | %d | %d/%d |\n", NOME_ORDEM[r->ordem], r->n, r->verif_ok, r->verif_total);
    }
    printf("Taxa de sucesso: %d/%d = %.1f%%\n", ok_total, verif_total, 100.0 * ok_total / verif_total);
    fprintf(md, "\n**Taxa de sucesso: %d/%d = %.1f%%**\n", ok_total, verif_total, 100.0 * ok_total / verif_total);

    pers = experimento_persistencia(md);

    fclose(csv);
    fclose(md);
    printf("\nResultados gravados em %sresultados.csv e %sresultados.md\n", DIR_RESULTADOS, DIR_RESULTADOS);
    return (ok_total == verif_total && pers) ? 0 : 1;
}
