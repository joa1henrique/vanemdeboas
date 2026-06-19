// hashtable.cpp
// Implementação da tabela hash com linear probing e redimensionamento dinâmico.

#include "hashtable.h"
#include "veb.h"   // Necessário para desalocar os clusters (VEB*)

#include <cassert>
#include <cstring>
#include <new>

// ---------------------------------------------------------------------------
// Utilitários internos
// ---------------------------------------------------------------------------

// Hash multiplicativo de Knuth (distribuição uniforme)
size_t HashTable::hash_key(uint32_t key) const {
    // Constante baseada na proporção áurea
    return static_cast<size_t>(
        (static_cast<uint64_t>(key) * 2654435769ULL >> 32) & (capacity_ - 1)
    );
}

// ---------------------------------------------------------------------------
// Construtor / Destrutor
// ---------------------------------------------------------------------------

HashTable::HashTable()
    : capacity_(MIN_CAPACITY), count_(0), tombstones_(0) {
    table_ = new Slot[capacity_]();  // zero-inicializado → State::EMPTY = 0
}

HashTable::~HashTable() {
    // Libera apenas o vetor de slots, sem deletar os ponteiros VEB*
    delete[] table_;
}

// ---------------------------------------------------------------------------
// Gerenciamento de tamanho
// ---------------------------------------------------------------------------

void HashTable::resize(size_t new_cap) {
    assert(new_cap >= MIN_CAPACITY);

    Slot*  old_table = table_;
    size_t old_cap   = capacity_;

    // Aloca a nova tabela vazia
    capacity_   = new_cap;
    table_      = new Slot[capacity_]();
    count_      = 0;
    tombstones_ = 0;

    // Reinsere apenas os itens ativos (descarta as tombstones)
    for (size_t i = 0; i < old_cap; i++) {
        if (old_table[i].state == State::ACTIVE) {
            size_t h = hash_key(old_table[i].key);
            // Probing linear até achar espaço livre
            while (table_[h].state == State::ACTIVE) {
                h = (h + 1) & (capacity_ - 1);
            }
            table_[h].key   = old_table[i].key;
            table_[h].value = old_table[i].value;
            table_[h].state = State::ACTIVE;
            count_++;
        }
    }

    delete[] old_table;
}

// Dobra a tabela se a ocupação (ativos + tombstones) passar de 75%
void HashTable::check_grow() {
    if ((count_ + tombstones_) * 4 > capacity_ * 3) {
        resize(capacity_ * 2);
    }
}

// Divide a tabela pela metade se a ocupação ativa cair abaixo de 25%
void HashTable::check_shrink() {
    if (capacity_ > MIN_CAPACITY && count_ * 4 < capacity_) {
        size_t new_cap = capacity_ / 2;
        if (new_cap < MIN_CAPACITY) new_cap = MIN_CAPACITY;
        resize(new_cap);
    }
}

// ---------------------------------------------------------------------------
// Operações públicas
// ---------------------------------------------------------------------------

void HashTable::insert(uint32_t key, VEB* value) {
    // Garante espaço antes da inserção
    check_grow();

    size_t h          = hash_key(key);
    size_t first_tomb = static_cast<size_t>(-1);  // Posição da primeira tombstone

    while (true) {
        if (table_[h].state == State::EMPTY) {
            // Insere na tombstone encontrada ou neste slot vazio
            size_t pos = (first_tomb != static_cast<size_t>(-1)) ? first_tomb : h;
            if (first_tomb != static_cast<size_t>(-1)) tombstones_--;
            table_[pos].key   = key;
            table_[pos].value = value;
            table_[pos].state = State::ACTIVE;
            count_++;
            return;
        }
        if (table_[h].state == State::TOMBSTONE) {
            if (first_tomb == static_cast<size_t>(-1)) first_tomb = h;
        } else {  // ACTIVE
            if (table_[h].key == key) {
                // Chave já existe: apenas atualiza o valor
                table_[h].value = value;
                return;
            }
        }
        h = (h + 1) & (capacity_ - 1);
    }
}

VEB* HashTable::get(uint32_t key) const {
    size_t h = hash_key(key);
    while (true) {
        if (table_[h].state == State::EMPTY)  return nullptr;
        if (table_[h].state == State::ACTIVE && table_[h].key == key) {
            return table_[h].value;
        }
        h = (h + 1) & (capacity_ - 1);
    }
}

bool HashTable::contains(uint32_t key) const {
    return get(key) != nullptr;
}

void HashTable::remove(uint32_t key) {
    size_t h = hash_key(key);
    while (true) {
        if (table_[h].state == State::EMPTY) return;  // Chave não encontrada
        if (table_[h].state == State::ACTIVE && table_[h].key == key) {
            table_[h].state = State::TOMBSTONE;
            table_[h].value = nullptr;
            count_--;
            tombstones_++;
            check_shrink();  // Verifica se precisa encolher a tabela
            return;
        }
        h = (h + 1) & (capacity_ - 1);
    }
}

void HashTable::delete_all_values() {
    for (size_t i = 0; i < capacity_; i++) {
        if (table_[i].state == State::ACTIVE && table_[i].value) {
            delete table_[i].value;
            table_[i].value = nullptr;
        }
    }
}

size_t HashTable::size() const {
    return count_;
}
