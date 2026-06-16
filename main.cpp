// main.cpp
// Programa principal: lê arquivo de operações e executa sobre a van Emde Boas.
//
// Uso: ./veb_tree <arquivo.txt>
//
// Formato do arquivo de entrada (uma operação por linha):
//   INC <uint32>   → inclui elemento (sem saída)
//   REM <uint32>   → remove elemento (sem saída; no-op se não existir)
//   SUC <uint32>   → imprime eco da linha + sucessor (ou "+INF")
//   PRE <uint32>   → imprime eco da linha + predecessor (ou "-INF")
//   IMP            → imprime visão do 1º nível da estrutura

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include "veb.h"

int main(int argc, char* argv[]) {
    // -----------------------------------------------------------------------
    // Valida argumentos
    // -----------------------------------------------------------------------
    if (argc < 2) {
        std::cerr << "Uso: " << argv[0] << " <arquivo_de_operacoes.txt>\n";
        return 1;
    }

    std::ifstream file(argv[1]);
    if (!file.is_open()) {
        std::cerr << "Erro: nao foi possivel abrir o arquivo \"" << argv[1] << "\"\n";
        return 1;
    }

    // -----------------------------------------------------------------------
    // Cria a estrutura vEB para universo 2^32
    // -----------------------------------------------------------------------
    // Nota: 1ULL << 32 = 4294967296 (não cabe em uint32_t → usamos uint64_t)
    VEB* veb = new VEB(static_cast<uint64_t>(1) << 32);

    // -----------------------------------------------------------------------
    // Processa operações linha a linha
    // -----------------------------------------------------------------------
    std::string line;
    while (std::getline(file, line)) {
        // Ignora linhas vazias
        if (line.empty()) continue;

        // Remove '\r' em arquivos gerados no Windows (CRLF → LF)
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string        op;
        iss >> op;

        if (op == "INC") {
            // Inclusão: nenhuma saída
            uint32_t val;
            if (iss >> val) {
                veb_insert(veb, val);
            }

        } else if (op == "REM") {
            // Remoção: nenhuma saída; ignora se elemento não existe
            uint32_t val;
            if (iss >> val) {
                if (veb_contains(veb, val)) {
                    veb_remove(veb, val);
                }
            }

        } else if (op == "SUC") {
            // Sucessor: eco da linha + resultado
            uint32_t val;
            if (iss >> val) {
                std::cout << line << "\n";
                int64_t result = veb_successor(veb, val);
                if (result == -1) {
                    std::cout << "+INF\n";
                } else {
                    std::cout << result << "\n";
                }
            }

        } else if (op == "PRE") {
            // Predecessor: eco da linha + resultado
            uint32_t val;
            if (iss >> val) {
                std::cout << line << "\n";
                int64_t result = veb_predecessor(veb, val);
                if (result == -1) {
                    std::cout << "-INF\n";
                } else {
                    std::cout << result << "\n";
                }
            }

        } else if (op == "IMP") {
            // Impressão da estrutura (veb_print já imprime "IMP\n" e o conteúdo)
            veb_print(veb);

        } else {
            // Operação desconhecida: ignora silenciosamente
        }
    }

    // -----------------------------------------------------------------------
    // Libera memória
    // -----------------------------------------------------------------------
    delete veb;

    return 0;
}
