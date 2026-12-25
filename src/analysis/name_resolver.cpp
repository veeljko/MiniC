#include "name_resolver.hpp"
#include <tuple>

bool NameResolver::TokenLess::operator()(const Token& left, const Token& right) const {
    return std::tie(left.line, left.column, left.kind, left.lexeme)
         < std::tie(right.line, right.column, right.kind, right.lexeme);
}

NameResolver::NameResolver(std::ostream& out) : out(out) {}

// Zatvara opseg i kada analiza baci izuzetak.
struct NameResolver::Scope {
    NameResolver& resolver;

    Scope(NameResolver& resolver, std::string_view label) : resolver(resolver) {
        resolver.enterScope(label);
    }

    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    ~Scope() { resolver.exitScope(); }
};

NameResolver::Variables NameResolver::analyze(const ast::Program& program) {
    scopes.clear();
    variables.clear();
    depth = 0;

    for (const auto& function : program.functions) {
        Scope scope(*this, "funkcija " + function.name.lexeme);
        for (const auto& parameter : function.parameters) {
            const Token& name = parameter.name;
            Variable variable{name, parameter.type.kind};
            auto [it, inserted] = scopes.back().emplace(name.lexeme, variable);
            if (!inserted) {
                throw error(name, "parametar je već deklarisan (prvi put "
                            + position(it->second.name) + ")");
            }
            variables.emplace(name, variable);
            line("parametar " + name.lexeme + ": " + parameter.type.lexeme
                 + " @" + position(name));
        }

        for (const auto& stmt : function.body.statements) {
            analyzeStatement(stmt);
        }
    }
    return variables;
}

void NameResolver::analyzeBlock(const ast::Block& block, std::string_view label) {
    Scope scope(*this, label);
    for (const auto& stmt : block.statements) {
        analyzeStatement(stmt);
    }
}

void NameResolver::analyzeStatement(const ast::Stmt& stmt) {
    if (const auto* block = std::get_if<ast::Block>(&stmt.node)) {
        analyzeBlock(*block, "blok");
    } else if (const auto* decl = std::get_if<ast::VarDeclaration>(&stmt.node)) {
        const Token& name = decl->name;
        auto previous = scopes.back().find(name.lexeme);
        if (previous != scopes.back().end()) {
            throw error(name, "ime je već deklarisano u ovom bloku (prvi put "
                        + position(previous->second.name) + ")");
        }

        // Novo ime postaje vidljivo tek posle inicijalizatora.
        analyzeExpression(decl->initializer);
        Variable variable{name, decl->type.kind};
        scopes.back().emplace(name.lexeme, variable);
        variables.emplace(name, variable);
        line("deklaracija " + name.lexeme + ": " + decl->type.lexeme + " @" + position(name));
    } else if (const auto* assign = std::get_if<ast::Assign>(&stmt.node)) {
        requireDeclared(assign->name);
        analyzeExpression(assign->value);
    } else if (const auto* call = std::get_if<ast::CallStatement>(&stmt.node)) {
        analyzeCall(call->call);
    } else if (const auto* print = std::get_if<ast::Print>(&stmt.node)) {
        analyzeExpression(print->value);
    } else if (const auto* returned = std::get_if<ast::Return>(&stmt.node)) {
        analyzeExpression(returned->value);
    } else if (const auto* branch = std::get_if<ast::If>(&stmt.node)) {
        analyzeExpression(branch->condition);
        analyzeBranch(*branch->thenBranch, "if grana");
        if (branch->elseBranch) analyzeBranch(*branch->elseBranch, "else grana");
    } else if (const auto* loop = std::get_if<ast::While>(&stmt.node)) {
        analyzeExpression(loop->condition);
        analyzeBlock(loop->body, "while blok");
    }
}

/** Deklaracija bez zagrada u if grani važi samo u toj grani. */
void NameResolver::analyzeBranch(const ast::Stmt& stmt, std::string_view label) {
    if (const auto* block = std::get_if<ast::Block>(&stmt.node)) {
        analyzeBlock(*block, label);
        return;
    }
    Scope scope(*this, label);
    analyzeStatement(stmt);
}

void NameResolver::analyzeExpression(const ast::Expr& expression) {
    if (const auto* reference = std::get_if<ast::VarReference>(&expression.node)) {
        requireDeclared(reference->token);
    } else if (const auto* call = std::get_if<ast::FunctionCall>(&expression.node)) {
        analyzeCall(*call);
    } else if (const auto* unary = std::get_if<ast::Unary>(&expression.node)) {
        analyzeExpression(*unary->right);
    } else if (const auto* binary = std::get_if<ast::Binary>(&expression.node)) {
        analyzeExpression(*binary->left);
        analyzeExpression(*binary->right);
    }
}

void NameResolver::analyzeCall(const ast::FunctionCall& call) {
    for (const auto& argument : call.arguments) {
        analyzeExpression(argument);
    }
}

void NameResolver::requireDeclared(const Token& name) {
    for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
        auto it = scope->find(name.lexeme);
        if (it == scope->end()) continue;

        variables.emplace(name, it->second);
        line("upotreba " + name.lexeme + " @" + position(name)
             + " → deklaracija @" + position(it->second.name));
        return;
    }
    throw error(name, "ime nije deklarisano u vidljivom opsegu");
}

void NameResolver::enterScope(std::string_view label) {
    line("▸ " + std::string(label));
    scopes.emplace_back();
    depth++;
}

void NameResolver::exitScope() {
    scopes.pop_back();
    depth--;
}

std::string NameResolver::position(const Token& token) const {
    return std::to_string(token.line) + ":" + std::to_string(token.column);
}

std::invalid_argument NameResolver::error(const Token& token, std::string_view message) const {
    return std::invalid_argument("Semantička greška " + std::to_string(token.line) + ":"
        + std::to_string(token.column) + " kod '" + (token.kind == EF ? "EOF" : token.lexeme)
        + "': " + std::string(message));
}

void NameResolver::line(const std::string& text) const {
    out << std::string(depth * 2, ' ') << text << '\n';
}
