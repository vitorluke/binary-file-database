// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#include "../include/order.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define TAM_HEADER2 25
#define TAM_FIXO_REG2 19

// Guarda os campos de ordenação já na ordem de prioridade (0 = primeiro critério)
typedef struct {
    char **campos;
    int nCampos;
} ContextoOrdenacao;

typedef int (*ComparadorFn)(const void *a, const void *b, const ContextoOrdenacao *ctx);


// Valores não nulos vêm antes de nulos (-1)
static int compara_int(int a, int b) {
    int nuloA = (a == -1);
    int nuloB = (b == -1);

    if (nuloA && nuloB) return 0;
    if (nuloA) return 1;
    if (nuloB) return -1;

    return (a > b) - (a < b);
}

// Para campos de 1 char, considerando '$' ou '\0' como nulo
static int compara_char(char a, char b) {
    int nuloA = (a == '$' || a == '\0');
    int nuloB = (b == '$' || b == '\0');

    if (nuloA && nuloB) return 0;
    if (nuloA) return 1;
    if (nuloB) return -1;

    return ((unsigned char)a > (unsigned char)b) - ((unsigned char)a < (unsigned char)b);
}

// Para siglaPais
static int compara_sigla(const char a[2], const char b[2]) {
    int nuloA = (a[0] == '$' || a[0] == '\0');
    int nuloB = (b[0] == '$' || b[0] == '\0');

    if (nuloA && nuloB) return 0;
    if (nuloA) return 1;
    if (nuloB) return -1;

    return strncmp(a, b, 2);
}

// Para campos de texto variáveis (nomePoPs, nomePais)
static int compara_texto(const char *a, const char *b) {
    int nuloA = (a == NULL || a[0] == '\0' || a[0] == '$');
    int nuloB = (b == NULL || b[0] == '\0' || b[0] == '$');

    if (nuloA && nuloB) return 0;
    if (nuloA) return 1;
    if (nuloB) return -1;

    return strcmp(a, b);
}

// Comparador para registros do Trabalho 1
static int compara_register1(const void *a, const void *b, const ContextoOrdenacao *ctx) {
    const Register1 *r1 = (const Register1 *)a;
    const Register1 *r2 = (const Register1 *)b;

    for (int i = 0; i < ctx->nCampos; i++) {
        int res = 0;

        if (strcmp(ctx->campos[i], "idPoPs") == 0) {
            res = compara_int(r1->idPoPs, r2->idPoPs);
        } else if (strcmp(ctx->campos[i], "idPoPsConectado") == 0) {
            // Mantendo o nome exato do campo da sua struct
            res = compara_int(r1->idPopsConectado, r2->idPopsConectado);
        } else if (strcmp(ctx->campos[i], "velocidade") == 0) {
            res = compara_int(r1->velocidade, r2->velocidade);
        } else if (strcmp(ctx->campos[i], "unidadeMedida") == 0) {
            res = compara_char(r1->unidadeMedida, r2->unidadeMedida);
        }

        if (res != 0) return res;
    }

    return 0;
}

// Comparador para registros do Trabalho 2
static int compara_register2(const void *a, const void *b, const ContextoOrdenacao *ctx) {
    const Register2 *r1 = (const Register2 *)a;
    const Register2 *r2 = (const Register2 *)b;

    for (int i = 0; i < ctx->nCampos; i++) {
        int res = 0;

        if (strcmp(ctx->campos[i], "idPoPs") == 0) {
            res = compara_int(r1->idPoPs, r2->idPoPs);
        } else if (strcmp(ctx->campos[i], "siglaPais") == 0) {
            res = compara_sigla(r1->siglaPais, r2->siglaPais);
        } else if (strcmp(ctx->campos[i], "nomePoPs") == 0) {
            res = compara_texto(r1->nomePoPs, r2->nomePoPs);
        } else if (strcmp(ctx->campos[i], "nomePais") == 0) {
            res = compara_texto(r1->nomePais, r2->nomePais);
        }

        if (res != 0) return res;
    }

    return 0;
}

// Merge sort a partir daqui

