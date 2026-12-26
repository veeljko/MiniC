#pragma once
#include "ast/ast.hpp"
#include <initializer_list>
#include <stdexcept>
#include <string_view>

/** Rekurzivni spust: svako pravilo gramatike ima svoju metodu. */
class RecursiveParser {
public:
    explicit RecursiveParser(std::vector<Token> tokens);
    ast::Program parse();

private:
    std::vector<Token> tokens;
    std::size_t current = 0;

    ast::FunctionDeclaration functionDecl();
    ast::Parameter parameter();
    ast::Stmt statement();
    ast::VarDeclaration declaration();
    ast::Assign assignment();
    ast::CallStatement callStmt();
    ast::FunctionCall functionCall();
    ast::Print printStmt();
    ast::Return returnStmt();
    ast::If ifStmt();
    ast::While whileStmt();
    ast::Block block();
    ast::Expr expression();
    ast::Expr equality();
    ast::Expr comparison();
    ast::Expr term();
    ast::Expr factor();
    ast::Expr unary();
    ast::Expr primary();

    bool match(std::initializer_list<Kind> kinds);
    Token consume(Kind kind, std::string_view message);
    bool check(Kind kind) const;
    bool checkNext(Kind kind) const;
    const Token& peek() const;
    const Token& previous() const;
    std::invalid_argument error(const Token& token, std::string_view message) const;
};
