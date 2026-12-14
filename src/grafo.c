// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/grafo.h"

#define FATOR_GBPS_MBPS 1024.0
#define LIXO '$'


static char *normalizar_texto(char *texto) {
    if (texto == NULL || texto[0] == '\0') {
        free(texto);
        char *nulo = malloc(5 * sizeof(char));
        if (nulo != NULL) {
            strcpy(nulo, "NULO");
        }
        return nulo;
    }
    return texto;
}


// Converte a velocidade para Gbps conforme especificação
static int converter_para_gbps(int velocidade, char unidade, double *velGbps) {
    if (velocidade == -1 || unidade == LIXO || unidade == '\0') {
        return 0;
    }

    if (unidade == 'M' || unidade == 'm') {
        *velGbps = (double)velocidade / FATOR_GBPS_MBPS;
        return 1;
    }

    if (unidade == 'G' || unidade == 'g') {
        *velGbps = (double)velocidade;
        return 1;
    }

    return 0;
}


// Insere uma aresta na lista de adjacências do vértice mantendo a ordenação crescente por idPoPsConectado e evitando duplicatas. 
static int inserir_aresta_ordenada(Vertice *v, int idDestino, double velocidadeGbps) {
    Aresta *ant = NULL;
    Aresta *atual = v->adj;

    while (atual != NULL && atual->idPoPsConectado < idDestino) {
        ant = atual;
        atual = atual->prox;
    }

    // Evita inserir aresta duplicada caso ambos os sentidos existam no arquivo
    if (atual != NULL && atual->idPoPsConectado == idDestino) {
        return 1;
    }

    Aresta *nova = malloc(sizeof(Aresta));
    if (nova == NULL) {
        return 0;
    }

    nova->idPoPsConectado = idDestino;
    nova->velocidadeGbps = velocidadeGbps;
    nova->prox = atual;

    if (ant == NULL) {
        v->adj = nova;
    } else {
        ant->prox = nova;
    }

    return 1;
}



// Realiza busca binária no vetor de vértices (ordenado por idPoPs).
// Retorna o índice no vetor ou -1 se não encontrado.
int buscar_indice_vertice(const Grafo *g, int idPoPs) {
    int esq = 0;
    int dir = g->numVertices - 1;

    while (esq <= dir) {
        int meio = esq + (dir - esq) / 2;
        if (g->vertices[meio].idPoPs == idPoPs) {
            return meio;
        }
        if (g->vertices[meio].idPoPs < idPoPs) {
            esq = meio + 1;
        } else {
            dir = meio - 1;
        }
    }

    return -1;
}


// Libera toda a memória de vértices, strings e listas de adjacências.
void destruir_grafo(Grafo *g) {
    if (g == NULL) return;

    for (int i = 0; i < g->numVertices; i++) {
        free(g->vertices[i].nomePoPs);
        free(g->vertices[i].nomePais);

        Aresta *atual = g->vertices[i].adj;
        while (atual != NULL) {
            Aresta *prox = atual->prox;
            free(atual);
            atual = prox;
        }
    }

    free(g->vertices);
    free(g);
}


