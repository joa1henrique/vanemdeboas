INPUT = entrada.txt

build: main.cpp veb.cpp hashtable.cpp
	g++ -O2 -std=c++17 -Wall -o veb_tree.exe main.cpp veb.cpp hashtable.cpp

run: veb_tree.exe
	./veb_tree.exe $(INPUT)
