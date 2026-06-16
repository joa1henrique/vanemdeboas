// veb.cpp
// Implementação da van Emde Boas com espaço linear.
//
// Referência principal: CLRS 4ª ed., Capítulo 20.
// Adaptações para espaço linear: clusters armazenados em HashTable (somente
// clusters não vazios existem em memória → espaço O(n) total).
//
// Níveis de recursão para universo 2^32:
//   u=2^32  →  sqrt=2^16  →  u=2^16
//   u=2^16  →  sqrt=2^8   →  u=2^8
//   u=2^8   →  sqrt=2^4   →  u=2^4
//   u=2^4   →  sqrt=2^2   →  u=2^2  (caso base)

#include "veb.h"
#include <iostream>
#include <cassert>

// ---------------------------------------------------------------------------
// Funções auxiliares de índice
// ---------------------------------------------------------------------------

// Para u = 2^k, __builtin_ctzll(u) == k (conta trailing zeros).
uint64_t veb_lower_sqrt(uint64_t u) {
    int k = __builtin_ctzll(u);          // k = log2(u)
    return static_cast<uint64_t>(1) << (k / 2);
}

uint64_t veb_upper_sqrt(uint64_t u) {
    int k = __builtin_ctzll(u);
    return static_cast<uint64_t>(1) << ((k + 1) / 2);
}

uint32_t veb_high(uint32_t x, uint64_t u) {
    return static_cast<uint32_t>(x / veb_lower_sqrt(u));
}

uint32_t veb_low(uint32_t x, uint64_t u) {
    return static_cast<uint32_t>(x % veb_lower_sqrt(u));
}

uint64_t veb_index(uint32_t h, uint32_t l, uint64_t u) {
    return static_cast<uint64_t>(h) * veb_lower_sqrt(u) + l;
}

// ---------------------------------------------------------------------------
// Construtor / Destrutor
// ---------------------------------------------------------------------------

VEB::VEB(uint64_t universe_size)
    : u(universe_size), min_val(-1), max_val(-1), summary(nullptr) {}

VEB::~VEB() {
    // Libera a sub-estrutura de summary
    delete summary;
    // Libera todos os clusters (VEB*) armazenados na hash table
    clusters.delete_all_values();
    // O destrutor de clusters (HashTable::~HashTable) libera o array interno
}

// ---------------------------------------------------------------------------
// veb_contains
// ---------------------------------------------------------------------------
bool veb_contains(VEB* V, uint32_t x) {
    if (!V || V->empty()) return false;

    // Min e max são casos imediatos (o min é lazy, não está em nenhum cluster)
    if (static_cast<int64_t>(x) == V->min_val ||
        static_cast<int64_t>(x) == V->max_val) return true;

    if (V->u == 2) return false;  // caso base: só teria 0 ou 1

    uint32_t h  = veb_high(x, V->u);
    VEB*     cl = V->clusters.get(h);
    if (!cl) return false;

    return veb_contains(cl, veb_low(x, V->u));
}

// ---------------------------------------------------------------------------
// veb_insert  (CLRS 20.3 — INSERT)
// ---------------------------------------------------------------------------
void veb_insert(VEB* V, uint32_t x) {
    if (V->empty()) {
        // Caso base: estrutura vazia → só define min e max (lazy)
        V->min_val = V->max_val = static_cast<int64_t>(x);
        return;
    }

    // Se x é menor que o min atual, troca (lazy insertion):
    // o novo min fica "fora" dos clusters; o antigo min continua processamento.
    if (static_cast<int64_t>(x) < V->min_val) {
        uint32_t tmp = static_cast<uint32_t>(V->min_val);
        V->min_val   = static_cast<int64_t>(x);
        x            = tmp;
    }

    // Atualiza max
    if (static_cast<int64_t>(x) > V->max_val) {
        V->max_val = static_cast<int64_t>(x);
    }

    // Caso base do universo: u == 2 → só existem 0 e 1; min/max já cobrem tudo
    if (V->u == 2) return;

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint64_t hi_sq = veb_upper_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);  // cluster
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);  // posição no cluster

    VEB* cl = V->clusters.get(h);

    if (!cl) {
        // Cluster não existe: cria e registra no summary
        cl = new VEB(lo_sq);
        V->clusters.insert(h, cl);

        // Cria summary sob demanda (lazy)
        if (!V->summary) {
            V->summary = new VEB(hi_sq);
        }
        veb_insert(V->summary, h);  // registra h no summary
    }
    // Se o cluster já existe, o summary já tem h registrado

    veb_insert(cl, l);
}

