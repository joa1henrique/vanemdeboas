INPUT = entrada.txt

build: main.cpp veb.cpp hashtable.cpp
	g++ -O2 -std=c++17 -Wall -o programa.exe main.cpp veb.cpp hashtable.cpp

run: programa.exe
	./programa.exe $(INPUT)

test: programa.exe
	./programa.exe entrada.txt > saida.txt
	diff -Z saida.txt saida_esperada.txt > diferencas.txt
	@echo "Teste concluído. Verifique o arquivo 'diferencas.txt' (se estiver vazio, as saídas são idênticas)."
