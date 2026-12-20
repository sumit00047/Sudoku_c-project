CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic

LIB_SRC = sha256.cpp auth.cpp sudoku.cpp

all: sudoku_solver

sudoku_solver: main.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) -o $@ main.cpp $(LIB_SRC)

test_core: test_core.cpp $(LIB_SRC)
	$(CXX) $(CXXFLAGS) -o $@ test_core.cpp $(LIB_SRC)

test: test_core
	./test_core

clean:
	rm -rf sudoku_solver test_core test_users_tmp
