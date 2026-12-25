#pragma once
#include "ast.hpp"

class AstPrinter {
public:
    static std::string format(const ast::Program& program);
    static void print(const ast::Program& program);
};
