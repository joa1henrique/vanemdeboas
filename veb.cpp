// veb.cpp
// Implementação da van Emde Boas com espaço linear.
// Referência principal: CLRS 4ª ed., Capítulo 20.

#include "veb.h"
#include <iostream>
#include <cassert>

// ---------------------------------------------------------------------------
// Funções auxiliares de índice
// ---------------------------------------------------------------------------

// Retorna a raiz quadrada inferior (lower_sqrt) usando bits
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
    delete summary;
    clusters.delete_all_values(); // Libera todos os clusters alocados
}

// ---------------------------------------------------------------------------
// veb_contains
// ---------------------------------------------------------------------------
bool veb_contains(VEB* V, uint32_t x) {
    if (!V || V->empty()) return false;

    // Min e max são checados diretamente (min_val é lazy e fica fora dos clusters)
    if (static_cast<int64_t>(x) == V->min_val ||
        static_cast<int64_t>(x) == V->max_val) return true;

    if (V->u == 2) return false;  // Caso base: universo = 2

    uint32_t h  = veb_high(x, V->u);
    VEB*     cl = V->clusters.get(h);
    if (!cl) return false;

    return veb_contains(cl, veb_low(x, V->u));
}

// Insere x na estrutura
void veb_insert(VEB* V, uint32_t x) {
    if (!V->empty() && (static_cast<int64_t>(x) == V->min_val || static_cast<int64_t>(x) == V->max_val)) {
        return;
    }

    if (V->empty()) {
        // Árvore vazia: apenas define min_val e max_val
        V->min_val = V->max_val = static_cast<int64_t>(x);
        return;
    }

    // Se x for menor que o mínimo, troca os valores (lazy insertion)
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
        // Cria o cluster se ele ainda não existir
        cl = new VEB(lo_sq);
        V->clusters.insert(h, cl);

        // Cria o summary se necessário e insere o índice do cluster nele
        if (!V->summary) {
            V->summary = new VEB(hi_sq);
        }
        veb_insert(V->summary, h);
    }

    veb_insert(cl, l);
}

// Remove x da estrutura
void veb_remove(VEB* V, uint32_t x) {
    if (V->empty()) return;

    // Apenas um elemento na árvore
    if (V->min_val == V->max_val) {
        if (static_cast<int64_t>(x) == V->min_val) {
            V->min_val = V->max_val = -1;  // Estrutura fica vazia
        }
        return;
    }

    // Caso base do universo (dois elementos, 0 e 1)
    if (V->u == 2) {
        V->min_val = V->max_val = (x == 0) ? 1 : 0;
        return;
    }

    // Caso geral: V tem pelo menos 2 elementos e u > 2

    // Se x for o mínimo atual, precisamos encontrar o próximo mínimo real
    if (static_cast<int64_t>(x) == V->min_val) {
        uint32_t first_c = static_cast<uint32_t>(V->summary->min_val);
        VEB*     cl_f    = V->clusters.get(first_c);

        uint64_t new_min = veb_index(first_c,
                                     static_cast<uint32_t>(cl_f->min_val),
                                     V->u);
        V->min_val = static_cast<int64_t>(new_min);
        x = static_cast<uint32_t>(new_min); // Continua a remoção para o valor promovido
    }

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);

    VEB* cl = V->clusters.get(h);
    if (!cl) return;

    veb_remove(cl, l);

    if (cl->empty()) {
        // Libera a memória do cluster e o remove do summary e da tabela hash
        veb_remove(V->summary, h);
        delete cl;
        V->clusters.remove(h);

        // Atualiza o max se o elemento removido era o máximo atual
        if (static_cast<int64_t>(x) == V->max_val) {
            int64_t sum_max = V->summary->max_val;
            if (sum_max == -1) {
                V->max_val = V->min_val; // Restou apenas o min
            } else {
                VEB* last_cl = V->clusters.get(static_cast<uint32_t>(sum_max));
                V->max_val = static_cast<int64_t>(
                    veb_index(static_cast<uint32_t>(sum_max),
                              static_cast<uint32_t>(last_cl->max_val),
                              V->u));
            }
        }
    } else if (static_cast<int64_t>(x) == V->max_val) {
        // Atualiza o máximo com o novo maior valor restante do cluster
        V->max_val = static_cast<int64_t>(
            veb_index(h, static_cast<uint32_t>(cl->max_val), V->u));
    }
}

