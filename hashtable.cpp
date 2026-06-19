// hashtable.cpp
// Implementação da HashTable com linear probing e redimensionamento dinâmico.
//
// DOUBLING: quando (count + tombstones) / capacity > 0.75 → dobra
// HALVING : quando count / capacity < 0.25 E capacity > MIN_CAPACITY → divide

#include "hashtable.h"
#include "veb.h"   // precisa do tipo completo de VEB para delete_all_values()

#include <cassert>
#include <cstring>
#include <new>

// ---------------------------------------------------------------------------
// Utilitários internos
// ---------------------------------------------------------------------------

// Hash multiplicativo de Knuth: distribui bem chaves uint32_t sobre capacity.
// capacity é sempre potência de 2 → usamos & (capacity-1) como módulo.
size_t HashTable::hash_key(uint32_t key) const {
    // Constante de ouro de 32 bits: 2654435769 ≈ 2^32 / φ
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
    // NÃO libera VEB* (responsabilidade de quem chamou delete_all_values ou
    // removeu explicitamente os ponteiros antes de destruir a tabela).
    delete[] table_;
}

// ---------------------------------------------------------------------------
// Gerenciamento de tamanho
// ---------------------------------------------------------------------------

void HashTable::resize(size_t new_cap) {
    assert(new_cap >= MIN_CAPACITY);

    Slot*  old_table = table_;
    size_t old_cap   = capacity_;

    // Aloca nova tabela zerada
    capacity_   = new_cap;
    table_      = new Slot[capacity_]();
    count_      = 0;
    tombstones_ = 0;

    // Reinserir apenas entradas ativas (tombstones são descartados)
    for (size_t i = 0; i < old_cap; i++) {
        if (old_table[i].state == State::ACTIVE) {
            size_t h = hash_key(old_table[i].key);
            // Probing até slot vazio (não há tombstones na nova tabela)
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

// Table Doubling: dobra o tamanho da tabela quando a capacidade ocupada passa de 75%
void HashTable::check_grow() {
    if ((count_ + tombstones_) * 4 > capacity_ * 3) {
        resize(capacity_ * 2);
    }
}

// Table Halving: divide o tamanho da tabela pela metade quando a ocupação cai abaixo de 25%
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
    // Garante espaço antes do probing (pode mudar capacity_ e table_)
    check_grow();

    size_t h          = hash_key(key);
    size_t first_tomb = static_cast<size_t>(-1);  // índice do 1º tombstone

    while (true) {
        if (table_[h].state == State::EMPTY) {
            // Inserir aqui (ou na posição da 1ª lápide, se houver)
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
                // Atualização: apenas troca o ponteiro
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
        if (table_[h].state == State::EMPTY) return;  // não encontrado
        if (table_[h].state == State::ACTIVE && table_[h].key == key) {
            table_[h].state = State::TOMBSTONE;
            table_[h].value = nullptr;
            count_--;
            tombstones_++;
            check_shrink();  // pode fazer resize; não acessa table_[h] depois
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
