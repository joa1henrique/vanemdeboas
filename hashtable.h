// hashtable.h
// Tabela de dispersão com endereçamento aberto (linear probing + tombstones).
// Suporta table doubling/halving para manter O(n) espaço.
// Mapeia chaves uint32_t → ponteiros VEB*.
//
// Sentinela: usa campo 'state' por slot (sem conflito com chaves válidas).

#pragma once
#include <cstdint>
#include <cstddef>

// Declaração antecipada para quebrar dependência circular (VEB inclui HashTable)
struct VEB;

class HashTable {
public:
    HashTable();
    ~HashTable();

    // Não copiável (ponteiros de VEB não devem ser duplicados implicitamente)
    HashTable(const HashTable&)            = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Insere ou atualiza (key → value). NÃO transfere ownership do VEB*.
    void   insert(uint32_t key, VEB* value);

    // Retorna o ponteiro associado à chave, ou nullptr se não existir.
    VEB*   get(uint32_t key) const;

    // Verifica existência da chave.
    bool   contains(uint32_t key) const;

    // Remove a entrada (NÃO libera o VEB* associado; cuidado com memory leak).
    void   remove(uint32_t key);

    // Libera (delete) todos os VEB* armazenados. Chamado pelo destrutor de VEB.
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
