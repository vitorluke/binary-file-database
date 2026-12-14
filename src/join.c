// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#include <stdlib.h>
#include <string.h>
#include "../include/join.h"

#define TAM_CABECALHO_POPS 25
#define TAM_CABECALHO_CONECTA 17
#define DELIMITADOR '|'
#define LIXO '$'

/**
 * Descarta sequencialmente uma quantidade exata de bytes do fluxo de arquivo
 */
static int descartarBytes(FILE *fp, int qtdBytes) {
    char lixo;
    for (int i = 0; i < qtdBytes; i++) {
        if (fread(&lixo, sizeof(char), 1, fp) != 1) {
            return 0;
        }
    }
    return 1;
}

/**
 * Le uma string de tamanho variavel delimitada por '|' do arquivo binario,
 * contabilizando a quantidade exata de bytes lidos (incluindo o delimitador).
 * Caso o campo seja nulo (apenas o delimitador '|'), preenche com "NULO".
 *
 * Parametros:
 *   fp         - ponteiro para o arquivo aberto em modo leitura binaria
 *   destino    - buffer onde a string lida sera armazenada
 *   tamMax     - capacidade maxima do buffer de destino
 *   bytesLidos - ponteiro para acumular o total de bytes consumidos do arquivo
 */
static void lerCampoVariavel(FILE *fp, char *destino, int tamMax, int *bytesLidos) {
    int i = 0;
    char c;

    while (fread(&c, sizeof(char), 1, fp) == 1) {
        (*bytesLidos)++;
        if (c == DELIMITADOR) {
            break;
        }
        if (i < tamMax - 1) {
            destino[i++] = c;
        }
    }
    destino[i] = '\0';

    if (i == 0) {
        strcpy(destino, "NULO");
    }
}

/**
 * Le sequencialmente o proximo registro do arquivo binario ordenado de PoPs,
 * consumindo exatamente todos os bytes do registro (incluindo eventual lixo '$')
 * sem utilizar fseek.
 *
 * Parametros:
 *   fp  - ponteiro para o arquivo PoPs aberto em modo leitura binaria ("rb")
 *   reg - ponteiro para a estrutura RegistroPoP onde os dados serao armazenados
 *
 * Retorno:
 *   1 se a leitura foi realizada com sucesso, 0 caso contrario (EOF).
 */
static int lerProximoPoP(FILE *fp, RegistroPoP *reg) {
    char removido;
    int tamanhoRegistro;
    long encadeamentoLista;
    char sigla[2];
    int bytesLidos = 0;

    if (fread(&removido, sizeof(char), 1, fp) != 1) {
        return 0;
    }
    bytesLidos += sizeof(char);

    if (fread(&tamanhoRegistro, sizeof(int), 1, fp) != 1) {
        return 0;
    }
    bytesLidos += sizeof(int);

    fread(&encadeamentoLista, sizeof(long), 1, fp);
    bytesLidos += sizeof(long);

    fread(&reg->idPoPs, sizeof(int), 1, fp);
    bytesLidos += sizeof(int);

    fread(sigla, sizeof(char), 2, fp);
    bytesLidos += 2 * sizeof(char);

    if (sigla[0] == LIXO || sigla[0] == '\0') {
        strcpy(reg->siglaPais, "NULO");
    } else {
        reg->siglaPais[0] = sigla[0];
        reg->siglaPais[1] = (sigla[1] == LIXO) ? '\0' : sigla[1];
        reg->siglaPais[2] = '\0';
    }

    lerCampoVariavel(fp, reg->nomePoPs, sizeof(reg->nomePoPs), &bytesLidos);
    lerCampoVariavel(fp, reg->nomePais, sizeof(reg->nomePais), &bytesLidos);

    /* Consome sequencialmente eventuais bytes de lixo '$' restantes no registro */
    int bytesRestantes = tamanhoRegistro - bytesLidos;
    if (bytesRestantes > 0) {
        descartarBytes(fp, bytesRestantes);
    }

    return 1;
}

/**
 * Le sequencialmente o proximo registro de 18 bytes fixos do arquivo binario
 * ordenado de conectaPoPs sem utilizar fseek.
 *
 * Parametros:
 *   fp  - ponteiro para o arquivo conectaPoPs aberto em modo leitura binaria ("rb")
 *   reg - ponteiro para a estrutura RegistroConecta onde os dados serao armazenados
 *
 * Retorno:
 *   1 se a leitura foi realizada com sucesso, 0 caso contrario (EOF).
 */
