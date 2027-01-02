#include "type_rules.hpp"

namespace type_rules {
std::string typeName(Kind type) {
    switch (type) {
        case INT: return "int";
        case FLOAT: return "float";
        case BOOL: return "bool";
        case STRING: return "string";
        default: throw std::logic_error("Neocekivan tip: " + std::to_string(type));
    }
}

std::string position(const Token& token) {
    return std::to_string(token.line) + ":" + std::to_string(token.column);
}

std::invalid_argument error(const Token& token, const std::string& message) {
    return std::invalid_argument("Semanticka greska " + position(token)
        + " kod '" + token.lexeme + "': " + message);
}

void requireType(Kind actual, Kind expected, const Token& at, const std::string& context) {
    if (actual != expected) {
        throw error(at, context + ": ocekuje se " + typeName(expected)
                    + ", dobijen " + typeName(actual));
    }
}

Kind unaryType(const Token& op, Kind operand) {
    Kind type = op.kind == MINUS ? INT : BOOL;
    requireType(operand, type, op, "unarni operator");
    return type;
}

Kind binaryType(const Token& op, Kind left, Kind right) {
    switch (op.kind) {
        case PLUS: case MINUS: case STAR: case SLASH:
            requireType(left, INT, op, "levi operand");
            requireType(right, INT, op, "desni operand");
            return INT;
        case LESS: case LESS_EQUAL: case GREATER: case GREATER_EQUAL:
            requireType(left, INT, op, "levi operand");
            requireType(right, INT, op, "desni operand");
            return BOOL;
        case EQUAL_EQUAL: case BANG_EQUAL:
            if (left == STRING || right == STRING) {
                throw error(op, "poredjenje stringova nije podrzano");
            }
            requireType(right, left, op, "operandi poredjenja jednakosti");
            return BOOL;
        default: throw std::logic_error("Neocekivan binarni operator: " + op.lexeme);
    }
}
}
