#pragma once
#include "lexer/token/token.hpp"
#include <memory>
#include <variant>
#include <vector>

namespace ast {
struct Expr;
struct Stmt;

struct IntLiteral {
    int value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitIntLiteral(*this);
    }
};

struct FloatLiteral {
    float value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitFloatLiteral(*this);
    }
};

struct BoolLiteral {
    bool value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitBoolLiteral(*this);
    }
};

struct StringLiteral {
    std::string value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitStringLiteral(*this);
    }
};

struct VarReference {
    Token token;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitVarReference(*this);
    }
};

struct FunctionCall {
    Token name;
    std::vector<Expr> arguments;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitFunctionCall(*this);
    }
};

struct Unary {
    Token op;
    std::unique_ptr<Expr> right;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitUnary(*this);
    }
};

// (int) izraz ili (float) izraz
struct Cast {
    Token type;
    std::unique_ptr<Expr> value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitCast(*this);
    }
};

struct Binary {
    std::unique_ptr<Expr> left;
    Token op;
    std::unique_ptr<Expr> right;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitBinary(*this);
    }
};

struct Expr {
    std::variant<IntLiteral, FloatLiteral, BoolLiteral, StringLiteral, VarReference,
                 FunctionCall, Unary, Cast, Binary> node;

    decltype(auto) accept(auto& visitor) const {
        //std:visit ce samo da odredi kojoj struktui pripada node
        //i pozvace njegovu odgovarajucu .accept funkciju
        return std::visit([&](const auto& value) -> decltype(auto) {
            return value.accept(visitor);
        }, node);
    }
};

struct Block {
    std::vector<Stmt> statements;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitBlock(*this);
    }
};

struct VarDeclaration {
    Token type;
    Token name;
    Expr initializer;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitVarDeclaration(*this);
    }
};

struct Assign {
    Token name;
    Expr value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitAssign(*this);
    }
};

struct CallStatement {
    FunctionCall call;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitCallStatement(*this);
    }
};

struct Print {
    Expr value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitPrint(*this);
    }
};

struct Return {
    Token keyword;
    Expr value;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitReturn(*this);
    }
};

struct If {
    Token keyword;
    Expr condition;
    std::unique_ptr<Stmt> thenBranch;
    std::unique_ptr<Stmt> elseBranch;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitIf(*this);
    }
};

struct While {
    Token keyword;
    Expr condition;
    Block body;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitWhile(*this);
    }
};

struct Stmt {
    std::variant<Block, VarDeclaration, Assign, CallStatement, Print, Return, If, While> node;

    decltype(auto) accept(auto& visitor) const {
        //std:visit ce samo da odredi kojoj struktui pripada node
        //i pozvace njegovu odgovarajucu .accept funkciju
        return std::visit([&](const auto& value) -> decltype(auto) {
            return value.accept(visitor);
        }, node);
    }
};

struct Parameter {
    Token type;
    Token name;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitParameter(*this);
    }
};

struct FunctionDeclaration {
    Token returnType;
    Token name;
    std::vector<Parameter> parameters;
    Block body;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitFunctionDeclaration(*this);
    }
};

struct Program {
    std::vector<FunctionDeclaration> functions;

    decltype(auto) accept(auto& visitor) const {
        return visitor.visitProgram(*this);
    }
};
} // namespace ast