// ---------------------------------------------------------------------------
// veb_remove  (CLRS 20.3 — DELETE)
// ---------------------------------------------------------------------------
void veb_remove(VEB* V, uint32_t x) {
    if (V->empty()) return;

    // Caso 1: apenas um elemento
    if (V->min_val == V->max_val) {
        if (static_cast<int64_t>(x) == V->min_val) {
            V->min_val = V->max_val = -1;  // estrutura fica vazia
        }
        // Se x != min_val, elemento não está na estrutura → no-op
        return;
    }

    // Caso base do universo (dois elementos, 0 e 1)
    if (V->u == 2) {
        V->min_val = V->max_val = (x == 0) ? 1 : 0;
        return;
    }

    // Caso geral: V tem pelo menos 2 elementos e u > 2

    // Se x é o min (lazy), precisamos encontrar o próximo mínimo real
    if (static_cast<int64_t>(x) == V->min_val) {
        // O menor cluster não vazio é summary->min_val
        uint32_t first_c = static_cast<uint32_t>(V->summary->min_val);
        VEB*     cl_f    = V->clusters.get(first_c);

        // O novo min é index(first_c, cl_f->min_val)
        uint64_t new_min = veb_index(first_c,
                                     static_cast<uint32_t>(cl_f->min_val),
                                     V->u);
        V->min_val = static_cast<int64_t>(new_min);

        // Continuamos o processo de remoção para o antigo x (que agora é new_min)
        x = static_cast<uint32_t>(new_min);
    }

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);

    VEB* cl = V->clusters.get(h);
    if (!cl) return;  // elemento não está na estrutura

    veb_remove(cl, l);

    if (cl->empty()) {
        // Cluster esvaziou: remove do summary e libera memória
        veb_remove(V->summary, h);
        V->clusters.remove(h);  // retira da hash table (NÃO chama delete)
        delete cl;               // libera explicitamente

        // Atualiza max se necessário
        if (static_cast<int64_t>(x) == V->max_val) {
            int64_t sum_max = V->summary->max_val;
            if (sum_max == -1) {
                // Não há mais clusters: max = min (último elemento)
                V->max_val = V->min_val;
            } else {
                VEB* last_cl = V->clusters.get(static_cast<uint32_t>(sum_max));
                V->max_val = static_cast<int64_t>(
                    veb_index(static_cast<uint32_t>(sum_max),
                              static_cast<uint32_t>(last_cl->max_val),
                              V->u));
            }
        }
    } else if (static_cast<int64_t>(x) == V->max_val) {
        // Cluster ainda tem elementos; atualiza max com novo máximo do cluster
        V->max_val = static_cast<int64_t>(
            veb_index(h, static_cast<uint32_t>(cl->max_val), V->u));
    }
}

// ---------------------------------------------------------------------------
// veb_successor  (CLRS 20.3 — SUCCESSOR)
// Retorna o menor valor > x presente na estrutura, ou -1 (+INF) se inexistente.
// ---------------------------------------------------------------------------
int64_t veb_successor(VEB* V, uint32_t x) {
    if (!V || V->empty()) return -1;

    // Caso base
    if (V->u == 2) {
        // Universo {0,1}: sucessor de 0 é 1 (se 1 está presente)
        if (x == 0 && V->max_val == 1) return 1;
        return -1;
    }

    // x < min → o próprio min é o sucessor
    if (V->min_val != -1 && static_cast<int64_t>(x) < V->min_val) {
        return V->min_val;
    }

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);

    VEB* cl     = V->clusters.get(h);
    int64_t max_low = (cl && !cl->empty()) ? cl->max_val : -1;

    if (max_low != -1 && static_cast<int64_t>(l) < max_low) {
        // Existe sucessor dentro do mesmo cluster
        int64_t succ_low = veb_successor(cl, l);
        return static_cast<int64_t>(veb_index(h,
                                              static_cast<uint32_t>(succ_low),
                                              V->u));
    }

    // Busca no próximo cluster não vazio
    if (!V->summary) return -1;
    int64_t next_c = veb_successor(V->summary, h);
    if (next_c == -1) return -1;

    VEB* next_cl = V->clusters.get(static_cast<uint32_t>(next_c));
    if (!next_cl || next_cl->empty()) return -1;

    return static_cast<int64_t>(veb_index(static_cast<uint32_t>(next_c),
                                           static_cast<uint32_t>(next_cl->min_val),
                                           V->u));
}

