// veb.h
// Árvore van Emde Boas (vEB) com espaço linear O(n) usando HashTable.
//
// Sentinelas:
// - min_val / max_val == -1 indica nó vazio.
// - Sucessor/predecessor retornam -1 para indicar +INF/-INF.

#pragma once
#include <cstdint>
#include <cstddef>
#include "hashtable.h"

// ---------------------------------------------------------------------------
// Estrutura principal
// ---------------------------------------------------------------------------

struct VEB {
    uint64_t  u;        // Tamanho do universo do nível atual
    int64_t   min_val;  // Menor valor (não inserido nos sub-clusters)
    int64_t   max_val;  // Maior valor
    VEB*      summary;  // Resumo dos clusters ativos
    HashTable clusters; // Clusters ativos (mapeia índice -> subárvore VEB*)

    explicit VEB(uint64_t universe_size);
    ~VEB();

    bool empty() const { return min_val == -1; }
};

// ---------------------------------------------------------------------------
// Funções auxiliares de índice
// ---------------------------------------------------------------------------

// Funções de raiz quadrada (calculadas por bit shifts)
uint64_t veb_lower_sqrt(uint64_t u);
uint64_t veb_upper_sqrt(uint64_t u);

// Retorna o índice do cluster de x
uint32_t veb_high(uint32_t x, uint64_t u);

// Retorna a posição de x dentro do seu cluster
uint32_t veb_low(uint32_t x, uint64_t u);

// Reconstrói o valor original a partir de (cluster, posição)
uint64_t veb_index(uint32_t h, uint32_t l, uint64_t u);

// ---------------------------------------------------------------------------
// Operações sobre a estrutura
// ---------------------------------------------------------------------------

// Insere x na estrutura
void    veb_insert(VEB* V, uint32_t x);

// Remove x da estrutura
void    veb_remove(VEB* V, uint32_t x);

// Retorna true se a estrutura contém x
bool    veb_contains(VEB* V, uint32_t x);

// Retorna o menor elemento > x, ou -1 se não houver
int64_t veb_successor(VEB* V, uint32_t x);

// Retorna o maior elemento < x, ou -1 se não houver
int64_t veb_predecessor(VEB* V, uint32_t x);

// Imprime os valores do primeiro nível de forma legível
void    veb_print(VEB* V);
