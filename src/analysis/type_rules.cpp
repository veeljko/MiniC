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

// Kao requireType, ali int sme tamo gde se ocekuje float
void requireConvertible(Kind actual, Kind expected, const Token& at, const std::string& context) {
    if (actual == INT && expected == FLOAT) return;
    requireType(actual, expected, at, context);
}

static bool isNumber(Kind type) {
    return type == INT || type == FLOAT;
}

static void requireNumber(Kind actual, const Token& at, const std::string& context) {
    if (!isNumber(actual)) {
        throw error(at, context + ": ocekuje se int ili float, dobijen " + typeName(actual));
    }
}

Kind unaryType(const Token& op, Kind operand) {
    if (op.kind == MINUS) {
        requireNumber(operand, op, "unarni operator");
        return operand;
    }
    requireType(operand, BOOL, op, "unarni operator");
    return BOOL;
}

Kind castType(const Token& type, Kind operand) {
    requireNumber(operand, type, "konverzija");
    return type.kind;
}

Kind binaryType(const Token& op, Kind left, Kind right) {
    switch (op.kind) {
        case PLUS: case MINUS: case STAR: case SLASH:
            requireNumber(left, op, "levi operand");
            requireNumber(right, op, "desni operand");
            // Ako je bar jedan float, racuna se u float
            return left == FLOAT || right == FLOAT ? FLOAT : INT;
        case LESS: case LESS_EQUAL: case GREATER: case GREATER_EQUAL:
            requireNumber(left, op, "levi operand");
            requireNumber(right, op, "desni operand");
            return BOOL;
        case EQUAL_EQUAL: case BANG_EQUAL:
            if (left == STRING || right == STRING) {
                throw error(op, "poredjenje stringova nije podrzano");
            }
            if (isNumber(left) && isNumber(right)) return BOOL;
            requireType(right, left, op, "operandi poredjenja jednakosti");
            return BOOL;
        default: throw std::logic_error("Neocekivan binarni operator: " + op.lexeme);
    }
}
}