// Retorna o menor valor > x, ou -1 se não houver
int64_t veb_successor(VEB* V, uint32_t x) {
    if (!V || V->empty()) return -1;

    if (V->u == 2) {
        if (x == 0 && V->max_val == 1) return 1;
        return -1;
    }

    // Se x for menor que o mínimo, o sucessor é o próprio mínimo
    if (V->min_val != -1 && static_cast<int64_t>(x) < V->min_val) {
        return V->min_val;
  }

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);

    VEB* cl     = V->clusters.get(h);
    int64_t max_low = (cl && !cl->empty()) ? cl->max_val : -1;

    if (max_low != -1 && static_cast<int64_t>(l) < max_low) {
        // Sucessor está no mesmo cluster
        int64_t succ_low = veb_successor(cl, l);
        return static_cast<int64_t>(veb_index(h, static_cast<uint32_t>(succ_low), V->u));
    }

    // Busca o próximo cluster ativo no summary
    if (!V->summary) return -1;
    int64_t next_c = veb_successor(V->summary, h);
    if (next_c == -1) return -1;

    VEB* next_cl = V->clusters.get(static_cast<uint32_t>(next_c));
    if (!next_cl || next_cl->empty()) return -1;

    // Retorna o mínimo do próximo cluster ativo
    return static_cast<int64_t>(veb_index(static_cast<uint32_t>(next_c),
                                           static_cast<uint32_t>(next_cl->min_val),
                                           V->u));
}

// Retorna o maior valor < x, ou -1 se não houver
int64_t veb_predecessor(VEB* V, uint32_t x) {
    if (!V || V->empty()) return -1;

    if (V->u == 2) {
        if (x == 1 && V->min_val == 0) return 0;
        return -1;
    }

    // Se x for maior que o máximo, o predecessor é o próprio máximo
    if (V->max_val != -1 && static_cast<int64_t>(x) > V->max_val) {
        return V->max_val;
    }

    uint64_t lo_sq = veb_lower_sqrt(V->u);
    uint32_t h     = static_cast<uint32_t>(x / lo_sq);
    uint32_t l     = static_cast<uint32_t>(x % lo_sq);

    VEB* cl      = V->clusters.get(h);
    int64_t min_low = (cl && !cl->empty()) ? cl->min_val : -1;

    if (min_low != -1 && static_cast<int64_t>(l) > min_low) {
        // Predecessor está no mesmo cluster
        int64_t pred_low = veb_predecessor(cl, l);
        return static_cast<int64_t>(veb_index(h, static_cast<uint32_t>(pred_low), V->u));
    }

    // Busca o cluster ativo anterior no summary
    int64_t prev_c = -1;
    if (V->summary) {
        prev_c = veb_predecessor(V->summary, h);
    }

    if (prev_c == -1) {
        // Se não há cluster anterior, verifica se o min_val (lazy) é o predecessor
        if (V->min_val != -1 && static_cast<int64_t>(x) > V->min_val) {
            return V->min_val;
        }
        return -1;
    }

    VEB* prev_cl = V->clusters.get(static_cast<uint32_t>(prev_c));
    // Retorna o máximo do cluster ativo anterior
    return static_cast<int64_t>(veb_index(static_cast<uint32_t>(prev_c),
                                           static_cast<uint32_t>(prev_cl->max_val),
                                           V->u));
}

// Imprime os clusters e seus elementos ordenados
void veb_print(VEB* V) {
    std::cout << "IMP\n";

    if (!V || V->empty()) {
        std::cout << "Min: -INF\n";
        return;
    }

    std::cout << "Min: " << V->min_val;

    // Percorre os clusters usando o summary
    if (V->u > 2 && V->summary && !V->summary->empty()) {
        int64_t c = V->summary->min_val;  // primeiro cluster (menor índice)

        while (c != -1) {
            VEB* cl = V->clusters.get(static_cast<uint32_t>(c));

            if (cl && !cl->empty()) {
                std::cout << ", C[" << c << "]: ";

                // Imprime o mínimo do cluster
                std::cout << cl->min_val;

                // Imprime os demais elementos do cluster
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

            // Próximo cluster
            c = veb_successor(V->summary, static_cast<uint32_t>(c));
        }
    }

    std::cout << "\n";
}
