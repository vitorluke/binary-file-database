// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#include "../include/register_header.h"


//Função para ler o campo de tamanho variavel delimitador por PIPE('|')
char *read_string(FILE *arquivo)
{
    char *texto = malloc(1);
    int tamanho = 0;
    int caractere;

    // Loop de leitura
    while ((caractere = fgetc(arquivo)) != '|')
    {
        texto = realloc(texto, tamanho + 2);

        texto[tamanho] = caractere;
        tamanho++;
    }

    texto[tamanho] = '\0';

    return texto;//Retorna a string no fim da função
}

//Função de leitura de cabeçalho do trabalho 1
void read_header1(Header1 *cabecalho, FILE *arquivo){
    fread(&cabecalho->status, sizeof(cabecalho->status),1,arquivo);
    fread(&cabecalho->topoPilha,sizeof(cabecalho->topoPilha),1,arquivo);
    fread(&cabecalho->proxRRN,sizeof(cabecalho->proxRRN),1,arquivo);
    fread(&cabecalho->nroRegRem,sizeof(cabecalho->nroRegRem),1,arquivo);
    fread(&cabecalho->nroPares,sizeof(cabecalho->nroPares),1,arquivo);
}

//Função de leitura de registro do trabalho 1
void read_register1(Register1 *registro, FILE *arquivo){
    fread(&registro->removido,sizeof(registro->removido),1,arquivo);
    fread(&registro->encadeamentoPilha,sizeof(registro->encadeamentoPilha),1,arquivo);
    fread(&registro->idPoPs,sizeof(registro->idPoPs),1,arquivo);
    fread(&registro->idPopsConectado,sizeof(registro->idPopsConectado),1,arquivo);
    fread(&registro->velocidade,sizeof(registro->velocidade),1,arquivo);
    fread(&registro->unidadeMedida,sizeof(registro->unidadeMedida),1,arquivo);
}









//Função de leitura de cabeçalho do trabalho 2
void read_header2(Header2 *cabecalho, FILE *arquivo)
{
    fread(&cabecalho->status, sizeof(char), 1, arquivo);
    fread(&cabecalho->topoLista, sizeof(int64_t), 1, arquivo);
    fread(&cabecalho->proxByteOffset, sizeof(int64_t), 1, arquivo);
    fread(&cabecalho->nroRegRem, sizeof(int), 1, arquivo);
    fread(&cabecalho->nroPoPs, sizeof(int), 1, arquivo);
}

//Função de leitura de registro do trabalho 2
int read_register2(Register2 *registro, FILE *arquivo)
{
    if (fread(&registro->removido, sizeof(char), 1, arquivo) != 1){
        return 0;
    }
    if (fread(&registro->tamanhoRegistro, sizeof(int), 1, arquivo) != 1){
        return 0;
    }
    //Pula o registro removido logicamente
    if(registro->removido == '1'){
        registro->nomePoPs = NULL; // Evita Segmentation Fault quando select.c chamar free_registers
        registro->nomePais = NULL;
        fseek(arquivo,registro->tamanhoRegistro - (sizeof(char) + sizeof(int)),SEEK_CUR);
        return 1;
    }
    if (fread(&registro->encadeamentoLista, sizeof(int64_t), 1, arquivo) != 1){
        return 0;
    }

    if(fread(&registro->idPoPs, sizeof(int), 1, arquivo) != 1){
        return 0;
    }
    
    if(fread(registro->siglaPais, sizeof(char), 2, arquivo) != 2){
        return 0;
    }

    // Os campos nomePoPs e nomePais são variáveis.
    // A leitura será feita até encontrar o delimitador '|'.
    registro->nomePoPs = read_string(arquivo);
    registro->nomePais = read_string(arquivo);

    // Pula eventual lixo ('$') no final do registro
    int bytesLidos = 19 + strlen(registro->nomePoPs) + 1 + strlen(registro->nomePais) + 1;
    int lixo = registro->tamanhoRegistro - bytesLidos;
    if (lixo > 0)
    {
        fseek(arquivo, lixo, SEEK_CUR);
    }

    return 1;
}


void write_header1(Header1 *cabecalho, FILE *arquivo) {
    fwrite(&cabecalho->status, sizeof(cabecalho->status), 1, arquivo);
    fwrite(&cabecalho->topoPilha, sizeof(cabecalho->topoPilha), 1, arquivo);
    fwrite(&cabecalho->proxRRN, sizeof(cabecalho->proxRRN), 1, arquivo);
    fwrite(&cabecalho->nroRegRem, sizeof(cabecalho->nroRegRem), 1, arquivo);
    fwrite(&cabecalho->nroPares, sizeof(cabecalho->nroPares), 1, arquivo);
}

void write_register1(Register1 *registro, FILE *arquivo) {
    fwrite(&registro->removido, sizeof(registro->removido), 1, arquivo);
    fwrite(&registro->encadeamentoPilha, sizeof(registro->encadeamentoPilha), 1, arquivo);
    fwrite(&registro->idPoPs, sizeof(registro->idPoPs), 1, arquivo);
    fwrite(&registro->idPopsConectado, sizeof(registro->idPopsConectado), 1, arquivo);
    fwrite(&registro->velocidade, sizeof(registro->velocidade), 1, arquivo);
    fwrite(&registro->unidadeMedida, sizeof(registro->unidadeMedida), 1, arquivo);
}

void write_header2(Header2 *cabecalho, FILE *arquivo) {
    fwrite(&cabecalho->status, sizeof(char), 1, arquivo);
    fwrite(&cabecalho->topoLista, sizeof(int64_t), 1, arquivo);
    fwrite(&cabecalho->proxByteOffset, sizeof(int64_t), 1, arquivo);
    fwrite(&cabecalho->nroRegRem, sizeof(int), 1, arquivo);
    fwrite(&cabecalho->nroPoPs, sizeof(int), 1, arquivo);
}

void write_register2(Register2 *registro, FILE *arquivo) {
    char delimitador = '|';
    size_t tamNomePoPs = (registro->nomePoPs != NULL) ? strlen(registro->nomePoPs) : 0;
    size_t tamNomePais = (registro->nomePais != NULL) ? strlen(registro->nomePais) : 0;

    fwrite(&registro->removido, sizeof(char), 1, arquivo);
    fwrite(&registro->tamanhoRegistro, sizeof(int), 1, arquivo);
    fwrite(&registro->encadeamentoLista, sizeof(int64_t), 1, arquivo);
    fwrite(&registro->idPoPs, sizeof(int), 1, arquivo);
    fwrite(registro->siglaPais, sizeof(char), 2, arquivo);

    if (tamNomePoPs > 0)
        fwrite(registro->nomePoPs, sizeof(char), tamNomePoPs, arquivo);
    fwrite(&delimitador, sizeof(char), 1, arquivo);

    if (tamNomePais > 0)
        fwrite(registro->nomePais, sizeof(char), tamNomePais, arquivo);
    fwrite(&delimitador, sizeof(char), 1, arquivo);
}