static void merge(void *vet, void *aux, size_t tamElem, int esq, int meio, int dir,
                  ComparadorFn cmp, const ContextoOrdenacao *ctx) {
    unsigned char *v = (unsigned char *)vet;
    unsigned char *a = (unsigned char *)aux;

    int i = esq, j = meio + 1, k = esq;

    while (i <= meio && j <= dir) {
        if (cmp(v + i * tamElem, v + j * tamElem, ctx) <= 0) {
            memcpy(a + k * tamElem, v + i * tamElem, tamElem);
            i++;
        } else {
            memcpy(a + k * tamElem, v + j * tamElem, tamElem);
            j++;
        }
        k++;
    }

    while (i <= meio) {
        memcpy(a + k * tamElem, v + i * tamElem, tamElem);
        i++;
        k++;
    }

    while (j <= dir) {
        memcpy(a + k * tamElem, v + j * tamElem, tamElem);
        j++;
        k++;
    }

    memcpy(v + esq * tamElem, a + esq * tamElem, (size_t)(dir - esq + 1) * tamElem);
}

static void merge_sort_rec(void *vet, void *aux, size_t tamElem, int esq, int dir,
                           ComparadorFn cmp, const ContextoOrdenacao *ctx) {
    if (esq >= dir) return;

    int meio = esq + (dir - esq) / 2;
    merge_sort_rec(vet, aux, tamElem, esq, meio, cmp, ctx);
    merge_sort_rec(vet, aux, tamElem, meio + 1, dir, cmp, ctx);
    merge(vet, aux, tamElem, esq, meio, dir, cmp, ctx);
}

static void merge_sort(void *vet, size_t qtd, size_t tamElem,
                       ComparadorFn cmp, const ContextoOrdenacao *ctx) {
    if (qtd <= 1) return;

    void *aux = malloc(qtd * tamElem);
    if (aux == NULL) return;

    merge_sort_rec(vet, aux, tamElem, 0, (int)qtd - 1, cmp, ctx);
    free(aux);
}


// Leitura dos criterios

int ler_criterios(ContextoOrdenacao *ctx, int n) {
    ctx->nCampos = n;
    ctx->campos = calloc((size_t)n, sizeof(char *));
    if (ctx->campos == NULL) return 0;

    char linha[128];
    for (int i = 0; i < n; i++) {
        if (fgets(linha, sizeof(linha), stdin) == NULL) return 0;

        int m;
        char nomeCampo[64];
        if (sscanf(linha, "%d %63s", &m, nomeCampo) != 2) return 0;

        if (m < 1 || m > n) return 0;

        ctx->campos[m - 1] = malloc(strlen(nomeCampo) + 1);
        if (ctx->campos[m - 1] == NULL) return 0;
        strcpy(ctx->campos[m - 1], nomeCampo);
    }

    return 1;
}

void liberar_criterios(ContextoOrdenacao *ctx) {
    if (ctx->campos == NULL) return;
    for (int i = 0; i < ctx->nCampos; i++) {
        free(ctx->campos[i]);
    }
    free(ctx->campos);
}

