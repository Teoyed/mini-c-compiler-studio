#include "minic/ir.hpp"
#include <cmath>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <unordered_map>

namespace minic {
namespace {
std::optional<std::string> constant(const NodePtr& n) {
    if (auto literal = std::dynamic_pointer_cast<Literal>(n)) return literal->value;
    auto binary = std::dynamic_pointer_cast<Binary>(n);
    if (!binary) return {};
    auto left = constant(binary->left), right = constant(binary->right);
    if (!left || !right) return {};
    if (binary->op == "unary!" && (*right == "true" || *right == "false"))
        return *right == "true" ? "false" : "true";
    if ((binary->op == "&&" || binary->op == "||") &&
        (*left == "true" || *left == "false") && (*right == "true" || *right == "false")) {
        const bool lhs = *left == "true", rhs = *right == "true";
        return (binary->op == "&&" ? lhs && rhs : lhs || rhs) ? "true" : "false";
    }
    if ((binary->op == "==" || binary->op == "!=") &&
        (*left == "true" || *left == "false") && (*right == "true" || *right == "false")) {
        const bool equal = *left == *right;
        return (binary->op == "==" ? equal : !equal) ? "true" : "false";
    }
    char* leftEnd = nullptr;
    char* rightEnd = nullptr;
    const double lhs = std::strtod(left->c_str(), &leftEnd);
    const double rhs = std::strtod(right->c_str(), &rightEnd);
    if (!leftEnd || *leftEnd || !rightEnd || *rightEnd || (binary->op == "/" && rhs == 0)) return {};
    if (binary->op == "==") return lhs == rhs ? "true" : "false";
    if (binary->op == "!=") return lhs != rhs ? "true" : "false";
    if (binary->op == "<") return lhs < rhs ? "true" : "false";
    if (binary->op == "<=") return lhs <= rhs ? "true" : "false";
    if (binary->op == ">") return lhs > rhs ? "true" : "false";
    if (binary->op == ">=") return lhs >= rhs ? "true" : "false";
    const double value = binary->op == "+" ? lhs + rhs : binary->op == "-" ? lhs - rhs :
        binary->op == "*" ? lhs * rhs : binary->op == "/" ? lhs / rhs : std::nan("");
    if (std::isnan(value)) return {};
    std::ostringstream result;
    result << value;
    return result.str();
}

bool isNumeric(const std::string& type) { return type == "int" || type == "float"; }
std::string commonNumeric(const std::string& left, const std::string& right) {
    if (!isNumeric(left) || !isNumeric(right)) return {};
    return left == "float" || right == "float" ? "float" : "int";
}
bool equalsNumber(const std::optional<std::string>& value, double expected) {
    if (!value) return false;
    char* end = nullptr;
    const double number = std::strtod(value->c_str(), &end);
    return end && *end == '\0' && number == expected;
}

struct FunctionType {
    std::string result;
    std::vector<std::string> params;
};

struct Generator {
    int temp = 0, label = 0;
    std::vector<std::string> code;
    std::vector<std::unordered_map<std::string, std::string>> scopes{std::unordered_map<std::string, std::string>{}};
    std::unordered_map<std::string, FunctionType> functions;
    std::string returnType;

    std::string lookupType(const std::string& name) const {
        for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
            auto found = scope->find(name);
            if (found != scope->end()) return found->second;
        }
        return {};
    }

    std::string typeOf(const NodePtr& node) const {
        if (auto literal = std::dynamic_pointer_cast<Literal>(node)) {
            if (literal->value == "true" || literal->value == "false") return "bool";
            return literal->value.find('.') == std::string::npos ? "int" : "float";
        }
        if (auto identifier = std::dynamic_pointer_cast<Identifier>(node)) return lookupType(identifier->name);
        if (auto call = std::dynamic_pointer_cast<Call>(node)) {
            auto found = functions.find(call->name);
            return found == functions.end() ? std::string{} : found->second.result;
        }
        if (auto binary = std::dynamic_pointer_cast<Binary>(node)) {
            if (binary->op == "unary!") return "bool";
            if (binary->op == "&&" || binary->op == "||" || binary->op == "==" || binary->op == "!=" ||
                binary->op == "<" || binary->op == "<=" || binary->op == ">" || binary->op == ">=") return "bool";
            if (binary->op == "unary-") return typeOf(binary->right);
            return commonNumeric(typeOf(binary->left), typeOf(binary->right));
        }
        return {};
    }

