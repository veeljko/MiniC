#pragma once
#include "lexer/token/token.hpp"
#include "parser/ast.hpp"
#include <map>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct Variable {
    Token name;
    Kind type;
};

class NameResolver {
public:
    struct TokenLess {
        bool operator()(const Token& left, const Token& right) const;
    };

    using Variables = std::map<Token, Variable, TokenLess>;

    explicit NameResolver(std::ostream& out);
    Variables analyze(const ast::Program& program);

private:
    struct Scope;
    std::ostream& out;
    std::vector<std::map<std::string, Variable>> scopes;
    Variables variables;
    int depth = 0;

    void analyzeBlock(const ast::Block& block, std::string_view label);
    void analyzeStatement(const ast::Stmt& stmt);
    void analyzeBranch(const ast::Stmt& stmt, std::string_view label);
    void analyzeExpression(const ast::Expr& expression);
    void analyzeCall(const ast::FunctionCall& call);
    void requireDeclared(const Token& name);
    void enterScope(std::string_view label);
    void exitScope();

    void line(const std::string& text) const;
    std::string position(const Token& token) const;
    std::invalid_argument error(const Token& token, std::string_view message) const;
};
