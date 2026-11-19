#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include "rubronegra.h"

enum {
    PERS_OK = 0,
    PERS_ERRO_ABRIR,
    PERS_ERRO_ESCRITA,
    PERS_ERRO_FORMATO,
    PERS_SEM_MEMORIA
};

int rn_salvar(const ArvoreRN *t, const char *nome_arquivo);

int rn_carregar(ArvoreRN *t, const char *nome_arquivo);

const char *pers_mensagem_erro(int codigo);

#endif
