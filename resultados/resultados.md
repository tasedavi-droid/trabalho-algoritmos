# Resultados experimentais

Media de 3 repeticoes por instancia (ABB com N = 10^5: 1 execucao). Altura em niveis (no unico = 1).
Na ABB, busca e remocao sao cronometradas sobre uma amostra aleatoria de ate 5000 chaves; na RN, sobre todas as N chaves.

## Experimento 1 - Altura (RN vs. ABB)

| Ordem | N | Altura RN | Altura ABB | 2 log2(N+1) |
|---|---|---|---|---|
| crescente | 1000 | 17.0 | 1000.0 | 19.9 |
| crescente | 10000 | 24.0 | 10000.0 | 26.6 |
| crescente | 100000 | 31.0 | 100000.0 | 33.2 |
| decrescente | 1000 | 17.0 | 1000.0 | 19.9 |
| decrescente | 10000 | 24.0 | 10000.0 | 26.6 |
| decrescente | 100000 | 31.0 | 100000.0 | 33.2 |
| aleatoria | 1000 | 12.0 | 22.0 | 19.9 |
| aleatoria | 10000 | 16.3 | 33.3 | 26.6 |
| aleatoria | 100000 | 20.3 | 40.0 | 33.2 |

## Experimento 2 - Tempo medio por operacao (us)

| Ordem | N | Insercao RN | Busca RN | Remocao RN | Insercao ABB | Busca ABB | Remocao ABB |
|---|---|---|---|---|---|---|---|
| crescente | 1000 | 0.1182 | 0.0269 | 0.0931 | 1.1200 | 1.0642 | 0.6190 |
| crescente | 10000 | 0.1235 | 0.0432 | 0.1103 | 12.6276 | 12.6592 | 10.2490 |
| crescente | 100000 | 0.1507 | 0.3664 | 0.6438 | 151.1335 | 159.4072 | 141.4656 |
| decrescente | 1000 | 0.1192 | 0.0291 | 0.1298 | 1.3065 | 1.1462 | 0.6841 |
| decrescente | 10000 | 0.1188 | 0.0518 | 0.1365 | 12.2678 | 12.0282 | 9.6268 |
| decrescente | 100000 | 0.1242 | 0.1982 | 0.3707 | 155.7099 | 141.0666 | 156.1995 |
| aleatoria | 1000 | 0.1004 | 0.0218 | 0.1048 | 0.0868 | 0.0329 | 0.0715 |
| aleatoria | 10000 | 0.1320 | 0.0448 | 0.1192 | 0.1085 | 0.0589 | 0.1045 |
| aleatoria | 100000 | 0.3291 | 0.2096 | 0.4967 | 0.2160 | 0.3618 | 0.4258 |

## Experimento 3 - Rotacoes durante as insercoes

| Ordem | N | Rotacoes (total) | Rotacoes por insercao |
|---|---|---|---|
| crescente | 1000 | 983 | 0.9830 |
| crescente | 10000 | 9976 | 0.9976 |
| crescente | 100000 | 99969 | 0.9997 |
| decrescente | 1000 | 983 | 0.9830 |
| decrescente | 10000 | 9976 | 0.9976 |
| decrescente | 100000 | 99969 | 0.9997 |
| aleatoria | 1000 | 576 | 0.5760 |
| aleatoria | 10000 | 5793 | 0.5793 |
| aleatoria | 100000 | 58164 | 0.5816 |

## Experimento 4 - Verificacao das 5 propriedades

Verificado apos as insercoes, apos as buscas, apos remover metade das chaves e apos remover todas.

| Ordem | N | Verificacoes OK |
|---|---|---|
| crescente | 1000 | 12/12 |
| crescente | 10000 | 12/12 |
| crescente | 100000 | 12/12 |
| decrescente | 1000 | 12/12 |
| decrescente | 10000 | 12/12 |
| decrescente | 100000 | 12/12 |
| aleatoria | 1000 | 12/12 |
| aleatoria | 10000 | 12/12 |
| aleatoria | 100000 | 12/12 |

**Taxa de sucesso: 108/108 = 100.0%**

## Experimento 5 - Persistencia (N = 10000)

| Item | Original | Carregada |
|---|---|---|
| Numero de nos | 10000 | 10000 |
| Altura | 16 | 16 |
| Nos vermelhos | 4879 | 4879 |
| Mesma em-ordem | - | sim |
| Mesma pre-ordem e cores | - | sim |
| 5 propriedades validas | sim | sim |

Tamanho do arquivo: 120004 bytes ((3N+1) x 4 bytes = 120004).
