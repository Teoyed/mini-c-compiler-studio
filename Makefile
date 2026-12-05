CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Icompiler/include -Ibuild
all: build/minic
build:
	mkdir -p build
build/parser.stamp: compiler/src/parser.y | build
	bison -d -o build/parser.cpp --defines=build/parser.hpp compiler/src/parser.y
	touch $@
build/parser.cpp build/parser.hpp: build/parser.stamp
	@test -f $@ || { rm -f build/parser.stamp; $(MAKE) build/parser.stamp; }
build/lexer.cpp: compiler/src/lexer.l build/parser.stamp | build
	flex -o $@ compiler/src/lexer.l
build/minic: build/parser.cpp build/lexer.cpp compiler/src/main.cpp compiler/src/ast.cpp compiler/src/semantic.cpp compiler/src/ir.cpp compiler/src/codegen.cpp
	$(CXX) $(CXXFLAGS) -o $@ compiler/src/main.cpp compiler/src/ast.cpp compiler/src/semantic.cpp compiler/src/ir.cpp compiler/src/codegen.cpp build/parser.cpp build/lexer.cpp
clean:
	rm -rf build
.PHONY: all clean