//A chamada da funcionalidade em si
void order(char *arquivoEntrada1, int tipoArquivo, char *arquivoOrdenado, int n) {
    FILE *arquivo = fopen(arquivoEntrada1, "rb");
    if (arquivo == NULL) {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    ContextoOrdenacao ctx = {NULL, 0};
    if (!ler_criterios(&ctx, n)) {
        fclose(arquivo);
        liberar_criterios(&ctx);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    if (tipoArquivo == 1) { // Formato do Trabalho 1
        Header1 cabecalho;
        read_header1(&cabecalho, arquivo);

        if (cabecalho.status == '0') {
            fclose(arquivo);
            liberar_criterios(&ctx);
            printf("Falha no processamento do arquivo.\n");
            return;
        }

        Register1 *registros = NULL;
        int qtdAtivos = 0;

        if (cabecalho.proxRRN > 0) {
            registros = malloc((size_t)cabecalho.proxRRN * sizeof(Register1));
            for (int i = 0; i < cabecalho.proxRRN; i++) {
                Register1 temp;
                read_register1(&temp, arquivo);
                if (temp.removido == '0') {
                    temp.encadeamentoPilha = -1;
                    registros[qtdAtivos++] = temp;
                }
            }
        }
        fclose(arquivo);

        merge_sort(registros, (size_t)qtdAtivos, sizeof(Register1), compara_register1, &ctx);

        FILE *saida = fopen(arquivoOrdenado, "wb");
        if (saida == NULL) {
            free(registros);
            liberar_criterios(&ctx);
            printf("Falha no processamento do arquivo.\n");
            return;
        }

        Header1 cabSaida;
        cabSaida.status = '0';
        cabSaida.topoPilha = -1;
        cabSaida.proxRRN = qtdAtivos;
        cabSaida.nroRegRem = 0;
        cabSaida.nroPares = cabecalho.nroPares;

        write_header1(&cabSaida, saida);

        for (int i = 0; i < qtdAtivos; i++) {
            write_register1(&registros[i], saida);
        }

        cabSaida.status = '1';
        fseek(saida, 0, SEEK_SET);
        write_header1(&cabSaida, saida);

        fclose(saida);
        free(registros);
        liberar_criterios(&ctx);

        BinarioNaTela(arquivoOrdenado);
    }
    else if (tipoArquivo == 2) { // Formato do Trabalho 2
        Header2 cabecalho;
        read_header2(&cabecalho, arquivo);

        if (cabecalho.status == '0') {
            fclose(arquivo);
            liberar_criterios(&ctx);
            printf("Falha no processamento do arquivo.\n");
            return;
        }

        int capacidade = (cabecalho.nroPoPs > 0) ? cabecalho.nroPoPs : 16;
        int qtdAtivos = 0;
        Register2 *registros = malloc((size_t)capacidade * sizeof(Register2));

        Register2 temp;
        while (read_register2(&temp, arquivo)) {
            if (temp.removido == '0') {
                if (qtdAtivos == capacidade) {
                    capacidade *= 2;
                    registros = realloc(registros, (size_t)capacidade * sizeof(Register2));
                }
                registros[qtdAtivos++] = temp;
            }
        }
        fclose(arquivo);

        merge_sort(registros, (size_t)qtdAtivos, sizeof(Register2), compara_register2, &ctx);

        FILE *saida = fopen(arquivoOrdenado, "wb");
        if (saida == NULL) {
            for (int i = 0; i < qtdAtivos; i++) {
                free(registros[i].nomePoPs);
                free(registros[i].nomePais);
            }
            free(registros);
            liberar_criterios(&ctx);
            printf("Falha no processamento do arquivo.\n");
            return;
        }

        Header2 cabSaida;
        cabSaida.status = '0';
        cabSaida.topoLista = -1;
        cabSaida.proxByteOffset = TAM_HEADER2;
        cabSaida.nroRegRem = 0;
        cabSaida.nroPoPs = qtdAtivos;

        write_header2(&cabSaida, saida);

        int64_t byteOffset = TAM_HEADER2;
        for (int i = 0; i < qtdAtivos; i++) {
            size_t tamPoP = (registros[i].nomePoPs != NULL) ? strlen(registros[i].nomePoPs) : 0;
            size_t tamPais = (registros[i].nomePais != NULL) ? strlen(registros[i].nomePais) : 0;

            registros[i].removido = '0';
            registros[i].encadeamentoLista = -1;
            // Recalcula o tamanho exato sem o lixo ('$') do arquivo original
            registros[i].tamanhoRegistro = TAM_FIXO_REG2 + (int)tamPoP + 1 + (int)tamPais + 1;

            write_register2(&registros[i], saida);
            byteOffset += registros[i].tamanhoRegistro;
        }

        cabSaida.status = '1';
        cabSaida.proxByteOffset = byteOffset;
        fseek(saida, 0, SEEK_SET);
        write_header2(&cabSaida, saida);

        fclose(saida);

        for (int i = 0; i < qtdAtivos; i++) {
            free(registros[i].nomePoPs);
            free(registros[i].nomePais);
        }
        free(registros);
        liberar_criterios(&ctx);

        BinarioNaTela(arquivoOrdenado);
    }
    else {
        fclose(arquivo);
        liberar_criterios(&ctx);
        printf("Falha no processamento do arquivo.\n");
    }
}