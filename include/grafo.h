// NOME: Murilo Antonio de Oliveira Amatti. NroUSP: 17150041
// NOME: Vitor Quirino Machado. NroUSP: 16904644

#ifndef GRAPH_H
#define GRAPH_H

#include <stdio.h>
#include "register_header.h"

// Representa uma aresta na lista de adjacências de um vértice
typedef struct Aresta {
    int idPoPsConectado;
    double velocidadeGbps;
    struct Aresta *prox;
} Aresta;

// Representa um vértice (PoP) no vetor principal do grafo
typedef struct {
    int idPoPs;
    char *nomePoPs;
    char *nomePais;
    char siglaPais[5];
    Aresta *adj;
} Vertice;

// Representa o grafo não direcionado ponderado em listas de adjacências
typedef struct {
    Vertice *vertices;
    int numVertices;
    int capacidade;
} Grafo;

// Constrói o grafo em memória a partir dos arquivos binários ordenados
Grafo *construir_grafo(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2);

// Busca o índice de um vértice no vetor pelo seu idPoPs
int buscar_indice_vertice(const Grafo *g, int idPoPs);

// Libera toda a memória alocada pelo grafo
void destruir_grafo(Grafo *g);

// Executa a funcionalidade [17]
void grafo(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2);

// Executa a funcionalidade [18]: conta a quantidade de ciclos simples no grafo
void contaCiclo(const char *arqPoPs, const char *campo1, const char *arqConecta, const char *campo2);

// Executa a funcionalidade [19]: determina e exibe o fluxo máximo em Mbps
// entre n pares de PoPs (origem e destino) no grafo não direcionado.
void fluxoMaximo(const char *arqPoPs, const char *campo1,
                 const char *arqConecta, const char *campo2, int n);

// Executa a funcionalidade [20]: determina e exibe o comprimento do caminho mínimo
// em Mbps entre origem e destino passando obrigatoriamente por um PoP de parada.
void caminhoMinimoParada(const char *arqPoPs, const char *campo1,
                         const char *arqConecta, const char *campo2, int n);



#endif