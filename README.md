# Estrutura van Emde Boas com Espaço Linear (Trabalho 2 - EDA)

Este repositório contém a implementação em **C++** de uma árvore **van Emde Boas (vEB)** otimizada para espaço linear ($O(n)$ no número de elementos presentes) para chaves de até 32 bits ($U = 2^{32}$). 

A economia de espaço é alcançada substituindo os arrays estáticos de ponteiros dos clusters (que exigiriam $O(\sqrt{U})$ de espaço por nível) por tabelas de dispersão dinâmicas (`HashTable`) com suporte a redimensionamento automático (*table doubling/halving*).

---

## Estrutura do Projeto

O projeto é dividido nos seguintes arquivos:

### 1. [`hashtable.h`](file:///c:/Users/jhntr/OneDrive/Documents/UFC/Estruturas%20de%20Dados%20Avançadas/Trabalho2EDA/hashtable.h)
* **Função**: Declara a interface da tabela hash customizada.
* **Detalhes**:
  * Utiliza endereçamento aberto com sondagem linear (*linear probing*) para resolver colisões.
  * Mapeia chaves de tipo `uint32_t` (o índice do cluster) para ponteiros de sub-estruturas vEB (`VEB*`).
  * Usa uma declaração antecipada (`forward declaration`) da estrutura `VEB` para evitar dependência circular entre `hashtable.h` e `veb.h`.

### 2. [`hashtable.cpp`](file:///c:/Users/jhntr/OneDrive/Documents/UFC/Estruturas%20de%20Dados%20Avançadas/Trabalho2EDA/hashtable.cpp)
* **Função**: Implementa os métodos da tabela hash.
* **Detalhes**:
  * **Função Hash**: Multiplicação de Knuth ($\text{hash}(k) = (k \times 2654435769) \pmod{2^{32}}$ adaptado ao tamanho da tabela) para boa distribuição das chaves.
  * **Gerenciamento de Espaço**:
    * **Doubling**: Dobra a capacidade e reorganiza os elementos quando o fator de carga (incluindo chaves ativas e *tombstones* de elementos removidos) supera `0.75`.
    * **Halving**: Reduz a capacidade pela metade quando a quantidade de elementos ativos cai abaixo de `0.25` da capacidade (respeitando a capacidade mínima de 8).
  * **Tombstones**: Marca slots contendo elementos deletados para garantir a corretude da sondagem linear sem perder elementos subsequentes na busca.

### 3. [`veb.h`](file:///c:/Users/jhntr/OneDrive/Documents/UFC/Estruturas%20de%20Dados%20Avançadas/Trabalho2EDA/veb.h)
* **Função**: Define a estrutura do nó da árvore van Emde Boas (`VEB`) e as assinaturas de suas operações de busca, inserção, remoção, sucessor e predecessor.
* **Detalhes**:
  * Cada nó `VEB` possui:
    * `u`: Universo do nó (tamanho máximo de elementos no nível atual).
    * `min_val` e `max_val`: O valor mínimo e máximo armazenados no nó atual. Definidos como `int64_t` para aceitar `-1` representando vazio (já que chaves legítimas podem ocupar todo o intervalo $[0, 2^{32}-1]$).
    * `summary`: Ponteiro para outra árvore vEB de tamanho $\sqrt{u}$ que rastreia quais clusters não estão vazios.
    * `clusters`: A tabela hash `HashTable` que mapeia o índice do cluster ao ponteiro para a respectiva sub-árvore vEB.

### 4. [`veb.cpp`](file:///c:/Users/jhntr/OneDrive/Documents/UFC/Estruturas%20de%20Dados%20Avançadas/Trabalho2EDA/veb.cpp)
* **Função**: Implementa as funções recursivas da árvore vEB.
* **Detalhes**:
  * Utiliza as funções auxiliares de divisão de bits baseadas no tamanho do universo $u$:
    * $\text{upper\_sqrt}(u) = 2^{\lceil \lg(\lg u) / 2 \rceil}$
    * $\text{lower\_sqrt}(u) = 2^{\lfloor \lg(\lg u) / 2 \rfloor}$
    * $\text{high}(x) = \lfloor x / \text{lower\_sqrt}(u) \rfloor$
    * $\text{low}(x) = x \pmod{\text{lower\_sqrt}(u)}$
  * **Otimização Logarítmica**: Usa intrinsics do GCC (`__builtin_ctzll`) para calcular o logaritmo binário de $u$ em tempo $O(1)$, evitando loops ou chamadas pesadas da biblioteca `math.h`.
  * **Alocação Preguiçosa**: Clusters e resumos são inicializados apenas quando um elemento precisa ser inserido naquele caminho, garantindo que o espaço permaneça linear no número de elementos armazenados ($O(n)$).
  * **Operação IMP**: Percorre os clusters na ordem definida pelo resumo, imprimindo o mínimo do nó raiz e depois cada sub-cluster estruturado.

### 5. [`main.cpp`](file:///c:/Users/jhntr/OneDrive/Documents/UFC/Estruturas%20de%20Dados%20Avançadas/Trabalho2EDA/main.cpp)
* **Função**: Ponto de entrada do programa, responsável por receber o arquivo de entrada por parâmetro de linha de comando, analisar e despachar as operações.
* **Detalhes**:
  * Valida a passagem do argumento.
  * Lê e processa o arquivo linha por linha, tolerando quebras de linha no formato Windows (`\r\n`) ou Linux (`\n`).
  * Despacha as seguintes operações diretamente na estrutura vEB de tamanho $2^{32}$:
    * `INC <x>`: Insere $x$ na estrutura (sem retorno visual).
    * `REM <x>`: Remove $x$ da estrutura (sem retorno visual). Se $x$ não existir na estrutura, a operação é ignorada para evitar erros.
    * `SUC <x>`: Busca o menor elemento estritamente maior que $x$. Imprime `SUC <x> <resultado>` (ou `+INF` caso não haja sucessor).
    * `PRE <x>`: Busca o maior elemento estritamente menor que $x$. Imprime `PRE <x> <resultado>` (ou `-INF` caso não haja predecessor).
    * `IMP`: Imprime todos os elementos contidos na estrutura formatados de maneira hierárquica.

---

## Instruções de Compilação e Execução

### Pré-requisitos
* Compilador GCC/G++ com suporte a **C++17** (necessário para o uso correto das diretivas e recursos implementados).

### Compilação (no Linux/Windows com MinGW)
Abra o terminal na pasta do projeto e execute:
```bash
g++ -O2 -std=c++17 -Wall -o veb_tree main.cpp veb.cpp hashtable.cpp
```

### Execução
O executável espera o caminho de um arquivo de texto contendo as instruções como primeiro parâmetro:
```bash
./veb_tree entradas.txt
```
