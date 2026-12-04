#pragma once
#include "minic/ast.hpp"
#include <string>
#include <vector>
namespace minic {
struct Symbol { std::string name,type,kind,scope; int offset=0; std::vector<std::string> parameters; };
std::vector<std::string> analyze(const Program&);
std::vector<Symbol> build_symbols(const Program&);
}
