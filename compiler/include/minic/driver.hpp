#pragma once
#include "minic/ast.hpp"
#include <memory>
#include <string>
#include <vector>
namespace minic {
struct Token { std::string kind, value; int line, column; };
extern std::vector<Token> tokens;
extern std::shared_ptr<Program> root;
extern int line_num, column_num;
void reset_driver();
}
