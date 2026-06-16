// veb.h
// van Emde Boas com espaço linear O(n).
//
// Universo: 2^32 (inteiros de 32 bits sem sinal).
// Profundidade de recursão: 5 níveis (2^32 → 2^16 → 2^8 → 2^4 → 2^2 → base).
//
// Espaço linear é garantido usando HashTable nos clusters em vez de arrays
// estáticos: apenas clusters não vazios são alocados.
//
// Convenção de sentinelas:
//   min_val == -1  →  nó vazio
//   max_val == -1  →  nó vazio
//   veb_successor / veb_predecessor retornam -1 → sem sucessor/predecessor (+INF/-INF)

#pragma once
#include <cstdint>
#include <cstddef>
#include "hashtable.h"

// ---------------------------------------------------------------------------
// Estrutura principal
// ---------------------------------------------------------------------------

struct VEB {
    uint64_t  u;        // tamanho do universo deste nível (ex: 2^32, 2^16, ...)
    int64_t   min_val;  // -1 = vazio; o min NÃO é armazenado em nenhum cluster (lazy)
    int64_t   max_val;  // -1 = vazio
    VEB*      summary;  // vEB de tamanho upper_sqrt(u) — rastreia quais clusters existem
    HashTable clusters; // cluster_index → VEB* de tamanho lower_sqrt(u)

    explicit VEB(uint64_t universe_size);
    ~VEB();

    bool empty() const { return min_val == -1; }
};

// ---------------------------------------------------------------------------
// Funções auxiliares de índice
// ---------------------------------------------------------------------------

// Para u = 2^k com k par (nosso caso), lower_sqrt = upper_sqrt = 2^(k/2).
// Calculado via __builtin_ctzll (GCC/Clang, disponível no Linux).

uint64_t veb_lower_sqrt(uint64_t u);  // 2^(floor(log2(u)/2))
uint64_t veb_upper_sqrt(uint64_t u);  // 2^(ceil (log2(u)/2))

// high(x) = índice do cluster que contém x  (x / lower_sqrt(u))
uint32_t veb_high(uint32_t x, uint64_t u);

// low(x)  = posição de x dentro do seu cluster  (x % lower_sqrt(u))
uint32_t veb_low(uint32_t x, uint64_t u);

// Reconstrói o valor completo a partir de (cluster_index, posição_no_cluster)
uint64_t veb_index(uint32_t h, uint32_t l, uint64_t u);

// ---------------------------------------------------------------------------
// Operações sobre a estrutura
// ---------------------------------------------------------------------------

// INC: insere x na estrutura (sem efeito se já existir)
void    veb_insert(VEB* V, uint32_t x);

// REM: remove x da estrutura (sem efeito se não existir)
void    veb_remove(VEB* V, uint32_t x);

// Verifica se x pertence à estrutura
bool    veb_contains(VEB* V, uint32_t x);

// SUC: retorna o menor valor > x presente, ou -1 (+INF) se não existir
int64_t veb_successor(VEB* V, uint32_t x);

// PRE: retorna o maior valor < x presente, ou -1 (-INF) se não existir
int64_t veb_predecessor(VEB* V, uint32_t x);

// IMP: imprime Min e os valores armazenados em cada cluster não vazio do 1º nível
void    veb_print(VEB* V);
