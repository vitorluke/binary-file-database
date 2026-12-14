// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#ifndef REGISTER_HEADER_H
#define REGISTER_HEADER_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "fornecidas.h"

//Struct do Cabeçalho do trabalho 1
typedef struct {
    char status;
    int topoPilha;
    int proxRRN;
    int nroRegRem;
    int nroPares;
} Header1;
//Struct do Registro do trabalho 1
typedef struct {
    char removido;
    int encadeamentoPilha;
    int idPoPs;
    int idPopsConectado;
    int velocidade;
    char unidadeMedida;
} Register1;

// Struct do cabeçalho do arquivo PoPs do trabalho 2
typedef struct {
    char status;
    int64_t topoLista;// O Tipo int64_t é um tipo de dado inteiro
    // que possui exatamente 64bits de tamanho, ou seja, 8 bytes
    int64_t proxByteOffset;
    int nroRegRem;
    int nroPoPs;
} Header2;

// Struct de um registro do arquivo PoPs do trabalho 2
typedef struct {
    char removido;
    int tamanhoRegistro;
    int64_t encadeamentoLista;

    int idPoPs;
    char siglaPais[2];

    char *nomePoPs;
    char *nomePais;
} Register2;

void read_header1(Header1 *cabecalho, FILE *arquivo);
void read_register1(Register1 *registro, FILE *arquivo);

void read_header2(Header2 *cabecalho, FILE *arquivo);
int read_register2(Register2 *registro, FILE *arquivo);

void write_header1(Header1 *cabecalho, FILE *arquivo);
void write_register1(Register1 *registro, FILE *arquivo);

void write_header2(Header2 *cabecalho, FILE *arquivo);
void write_register2(Register2 *registro, FILE *arquivo);

#endif
