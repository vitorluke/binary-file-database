
#ifndef JOIN_H
#define JOIN_H

#include <stdio.h>

/* Estrutura representando um registro logico do arquivo PoPs (TP2) */
typedef struct {
    int idPoPs;
    char nomePoPs[100];
    char nomePais[100];
    char siglaPais[10];
} RegistroPoP;

/* Estrutura representando um registro logico do arquivo conectaPoPs (TP1) */
typedef struct {
    int idPoPs;
    int idPoPsConectado;
    int velocidade;
    char unidadeMedida[10];
} RegistroConecta;

/**
 * Executa a funcionalidade [16]: realiza a juncao (Sort-Merge Join) entre os
 * arquivos binarios ordenados PoPs e conectaPoPs pelo campo idPoPs.
 *
 * Parametros:
 *   arqPoPs    - nome do arquivo binario ordenado de PoPs
 *   campo1     - nome do campo de juncao em arqPoPs ("idPoPs")
 *   arqConecta - nome do arquivo binario ordenado de conectaPoPs
 *   campo2     - nome do campo de juncao em arqConecta ("idPoPs")
 */
void join(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2);

#endif