// ---------------------------------------------------------------------------
// veb_predecessor  (CLRS 20.3 — PREDECESSOR)
// Retorna o maior valor < x presente na estrutura, ou -1 (-INF) se inexistente.
// ---------------------------------------------------------------------------
int64_t veb_predecessor(VEB* V, uint32_t x) {
    if (!V || V->empty()) return -1;

    // Caso base
    if (V->u == 2) {
        // Universo {0,1}: predecessor de 1 é 0 (se 0 está presente)
        if (x == 1 && V->min_val == 0) return 0;
        return -1;
    }

    // x > max → o próprio max é o predecessor
    if (V->max_val != -1 && static_cast<int64_t>(x) > V->max_val) {
        return V->max_val;
    }

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);

    VEB* cl      = V->clusters.get(h);
    int64_t min_low = (cl && !cl->empty()) ? cl->min_val : -1;

    if (min_low != -1 && static_cast<int64_t>(l) > min_low) {
        // Existe predecessor dentro do mesmo cluster
        int64_t pred_low = veb_predecessor(cl, l);
        return static_cast<int64_t>(veb_index(h,
                                              static_cast<uint32_t>(pred_low),
                                              V->u));
    }

    // Busca no cluster anterior não vazio (via summary)
    int64_t prev_c = -1;
    if (V->summary) {
        prev_c = veb_predecessor(V->summary, h);
    }

    if (prev_c == -1) {
        // Sem cluster anterior: verificar o min lazy da raiz deste nível
        // (o min não está em nenhum cluster — caso específico do CLRS)
        if (V->min_val != -1 && static_cast<int64_t>(x) > V->min_val) {
            return V->min_val;
        }
        return -1;
    }

    VEB* prev_cl = V->clusters.get(static_cast<uint32_t>(prev_c));
    return static_cast<int64_t>(veb_index(static_cast<uint32_t>(prev_c),
                                           static_cast<uint32_t>(prev_cl->max_val),
                                           V->u));
}

// ---------------------------------------------------------------------------
// veb_print  (IMP)
// Formato: "IMP\nMin: <min>, C[i]: v1, v2, ..., C[j]: v3, ...\n"
//
// Imprime o min global e, para cada cluster não vazio do 1º nível (ordenados
// pelo índice de cluster), os valores armazenados dentro dele (em ordem
// crescente, percorridos via min + sucessores).
//
// Os valores listados em C[i] são os LOW BITS (valores dentro do sub-VEB),
// não os valores reconstruídos completos — reflete a "visão do 1º nível".
// ---------------------------------------------------------------------------
void veb_print(VEB* V) {
    std::cout << "IMP\n";

    if (!V || V->empty()) {
        std::cout << "Min: -INF\n";
        return;
    }

    std::cout << "Min: " << V->min_val;

    // Percorre clusters não vazios usando o summary
    if (V->u > 2 && V->summary && !V->summary->empty()) {
        int64_t c = V->summary->min_val;  // primeiro cluster (menor índice)

        while (c != -1) {
            VEB* cl = V->clusters.get(static_cast<uint32_t>(c));

            if (cl && !cl->empty()) {
                std::cout << ", C[" << c << "]: ";

                // Imprime min do cluster (lazy, não está em sub-cluster)
                std::cout << cl->min_val;

                // Imprime os demais via sucessores
                if (cl->min_val != cl->max_val) {
                    int64_t cur = cl->min_val;
                    while (true) {
                        int64_t nxt = veb_successor(cl, static_cast<uint32_t>(cur));
                        if (nxt == -1) break;
                        std::cout << ", " << nxt;
                        cur = nxt;
                    }
                }
            }

            // Avança para o próximo cluster no summary
            c = veb_successor(V->summary, static_cast<uint32_t>(c));
        }
    }

    std::cout << "\n";
}
