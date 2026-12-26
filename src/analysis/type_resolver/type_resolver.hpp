#pragma once
#include "analysis/function_resolver/function_resolver.hpp"
#include "analysis/name_resolver/name_resolver.hpp"
#include <unordered_map>

class TypeResolver final {
public:
    // Ključevi označavaju konkretne čvorove AST-a. Program mora ostati živ i neizmenjen.
    struct Result {
        const std::unordered_map<const ast::Expr*, Kind> expressionTypes;
        const std::unordered_map<const ast::FunctionCall*, const ast::FunctionDeclaration*> calls;
    };

    TypeResolver() = default;
    explicit TypeResolver(std::ostream& report);

    Result analyze(const ast::Program& program,
                   const NameResolver::Variables& variables,
                   const FunctionResolver::Functions& functions) const;
    Result analyze(const ast::Program&&, const NameResolver::Variables&,
                   const FunctionResolver::Functions&) const = delete;

private:
    struct Context {
        // Veze tokena sa promenljivama koje je odredio NameResolver.
        const NameResolver::Variables& variables;
        // Tabela potpisa koju je napravio FunctionResolver.
        const FunctionResolver::Functions& functions;
        // Očekivani povratni tip trenutno analizirane funkcije.
        Kind returnType = EF;
        // Za svaki expresion racunamo njegov return type
        std::unordered_map<const ast::Expr*, Kind> expressionTypes;
        // Mapiramo poziv funkcija sa odredjenom definicijom tj deklaracijom funkcije
        std::unordered_map<const ast::FunctionCall*, const ast::FunctionDeclaration*> calls;
    };

    void analyzeBlock(const ast::Block& block, Context& ctx) const;
    void analyzeStatement(const ast::Stmt& stmt, Context& ctx) const;
    Kind analyzeExpression(const ast::Expr& expr, Context& ctx) const;
    Kind analyzeCall(const ast::FunctionCall& call, Context& ctx) const;
    Kind analyzeBinary(const ast::Binary& binary, Context& ctx) const;
    static Kind variableType(const Token& name, const Context& ctx);
    static bool guaranteesReturn(const ast::Block& block);
    static bool guaranteesReturn(const ast::Stmt& stmt);
    void line(const std::string& text) const;

    std::ostream* report = nullptr;
};