    std::string convert(std::string value, const std::string& source, const std::string& target) {
        if (source != "int" || target != "float") return value;
        auto result = "t" + std::to_string(++temp);
        code.push_back(result + " = int_to_float " + value);
        return result;
    }

    std::string expr(const NodePtr& node) {
        if (auto literal = std::dynamic_pointer_cast<Literal>(node)) return literal->value;
        if (auto identifier = std::dynamic_pointer_cast<Identifier>(node)) return identifier->name;
        if (auto call = std::dynamic_pointer_cast<Call>(node)) {
            auto signature = functions.find(call->name);
            for (size_t i = 0; i < call->args.size(); ++i) {
                auto argumentType = typeOf(call->args[i]);
                auto value = expr(call->args[i]);
                if (signature != functions.end() && i < signature->second.params.size())
                    value = convert(value, argumentType, signature->second.params[i]);
                code.push_back("param " + value);
            }
            auto result = "t" + std::to_string(++temp);
            code.push_back(result + " = call " + call->name + ", " + std::to_string(call->args.size()));
            return result;
        }
        if (auto binary = std::dynamic_pointer_cast<Binary>(node)) {
            if (binary->op == "&&" || binary->op == "||") {
                const auto left = constant(binary->left), right = constant(binary->right);
                if (binary->op == "&&") {
                    if (left == std::optional<std::string>("false")) return "false";
                    if (left == std::optional<std::string>("true")) return expr(binary->right);
                    if (right == std::optional<std::string>("true")) return expr(binary->left);
                    if (right == std::optional<std::string>("false")) { expr(binary->left); return "false"; }
                } else {
                    if (left == std::optional<std::string>("true")) return "true";
                    if (left == std::optional<std::string>("false")) return expr(binary->right);
                    if (right == std::optional<std::string>("false")) return expr(binary->left);
                    if (right == std::optional<std::string>("true")) { expr(binary->left); return "true"; }
                }
            }
            if (auto folded = constant(node)) return *folded;
            const auto leftConstant = constant(binary->left), rightConstant = constant(binary->right);
            const auto resultType = typeOf(node);
            if ((binary->op == "+" && equalsNumber(leftConstant, 0)) ||
                (binary->op == "+" && equalsNumber(rightConstant, 0)) ||
                (binary->op == "-" && equalsNumber(rightConstant, 0)) ||
                (binary->op == "*" && equalsNumber(leftConstant, 1)) ||
                (binary->op == "*" && equalsNumber(rightConstant, 1)) ||
                (binary->op == "/" && equalsNumber(rightConstant, 1))) {
                const bool useLeft = (binary->op == "+" && equalsNumber(rightConstant, 0)) ||
                    (binary->op == "-" && equalsNumber(rightConstant, 0)) ||
                    (binary->op == "*" && equalsNumber(rightConstant, 1)) ||
                    binary->op == "/";
                const auto& operand = useLeft ? binary->left : binary->right;
                const auto operandType = typeOf(operand);
                return convert(expr(operand), operandType, resultType);
            }
            auto result = "t" + std::to_string(++temp);
            if (binary->op == "unary!") {
                auto value = expr(binary->right);
                code.push_back(result + " = ! " + value);
                return result;
            }
            if (binary->op == "&&") {
                auto left = expr(binary->left);
                auto rightLabel = "L" + std::to_string(++label);
                auto endLabel = "L" + std::to_string(++label);
                code.push_back("if " + left + " goto " + rightLabel);
                code.push_back(result + " = false");
                code.push_back("goto " + endLabel);
                code.push_back(rightLabel + ":");
                auto right = expr(binary->right);
                code.push_back(result + " = " + right);
                code.push_back(endLabel + ":");
                return result;
            }
            if (binary->op == "||") {
                auto left = expr(binary->left);
                auto trueLabel = "L" + std::to_string(++label);
                auto endLabel = "L" + std::to_string(++label);
                code.push_back("if " + left + " goto " + trueLabel);
                auto right = expr(binary->right);
                code.push_back(result + " = " + right);
                code.push_back("goto " + endLabel);
                code.push_back(trueLabel + ":");
                code.push_back(result + " = true");
                code.push_back(endLabel + ":");
                return result;
            }

            const auto leftType = typeOf(binary->left);
            const auto rightType = typeOf(binary->right);
            auto left = expr(binary->left);
            auto right = expr(binary->right);
            const auto commonType = commonNumeric(leftType, rightType);
            if (commonType == "float") {
                left = convert(left, leftType, commonType);
                right = convert(right, rightType, commonType);
            }
            const auto op = binary->op == "unary-" ? "-" : binary->op;
            code.push_back(result + " = " + left + " " + op + " " + right);
            return result;
        }
        return "?";
    }