// Le PoPsOrdenado.bin e conectaPoPsOrdenado.bin e constrói o grafo não direcionado ponderado em memória primária.
Grafo *construir_grafo(const char *arqPoPs, const char *campo1,
                       const char *arqConecta, const char *campo2) {
    if (strcmp(campo1, "idPoPs") != 0 || strcmp(campo2, "idPoPs") != 0) {
        return NULL;
    }

    FILE *fpPoPs = fopen(arqPoPs, "rb");
    FILE *fpConecta = fopen(arqConecta, "rb");

    if (fpPoPs == NULL || fpConecta == NULL) {
        if (fpPoPs != NULL) fclose(fpPoPs);
        if (fpConecta != NULL) fclose(fpConecta);
        return NULL;
    }

    Header2 cabPoPs;
    Header1 cabConecta;
    read_header2(&cabPoPs, fpPoPs);
    read_header1(&cabConecta, fpConecta);

    if (cabPoPs.status != '1' || cabConecta.status != '1') {
        fclose(fpPoPs);
        fclose(fpConecta);
        return NULL;
    }

    Grafo *g = malloc(sizeof(Grafo));
    if (g == NULL) {
        fclose(fpPoPs);
        fclose(fpConecta);
        return NULL;
    }

    g->capacidade = (cabPoPs.nroPoPs > 0) ? cabPoPs.nroPoPs : 16;
    g->numVertices = 0;
    g->vertices = malloc((size_t)g->capacidade * sizeof(Vertice));

    if (g->vertices == NULL) {
        free(g);
        fclose(fpPoPs);
        fclose(fpConecta);
        return NULL;
    }

    // Carrega os vértices de PoPsOrdenado.bin já ordenados por idPoPs
    Register2 regPop;
    while (read_register2(&regPop, fpPoPs)) {
        if (regPop.removido == '1') {
            continue;
        }
        if (regPop.idPoPs == -1) {
            free(regPop.nomePoPs);
            free(regPop.nomePais);
            continue;
        }

        if (g->numVertices == g->capacidade) {
            int novaCap = g->capacidade * 2;
            Vertice *novoVet = realloc(g->vertices, (size_t)novaCap * sizeof(Vertice));
            if (novoVet == NULL) {
                free(regPop.nomePoPs);
                free(regPop.nomePais);
                destruir_grafo(g);
                fclose(fpPoPs);
                fclose(fpConecta);
                return NULL;
            }
            g->vertices = novoVet;
            g->capacidade = novaCap;
        }

        Vertice *v = &g->vertices[g->numVertices];
        v->idPoPs = regPop.idPoPs;
        v->nomePoPs = normalizar_texto(regPop.nomePoPs);
        v->nomePais = normalizar_texto(regPop.nomePais);

        if (regPop.siglaPais[0] == LIXO || regPop.siglaPais[0] == '\0') {
            strcpy(v->siglaPais, "NULO");
        } else {
            v->siglaPais[0] = regPop.siglaPais[0];
            v->siglaPais[1] = (regPop.siglaPais[1] == LIXO) ? '\0' : regPop.siglaPais[1];
            v->siglaPais[2] = '\0';
        }

        v->adj = NULL;
        g->numVertices++;
    }

    // Carrega as arestas de conectaPoPsOrdenado.bin grafo não direcionado
    for (int i = 0; i < cabConecta.proxRRN; i++) {
        Register1 regCon;
        read_register1(&regCon, fpConecta);

        if (regCon.removido == '1') {
            continue;
        }

        if (regCon.idPoPs == -1 || regCon.idPopsConectado == -1) {
            continue;
        }

        double velGbps = 0.0;
        if (!converter_para_gbps(regCon.velocidade, regCon.unidadeMedida, &velGbps)) {
            continue;
        }

        int idxOrigem = buscar_indice_vertice(g, regCon.idPoPs);
        int idxDestino = buscar_indice_vertice(g, regCon.idPopsConectado);

        // Insere nos dois sentidos por se tratar de grafo não direcionado
        if (idxOrigem != -1 && idxDestino != -1) {
            inserir_aresta_ordenada(&g->vertices[idxOrigem], regCon.idPopsConectado, velGbps);
            if (idxOrigem != idxDestino) {
                inserir_aresta_ordenada(&g->vertices[idxDestino], regCon.idPoPs, velGbps);
            }
        }
    }

    fclose(fpPoPs);
    fclose(fpConecta);
    return g;
}


void grafo(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2) {
    Grafo *g = construir_grafo(arqPoPs, campo1, arqConecta, campo2);

    if (g == NULL) {
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    for (int i = 0; i < g->numVertices; i++) {
        Vertice *v = &g->vertices[i];

        // Exibe apenas vértices que possuem pelo menos uma aresta adjacente
        if (v->adj == NULL) {
            continue;
        }

        printf("%d %s %s %s", v->idPoPs, v->nomePoPs, v->nomePais, v->siglaPais);

        for (Aresta *a = v->adj; a != NULL; a = a->prox) {
            long long velMbps = (long long)(a->velocidadeGbps * FATOR_GBPS_MBPS + 0.5);
            printf(" %d %lld Mbps", a->idPoPsConectado, velMbps);
        }
        printf("\n");
    }

    destruir_grafo(g);
}