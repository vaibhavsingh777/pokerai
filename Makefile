CXXFLAGS := -std=c++17 -Wall -Wextra -Wno-unused-parameter -O2 -Iinclude
CORE := $(wildcard src/*.cpp)
HEADERS := $(wildcard include/poker/*.hpp)

.PHONY: all test web
all: build/pokerai

build/pokerai: app/main.cpp $(CORE) $(HEADERS) Makefile
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(CORE) -o $@

build/tests: tests/test_game.cpp $(CORE) $(HEADERS) Makefile
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(CORE) -o $@

test: build/tests
	./build/tests $(GROUP)

web: build/pokerai
	python3 app/server.py
