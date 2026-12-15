// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "../include/order.h"
#include "../include/join.h"
#include "../include/grafo.h"

#define BUFFER 512

int main()
{
    char buffer[BUFFER];
    char arquivoEntrada1[BUFFER];
    char arquivoEntrada2[BUFFER];
    char arquivoOrdenado[BUFFER];
    char nomeCampo1[BUFFER];
    char nomeCampo2[BUFFER];
    int func_option, tipoArquivo, n;

    // Lê a linha de comando inicial da entrada padrão
    if (fgets(buffer, sizeof(buffer), stdin) == NULL)
        return 0;

    // Remove quebras de linha (\n, \r) do final da string
    for (int i = 0; buffer[i] != '\0'; i++)
        if (buffer[i] < 32)
            buffer[i] = '\0';

    sscanf(buffer, "%d", &func_option);

    switch (func_option)
    {
        case 15: // 15 arquivoEntrada.bin tipoArquivo arquivoOrdenado.bin n
            sscanf(buffer, "%d %s %d %s %d", &func_option, arquivoEntrada1, &tipoArquivo, arquivoOrdenado, &n);
            order(arquivoEntrada1, tipoArquivo, arquivoOrdenado, n);
            break;

        case 16: // 16 arquivoEntrada1.bin nomeCampo1 arquivoEntrada2.bin nomeCampo2
            sscanf(buffer, "%d %s %s %s %s", &func_option, arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2);
            join(arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2);
            break;

        case 17: // 17 arquivoEntrada1.bin nomeCampo1 arquivoEntrada2.bin nomeCampo2
            sscanf(buffer, "%d %s %s %s %s", &func_option, arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2);
            grafo(arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2);
            break;

        case 18: // 18 arquivoEntrada1.bin nomeCampo1 arquivoEntrada2.bin nomeCampo2
            sscanf(buffer, "%d %s %s %s %s", &func_option, arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2);
            contaCiclo(arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2);
            break;

        case 19:
            sscanf(buffer, "%d %s %s %s %s %d", &func_option, arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2, &n);
            fluxoMaximo(arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2, n);
            break;

        case 20:
            sscanf(buffer, "%d %s %s %s %s %d", &func_option, arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2, &n);
            caminhoMinimoParada(arquivoEntrada1, nomeCampo1, arquivoEntrada2, nomeCampo2, n);


            break;

        default:
            printf("Falha no processamento do arquivo.\n");
            break;
    }

    return 0;
}