static int lerProximoConecta(FILE *fp, RegistroConecta *reg) {
    char removido;
    int encadeamentoPilha;
    char unidade;

    if (fread(&removido, sizeof(char), 1, fp) != 1) {
        return 0;
    }

    fread(&encadeamentoPilha, sizeof(int), 1, fp);
    fread(&reg->idPoPs, sizeof(int), 1, fp);
    fread(&reg->idPoPsConectado, sizeof(int), 1, fp);
    fread(&reg->velocidade, sizeof(int), 1, fp);
    fread(&unidade, sizeof(char), 1, fp);

    if (unidade == LIXO || unidade == '\0') {
        strcpy(reg->unidadeMedida, "NULO");
    } else {
        reg->unidadeMedida[0] = unidade;
        reg->unidadeMedida[1] = '\0';
    }

    return 1;
}

/**
 * Executa a funcionalidade [16]: realiza a juncao entre PoPsOrdenado.bin e
 * conectaPoPsOrdenado.bin utilizando Sort-Merge Join sequencial (sem fseek).
 *
 * Parametros:
 *   arqPoPs    - nome do arquivo binario ordenado de PoPs
 *   campo1     - nome do campo de juncao em arqPoPs ("idPoPs")
 *   arqConecta - nome do arquivo binario ordenado de conectaPoPs
 *   campo2     - nome do campo de juncao em arqConecta ("idPoPs")
 */
void join(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2) {
    if (strcmp(campo1, "idPoPs") != 0 || strcmp(campo2, "idPoPs") != 0) {
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    FILE *fpPoPs = fopen(arqPoPs, "rb");
    FILE *fpConecta = fopen(arqConecta, "rb");

    if (fpPoPs == NULL || fpConecta == NULL) {
        if (fpPoPs != NULL) fclose(fpPoPs);
        if (fpConecta != NULL) fclose(fpConecta);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    char statusPoPs = '0';
    char statusConecta = '0';
    if (fread(&statusPoPs, sizeof(char), 1, fpPoPs) != 1 ||
        fread(&statusConecta, sizeof(char), 1, fpConecta) != 1 ||
        statusPoPs != '1' || statusConecta != '1') {
        fclose(fpPoPs);
        fclose(fpConecta);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    /* Avanca sequencialmente pelos bytes restantes dos cabecalhos (24B e 16B) */
    if (!descartarBytes(fpPoPs, TAM_CABECALHO_POPS - 1) ||
        !descartarBytes(fpConecta, TAM_CABECALHO_CONECTA - 1)) {
        fclose(fpPoPs);
        fclose(fpConecta);
        printf("Falha no processamento do arquivo.\n");
        return;
    }

    RegistroPoP regPop;
    RegistroConecta regCon;

    int temPop = lerProximoPoP(fpPoPs, &regPop);
    int temCon = lerProximoConecta(fpConecta, &regCon);
    int encontrouAlgum = 0;

    while (temPop && temCon) {
        if (regPop.idPoPs < regCon.idPoPs) {
            temPop = lerProximoPoP(fpPoPs, &regPop);
        } else if (regPop.idPoPs > regCon.idPoPs) {
            temCon = lerProximoConecta(fpConecta, &regCon);
        } else {
            encontrouAlgum = 1;

            printf("%d %s %s %s",
                   regPop.idPoPs,
                   regPop.nomePoPs,
                   regPop.nomePais,
                   regPop.siglaPais);

            while (temCon && regCon.idPoPs == regPop.idPoPs) {
                if (regCon.velocidade == -1) {
                    printf(" %d NULO %s", regCon.idPoPsConectado, regCon.unidadeMedida);
                } else {
                    printf(" %d %d %s", regCon.idPoPsConectado, regCon.velocidade, regCon.unidadeMedida);
                }

                temCon = lerProximoConecta(fpConecta, &regCon);
            }
            printf("\n");

            temPop = lerProximoPoP(fpPoPs, &regPop);
        }
    }

    if (!encontrouAlgum) {
        printf("Registro inexistente.\n");
    }

    fclose(fpPoPs);
    fclose(fpConecta);
}