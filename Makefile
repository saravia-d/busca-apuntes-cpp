CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude

BUSCADOR := src/buscador.cpp
CABECERA := include/apuntes/buscador.hpp

.PHONY: all test clean
all: build/busca-apuntes

build:
	mkdir -p build

build/busca-apuntes: src/main.cpp src/herramientas.cpp src/herramientas.hpp $(BUSCADOR) $(CABECERA) | build
	$(CXX) -std=c++20 $(CXXFLAGS) $(CPPFLAGS) src/main.cpp src/herramientas.cpp $(BUSCADOR) -o $@ $(LDFLAGS)

build/pruebas-apuntes: tests/pruebas.cpp $(BUSCADOR) $(CABECERA) | build
	$(CXX) -std=c++20 $(CXXFLAGS) $(CPPFLAGS) tests/pruebas.cpp $(BUSCADOR) -o $@ $(LDFLAGS)

test: build/pruebas-apuntes
	./build/pruebas-apuntes

clean:
	rm -f build/busca-apuntes build/pruebas-apuntes
