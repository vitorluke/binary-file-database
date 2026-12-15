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




/* ======================== FUNCIONALIDADE contaCiclo ================================= */


//Converte as listas de adjacências (baseadas em idPoPs) para listas de índices do vetor de vértices
static int montar_adjacencia_indices(const Grafo *g, int ***adjOut, int **grauOut) {
    int n = g->numVertices;
    int **adj = calloc((size_t)n, sizeof(int *));
    int *grau = calloc((size_t)n, sizeof(int));

    if (adj == NULL || grau == NULL) {
        free(adj);
        free(grau);
        return 0;
    }

    for (int i = 0; i < n; i++) {
        int cont = 0;
        for (Aresta *a = g->vertices[i].adj; a != NULL; a = a->prox) {
            int vizIdx = buscar_indice_vertice(g, a->idPoPsConectado);
            if (vizIdx != -1 && vizIdx != i) {
                cont++;
            }
        }

        grau[i] = cont;
        if (cont > 0) {
            adj[i] = malloc((size_t)cont * sizeof(int));
            if (adj[i] == NULL) {
                for (int k = 0; k < i; k++) free(adj[k]);
                free(adj);
                free(grau);
                return 0;
            }

            int pos = 0;
            for (Aresta *a = g->vertices[i].adj; a != NULL; a = a->prox) {
                int vizIdx = buscar_indice_vertice(g, a->idPoPsConectado);
                if (vizIdx != -1 && vizIdx != i) {
                    adj[i][pos++] = vizIdx;
                }
            }
        }
    }

    *adjOut = adj;
    *grauOut = grau;
    return 1;
}

// Calcula o 2-core do grafo removendo iterativamente vértices com grau < 2
static unsigned char *calcular_dois_core(int n, int **adj, const int *grau) {
    unsigned char *ativo = malloc((size_t)n * sizeof(unsigned char));
    int *grauAtivo = malloc((size_t)n * sizeof(int));
    int *fila = malloc((size_t)n * sizeof(int));

    if (ativo == NULL || grauAtivo == NULL || fila == NULL) {
        free(ativo);
        free(grauAtivo);
        free(fila);
        return NULL;
    }

    int ini = 0, fim = 0;
    for (int i = 0; i < n; i++) {
        grauAtivo[i] = grau[i];
        if (grauAtivo[i] < 2) {
            ativo[i] = 0;
            fila[fim++] = i;
        } else {
            ativo[i] = 1;
        }
    }

    while (ini < fim) {
        int u = fila[ini++];
        for (int i = 0; i < grau[u]; i++) {
            int v = adj[u][i];
            if (ativo[v]) {
                grauAtivo[v]--;
                if (grauAtivo[v] < 2) {
                    ativo[v] = 0;
                    fila[fim++] = v;
                }
            }
        }
    }

    free(grauAtivo);
    free(fila);
    return ativo;
}


// Busca em profundidade com backtracking para enumerar todos os ciclos simples cujo menor índice de vértice seja 'inicio'.
static void dfs_ciclos_simples(int **adj, const int *grau, const unsigned char *ativo,
            unsigned char *visitado, int inicio, int atual, int profundidade, long long *totalCiclos) {
    for (int i = 0; i < grau[atual]; i++) {
        int viz = adj[atual][i];

        // Descarta vértices fora do 2-core ou com índice menor que a origem
        if (!ativo[viz] || viz < inicio) {
            continue;
        }

        if (viz == inicio) {
            // Exige ao menos 3 vértices para não contar ida e volta na mesma aresta
            if (profundidade >= 3) {
                (*totalCiclos)++;
            }
        } else if (!visitado[viz]) {
            visitado[viz] = 1;
            dfs_ciclos_simples(adj, grau, ativo, visitado, inicio, viz, profundidade + 1, totalCiclos);
            visitado[viz] = 0;
        }
    }
}


