// hashtable.h
// Mapeia chaves uint32_t para os clusters (VEB*).
//
// Redimensionamento dinâmico (table doubling/halving) para otimizar espaço.
// Uso de estado explícito por slot em vez de chaves sentinelas.


#pragma once
#include <cstdint>
#include <cstddef>

struct VEB;

class HashTable {
public:
    HashTable();
    ~HashTable();

    // Impede cópias para evitar ponteiros duplicados e bugs de memória
    HashTable(const HashTable&)            = delete;
    HashTable& operator=(const HashTable&) = delete;

    void   insert(uint32_t key, VEB* value);

    VEB*   get(uint32_t key) const;

    bool   contains(uint32_t key) const;

    // Remove o item da tabela, mas não desaloca a memória do cluster.
    void   remove(uint32_t key);

    // Desaloca da memória todos os clusters da tabela. Chamado no destrutor.
    void   delete_all_values();

    // Número de entradas ativas.
    size_t size() const;

private:
    enum class State : uint8_t { EMPTY = 0, ACTIVE = 1, TOMBSTONE = 2 };

    struct Slot {
        uint32_t key;
        VEB*     value;
        State    state;
    };

    Slot*   table_;
    size_t  capacity_;    // sempre potência de 2
    size_t  count_;       // entradas ACTIVE
    size_t  tombstones_;  // entradas TOMBSTONE

    static const size_t MIN_CAPACITY = 8;

    // Hash multiplicativo de Knuth para chaves uint32_t
    size_t  hash_key(uint32_t key) const;

    // Reconstrói a tabela com nova capacidade (elimina tombstones)
    void    resize(size_t new_cap);

    // Verifica e aplica doubling (fator de carga total > 75%)
    void    check_grow();

    // Verifica e aplica halving (fator de carga ativo < 25%)
    void    check_shrink();
};