    void stmt(const NodePtr& node) {
        if (auto declaration = std::dynamic_pointer_cast<VarDecl>(node)) {
            scopes.back()[declaration->name] = declaration->type;
            if (declaration->init) {
                auto sourceType = typeOf(declaration->init);
                auto value = expr(declaration->init);
                value = convert(value, sourceType, declaration->type);
                code.push_back(declaration->name + " = " + value);
            }
        } else if (auto assignment = std::dynamic_pointer_cast<Assign>(node)) {
            auto targetType = lookupType(assignment->name);
            auto sourceType = typeOf(assignment->value);
            auto value = expr(assignment->value);
            value = convert(value, sourceType, targetType);
            code.push_back(assignment->name + " = " + value);
        } else if (auto returned = std::dynamic_pointer_cast<Return>(node)) {
            if (returned->value) {
                auto sourceType = typeOf(returned->value);
                auto value = expr(returned->value);
                value = convert(value, sourceType, returnType);
                code.push_back("return " + value);
            } else code.push_back("return");
        } else if (auto expression = std::dynamic_pointer_cast<ExprStmt>(node)) {
            expr(expression->value);
        } else if (auto block = std::dynamic_pointer_cast<Block>(node)) {
            scopes.emplace_back();
            for (auto& item : block->items) stmt(item);
            scopes.pop_back();
        } else if (auto conditional = std::dynamic_pointer_cast<If>(node)) {
            const auto knownCondition = constant(conditional->condition);
            if (knownCondition == std::optional<std::string>("true")) { stmt(conditional->thenBranch); return; }
            if (knownCondition == std::optional<std::string>("false")) {
                if (conditional->elseBranch) stmt(conditional->elseBranch);
                return;
            }
            auto condition = expr(conditional->condition);
            auto yes = "L" + std::to_string(++label), end = "L" + std::to_string(++label);
            code.push_back("if " + condition + " goto " + yes);
            if (conditional->elseBranch) stmt(conditional->elseBranch);
            code.push_back("goto " + end);
            code.push_back(yes + ":");
            stmt(conditional->thenBranch);
            code.push_back(end + ":");
        } else if (auto loop = std::dynamic_pointer_cast<While>(node)) {
            const auto knownCondition = constant(loop->condition);
            if (knownCondition == std::optional<std::string>("false")) return;
            if (knownCondition == std::optional<std::string>("true")) {
                auto head = "L" + std::to_string(++label);
                code.push_back(head + ":");
                stmt(loop->body);
                code.push_back("goto " + head);
                return;
            }
            auto head = "L" + std::to_string(++label), body = "L" + std::to_string(++label), end = "L" + std::to_string(++label);
            code.push_back(head + ":");
            code.push_back("if " + expr(loop->condition) + " goto " + body);
            code.push_back("goto " + end);
            code.push_back(body + ":");
            stmt(loop->body);
            code.push_back("goto " + head);
            code.push_back(end + ":");
        }
    }
};
}

std::vector<std::string> generate_ir(const Program& program) {
    Generator generator;
    for (const auto& item : program.items) {
        if (auto function = std::dynamic_pointer_cast<Function>(item)) {
            FunctionType signature;
            signature.result = function->type;
            for (const auto& parameter : function->params) signature.params.push_back(parameter.first);
            generator.functions[function->name] = std::move(signature);
        }
    }
    for (const auto& item : program.items) {
        if (auto function = std::dynamic_pointer_cast<Function>(item)) {
            if (!function->body) continue;
            generator.returnType = function->type;
            generator.scopes.emplace_back();
            for (const auto& parameter : function->params) generator.scopes.back()[parameter.second] = parameter.first;
            generator.code.push_back(function->name + ":");
            for (const auto& child : function->body->items) generator.stmt(child);
            generator.scopes.pop_back();
        } else generator.stmt(item);
    }
    return generator.code;
}
}