// Executa a funcionalidade [18]: determina e exibe a quantidade de ciclos simples existentes no grafo não direcionado.
void contaCiclo(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2) {
    Grafo *g = construir_grafo(arqPoPs, campo1, arqConecta, campo2);

    if (g == NULL) {
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    int n = g->numVertices;
    if (n < 3) {
        printf("Quantidade de ciclos: 0\n");
        destruir_grafo(g);
        return;
    }

    int **adj = NULL;
    int *grau = NULL;
    if (!montar_adjacencia_indices(g, &adj, &grau)) {
        destruir_grafo(g);
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    unsigned char *ativo = calcular_dois_core(n, adj, grau);
    unsigned char *visitado = calloc((size_t)n, sizeof(unsigned char));

    if (ativo == NULL || visitado == NULL) {
        for (int i = 0; i < n; i++) free(adj[i]);
        free(adj);
        free(grau);
        free(ativo);
        free(visitado);
        destruir_grafo(g);
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    long long totalCiclos = 0;
    for (int inicio = 0; inicio < n; inicio++) {
        if (!ativo[inicio]) {
            continue;
        }

        visitado[inicio] = 1;
        dfs_ciclos_simples(adj, grau, ativo, visitado, inicio, inicio, 1, &totalCiclos);
        visitado[inicio] = 0;
    }

    // Cada ciclo simples em grafo não direcionado é percorrido nos 2 sentidos
    printf("Quantidade de ciclos: %lld\n", totalCiclos / 2);

    for (int i = 0; i < n; i++) {
        free(adj[i]);
    }
    free(adj);
    free(grau);
    free(ativo);
    free(visitado);
    destruir_grafo(g);
}

/* ======================== FUNCIONALIDADE fluxoMaximo [19] =========================== */

// Busca em largura (BFS) na rede residual para encontrar um caminho aumentante
// entre 'origem' e 'destino'. Retorna o gargalo (capacidade mínima no caminho)
// ou 0 caso não exista caminho.
static long long bfs_edmonds_karp(int numVertices, long long **capacidade,
                                  int origem, int destino, int *pai) {
    for (int i = 0; i < numVertices; i++) {
        pai[i] = -1;
    }

    int *fila = malloc((size_t)numVertices * sizeof(int));
    if (fila == NULL) {
        return 0;
    }

    int ini = 0, fim = 0;
    fila[fim++] = origem;
    pai[origem] = -2; // Marca a origem como visitada sem antecessor

    while (ini < fim) {
        int u = fila[ini++];

        for (int v = 0; v < numVertices; v++) {
            if (pai[v] == -1 && capacidade[u][v] > 0) {
                pai[v] = u;
                if (v == destino) {
                    // Reconstrói o caminho para achar a capacidade gargalo
                    long long fluxoCaminho = capacidade[u][v];
                    int atual = v;
                    while (atual != origem) {
                        int ant = pai[atual];
                        if (capacidade[ant][atual] < fluxoCaminho) {
                            fluxoCaminho = capacidade[ant][atual];
                        }
                        atual = ant;
                    }
                    free(fila);
                    return fluxoCaminho;
                }
                fila[fim++] = v;
            }
        }
    }

    free(fila);
    return 0;
}

// Calcula o fluxo máximo em Mbps entre 'idxOrigem' e 'idxDestino' usando Edmonds-Karp
static long long calcular_fluxo_maximo(const Grafo *g, int idxOrigem, int idxDestino) {
    if (idxOrigem == -1 || idxDestino == -1 || idxOrigem == idxDestino) {
        return -1;
    }

    int n = g->numVertices;

    // Aloca a matriz de capacidade residual n x n
    long long **cap = malloc((size_t)n * sizeof(long long *));
    int *pai = malloc((size_t)n * sizeof(int));
    if (cap == NULL || pai == NULL) {
        free(cap);
        free(pai);
        return -1;
    }

    for (int i = 0; i < n; i++) {
        cap[i] = calloc((size_t)n, sizeof(long long));
        if (cap[i] == NULL) {
            for (int k = 0; k < i; k++) free(cap[k]);
            free(cap);
            free(pai);
            return -1;
        }
    }

    // Preenche as capacidades iniciais em Mbps a partir das listas de adjacências
    for (int u = 0; u < n; u++) {
        for (Aresta *a = g->vertices[u].adj; a != NULL; a = a->prox) {
            int v = buscar_indice_vertice(g, a->idPoPsConectado);
            if (v != -1 && v != u) {
                long long velMbps = (long long)(a->velocidadeGbps * FATOR_GBPS_MBPS + 0.5);
                cap[u][v] += velMbps;
            }
        }
    }

    long long fluxoTotal = 0;
    long long fluxoCaminho = 0;

    // Enquanto existir caminho aumentante na rede residual, atualiza o fluxo
    while ((fluxoCaminho = bfs_edmonds_karp(n, cap, idxOrigem, idxDestino, pai)) > 0) {
        fluxoTotal += fluxoCaminho;

        int atual = idxDestino;
        while (atual != idxOrigem) {
            int ant = pai[atual];
            cap[ant][atual] -= fluxoCaminho;
            cap[atual][ant] += fluxoCaminho;
            atual = ant;
        }
    }

    for (int i = 0; i < n; i++) {
        free(cap[i]);
    }
    free(cap);
    free(pai);

    return (fluxoTotal > 0) ? fluxoTotal : -1;
}

// Executa a funcionalidade [19]: lê n consultas (m_i, origem_i, destino_i) e exibe
// o fluxo máximo em Mbps entre cada par de PoPs.
void fluxoMaximo(const char *arqPoPs, const char *campo1,
                 const char *arqConecta, const char *campo2, int n) {
    Grafo *g = construir_grafo(arqPoPs, campo1, arqConecta, campo2);

    if (g == NULL) {
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    for (int i = 0; i < n; i++) {
        int m, idOrigem, idDestino;
        if (scanf("%d %d %d", &m, &idOrigem, &idDestino) != 3) {
            destruir_grafo(g);
            printf("Falha na execução da funcionalidade.\n");
            return;
        }

        int idxOrigem = buscar_indice_vertice(g, idOrigem);
        int idxDestino = buscar_indice_vertice(g, idDestino);

        long long resultado = calcular_fluxo_maximo(g, idxOrigem, idxDestino);
        if (resultado == -1) {
            printf("Fluxo máximo entre %d e %d: -1\n", idOrigem, idDestino);
        } else {
            printf("Fluxo máximo entre %d e %d: %lld Mbps\n", idOrigem, idDestino, resultado);
        }
    }

    destruir_grafo(g);
}

/* ======================== FUNCIONALIDADE caminhoMinimoParada [20] ==================== */

/* Executa Dijkstra a partir de idxInicio; vertices inalcancaveis permanecem com -1 */
static void dijkstra(const Grafo *g, int idxInicio, long long *dist) {
    int n = g->numVertices;
    unsigned char *visitado = calloc((size_t)n, sizeof(unsigned char));

    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }
    dist[idxInicio] = 0;

    for (int passo = 0; passo < n; passo++) {
        int u = -1;

        for (int i = 0; i < n; i++) {
            if (!visitado[i] && dist[i] != -1 && (u == -1 || dist[i] < dist[u])) {
                u = i;
            }
        }

        if (u == -1) {
            break;
        }

        visitado[u] = 1;

        for (Aresta *a = g->vertices[u].adj; a != NULL; a = a->prox) {
            int v = buscar_indice_vertice(g, a->idPoPsConectado);
            if (v != -1 && !visitado[v]) {
                long long pesoMbps = (long long)(a->velocidadeGbps * FATOR_GBPS_MBPS + 0.5);
                if (dist[v] == -1 || dist[u] + pesoMbps < dist[v]) {
                    dist[v] = dist[u] + pesoMbps;
                }
            }
        }
    }

    free(visitado);
}

void caminhoMinimoParada(const char *arqPoPs, const char *campo1,
                         const char *arqConecta, const char *campo2, int n) {
    Grafo *g = construir_grafo(arqPoPs, campo1, arqConecta, campo2);

    if (g == NULL) {
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    long long *dist = malloc((size_t)g->numVertices * sizeof(long long));
    if (dist == NULL) {
        destruir_grafo(g);
        printf("Falha na execução da funcionalidade.\n");
        return;
    }

    for (int i = 0; i < n; i++) {
        int m, idOrigem, idDestino, idParada;
        if (scanf("%d %d %d %d", &m, &idOrigem, &idDestino, &idParada) != 4) {
            free(dist);
            destruir_grafo(g);
            printf("Falha na execução da funcionalidade.\n");
            return;
        }

        int idxOrigem = buscar_indice_vertice(g, idOrigem);
        int idxDestino = buscar_indice_vertice(g, idDestino);
        int idxParada = buscar_indice_vertice(g, idParada);

        if (idxOrigem == -1 || idxDestino == -1 || idxParada == -1) {
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n",
                   idOrigem, idDestino, idParada);
            continue;
        }

        dijkstra(g, idxParada, dist);

        if (dist[idxOrigem] == -1 || dist[idxDestino] == -1) {
            printf("Comprimento do caminho entre %d e %d parando em %d: -1\n",
                   idOrigem, idDestino, idParada);
        } else {
            long long totalMbps = dist[idxOrigem] + dist[idxDestino];
            printf("Comprimento do caminho entre %d e %d parando em %d: %lld Mbps\n",
                   idOrigem, idDestino, idParada, totalMbps);
        }
    }

    free(dist);
    destruir_grafo(g);
}