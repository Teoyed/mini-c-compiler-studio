#include "minic/codegen.hpp"
#include <sstream>

namespace minic {
namespace {
std::vector<std::string> split(const std::string& s) {
    std::istringstream input(s);
    std::vector<std::string> parts;
    std::string part;
    while (input >> part) parts.push_back(part);
    return parts;
}
}

std::vector<std::string> generate_assembly(const std::vector<std::string>& ir) {
    std::vector<std::string> out;
    for (const auto& line : ir) {
        auto parts = split(line);
        if (parts.empty()) continue;
        if (parts[0].back() == ':') { out.push_back(parts[0]); continue; }
        if (parts[0] == "goto" && parts.size() > 1) { out.push_back("JMP " + parts[1]); continue; }
        if (parts[0] == "if" && parts.size() > 3) {
            out.push_back("LOAD R1, " + parts[1]);
            out.push_back("JNZ R1, " + parts[3]);
            continue;
        }
        if (parts[0] == "return") {
            if (parts.size() > 1) {
                out.push_back("LOAD R1, " + parts[1]);
                out.push_back("RET R1");
            } else out.push_back("RET");
            continue;
        }
        if (parts.size() >= 3 && parts[1] == "=") {
            if (parts.size() >= 4 && parts[2] == "call") {
                std::string function = parts[3];
                if (!function.empty() && function.back() == ',') function.pop_back();
                out.push_back("CALL " + function);
                out.push_back("STORE " + parts[0] + ", R0");
                continue;
            }
            if (parts.size() == 3) {
                out.push_back("LOAD R1, " + parts[2]);
                out.push_back("STORE " + parts[0] + ", R1");
                continue;
            }
            if (parts.size() == 4 && parts[2] == "int_to_float") {
                out.push_back("LOAD R1, " + parts[3]);
                out.push_back("ITOF R1");
                out.push_back("STORE " + parts[0] + ", R1");
                continue;
            }
            if (parts.size() == 4 && parts[2] == "!") {
                out.push_back("LOAD R1, " + parts[3]);
                out.push_back("NOT R1");
                out.push_back("STORE " + parts[0] + ", R1");
                continue;
            }
            if (parts.size() >= 5) {
                const auto& op = parts[3];
                out.push_back("LOAD R1, " + parts[2]);
                const std::string instruction = op == "+" ? "ADD" : op == "-" ? "SUB" :
                    op == "*" ? "MUL" : op == "/" ? "DIV" : "CMP";
                out.push_back(instruction + " R1, " + parts[4]);
                if (op == "==") out.push_back("SETEQ R1");
                else if (op == "!=") out.push_back("SETNE R1");
                else if (op == "<") out.push_back("SETLT R1");
                else if (op == "<=") out.push_back("SETLE R1");
                else if (op == ">") out.push_back("SETGT R1");
                else if (op == ">=") out.push_back("SETGE R1");
                out.push_back("STORE " + parts[0] + ", R1");
            }
        } else if (parts[0] == "param" && parts.size() > 1) {
            out.push_back("PARAM " + parts[1]);
        }
    }
    return out;
}
}
