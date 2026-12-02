CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Iinclude
SRC      := $(wildcard src/*.cpp)
OBJ      := $(patsubst src/%.cpp,build/%.o,$(SRC))
BIN      := fishz

.PHONY: all run test gui run-gui clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build:
	mkdir -p build

run: $(BIN)
	./$(BIN)

# Testes: compila tudo menos o main.cpp junto com tests/testes.cpp
test: $(filter-out build/main.o,$(OBJ)) tests/testes.cpp
	$(CXX) $(CXXFLAGS) $^ -o build/testes
	./build/testes

# Versão com janela (raylib). Usa as mesmas classes de src/, menos o main.cpp.
# Instale a raylib antes com: ./instalar_raylib.sh
GUI_BIN    := fishz_gui
GUI_SRC    := $(wildcard gui/*.cpp)
GUI_OBJ    := $(patsubst gui/%.cpp,build/gui/%.o,$(GUI_SRC))
RAYLIB_INC ?=
RAYLIB_LIB ?= -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

gui: $(GUI_BIN)

$(GUI_BIN): $(filter-out build/main.o,$(OBJ)) $(GUI_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(RAYLIB_LIB)

build/gui/%.o: gui/%.cpp | build
	mkdir -p build/gui
	$(CXX) $(CXXFLAGS) $(RAYLIB_INC) -c $< -o $@

run-gui: $(GUI_BIN)
	./$(GUI_BIN)

clean:
	rm -rf build $(BIN) $(GUI_BIN)
