# Estrutura van Emde Boas com Espaço Linear (Trabalho 2 - EDA)

Este repositório contém a implementação em **C++** (versão **C++17**) de uma árvore **van Emde Boas (vEB)** otimizada para espaço linear ($O(n)$ no número de elementos presentes) para chaves de até 32 bits ($U = 2^{32}$). 

A economia de espaço é alcançada substituindo os arrays estáticos de ponteiros dos clusters por tabelas de dispersão dinâmicas (`HashTable`) com suporte a redimensionamento automático.

---

## Estruturas e Funções

O projeto está organizado da seguinte forma, com as estruturas e funções declaradas em seus respectivos arquivos:

### 1. `hashtable.h` e `hashtable.cpp`
Estes arquivos definem e implementam a tabela de dispersão customizada.

* **Estrutura `HashTable` (Classe)**: Implementa a tabela hash com endereçamento aberto.
  * **Estrutura Interna `Slot`**: Representa cada posição da tabela, contendo uma chave (`uint32_t`), um valor (ponteiro `VEB*`) e um estado (`EMPTY`, `ACTIVE`, `TOMBSTONE`).
* **Funções/Métodos Principais**:
  * `insert(uint32_t key, VEB* value)`: Insere ou atualiza um par chave-valor.
  * `get(uint32_t key)`: Retorna o ponteiro associado à chave.
  * `contains(uint32_t key)`: Verifica se a chave existe na tabela.
  * `remove(uint32_t key)`: Remove uma entrada marcando-a como tombstone.
  * `hash_key(uint32_t key)`: Função hash multiplicativa de Knuth.
  * `resize(size_t new_cap)`, `check_grow()`, `check_shrink()`: Funções para controle dinâmico do tamanho da tabela.

### 2. `veb.h` e `veb.cpp`
Definem e implementam a árvore van Emde Boas e suas operações.

* **Estrutura `VEB` (Struct)**: Representa um nó da árvore.
  * Campos: `u` (tamanho do universo), `min_val` (valor mínimo), `max_val` (valor máximo), `summary` (ponteiro para a estrutura de resumo), `clusters` (tabela `HashTable` que mapeia sub-árvores).
* **Funções Principais**:
  * `veb_insert(VEB* V, uint32_t x)`: Insere o elemento `x` na estrutura.
  * `veb_remove(VEB* V, uint32_t x)`: Remove o elemento `x` da estrutura.
  * `veb_contains(VEB* V, uint32_t x)`: Verifica se `x` pertence à estrutura.
  * `veb_successor(VEB* V, uint32_t x)`: Retorna o sucessor de `x`.
  * `veb_predecessor(VEB* V, uint32_t x)`: Retorna o predecessor de `x`.
  * `veb_print(VEB* V)`: Imprime a estrutura.
  * Funções auxiliares matemáticas: `veb_lower_sqrt(u)`, `veb_upper_sqrt(u)`, `veb_high(x, u)`, `veb_low(x, u)`, `veb_index(h, l, u)`.

### 3. `main.cpp`
Ponto de entrada do programa.

* **Função Principal**:
  * `main(int argc, char* argv[])`: Lê o arquivo de entrada passado como argumento, identifica as operações (`INC`, `REM`, `SUC`, `PRE`, `IMP`) e realiza as chamadas correspondentes na estrutura `VEB`.

---

## Como rodar o programa

O projeto inclui um arquivo `Makefile` para facilitar a compilação e execução. A compilação necessita do GCC/G++ com suporte a **C++17**.

### Compilar (Build)
Para compilar o código e gerar o executável `programa.exe`, execute o seguinte comando no terminal (estando no diretório do projeto):
```bash
make build
```

### Executar (Run)
Para rodar o programa com o arquivo de entrada padrão (`entrada.txt`), execute:
```bash
make run
```

Caso deseje passar um arquivo de entrada diferente (ex: `testes.txt`), você pode substituir a variável `INPUT` durante a chamada:
```bash
make run INPUT=testes.txt
```

### Testar (Test)
Para executar os testes automatizados comparando a saída do programa com a saída esperada (usando `entrada.txt` e `saida_esperada.txt` via `diff`), execute:
```bash
make test
```
Isso gerará o arquivo `diferencas.txt`. Se o arquivo estiver vazio, significa que a saída do programa corresponde exatamente à saída esperada.

> [!NOTE]
> O comando `diff` no Makefile utiliza a flag `-Z` (`--ignore-trailing-space`). Isso foi adicionado para ignorar diferenças de espaços em branco no final de linhas e evitar falhas de execução no `make` devido à ausência de quebra de linha (erro `\ No newline at end of file`) no final do arquivo de saída esperada, o que costuma variar de acordo com o editor de texto ou o sistema operacional.
