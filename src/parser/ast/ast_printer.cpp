#include "ast_printer.hpp"
#include <filesystem>
#include <format>
#include <fstream>
#include <sstream>

namespace {
using namespace ast;

struct Printer {
    std::ostringstream& out;
    int depth;

    void line(const std::string& text) const {
        out << std::string(depth * 2, ' ') << text << '\n';
    }

    void child(const auto& node) {
        depth++;
        node.accept(*this);
        depth--;
    }

    void visitProgram(const Program& program) {
        line("Program");
        for (const auto& function : program.functions) child(function);
    }

    void visitFunctionDeclaration(const FunctionDeclaration& function) {
        std::string header = "Function " + function.returnType.lexeme + " " + function.name.lexeme + "(";
        for (std::size_t i = 0; i < function.parameters.size(); ++i) {
            if (i > 0) header += ", ";
            header += function.parameters[i].accept(*this);
        }
        line(header + ")");
        child(function.body);
    }

    std::string visitParameter(const Parameter& parameter) const {
        return parameter.type.lexeme + " " + parameter.name.lexeme;
    }

    void visitBlock(const Block& block) {
        line("Block");
        for (const auto& stmt : block.statements) child(stmt);
    }

    void visitVarDeclaration(const VarDeclaration& decl) {
        line("VarDeclaration " + decl.type.lexeme + " " + decl.name.lexeme);
        child(decl.initializer);
    }

    void visitAssign(const Assign& assign) {
        line("Assign " + assign.name.lexeme);
        child(assign.value);
    }

    void visitCallStatement(const CallStatement& stmt) {
        line("CallStatement");
        child(stmt.call);
    }

    void visitPrint(const Print& stmt) {
        line("Print");
        child(stmt.value);
    }

    void visitReturn(const Return& stmt) {
        line("Return");
        child(stmt.value);
    }

    void visitIf(const If& branch) {
        line("If");
        child(branch.condition);
        depth++;
        line("Then");
        child(*branch.thenBranch);
        if (branch.elseBranch) {
            line("Else");
            child(*branch.elseBranch);
        }
        depth--;
    }
    void visitWhile(const While& loop) {
        line("While");
        child(loop.condition);
        child(loop.body);
    }

    void visitIntLiteral(const IntLiteral& number) const {
        line("IntLiteral " + std::to_string(number.value));
    }

    void visitFloatLiteral(const FloatLiteral& number) const {
        line(std::format("FloatLiteral {}", number.value));
    }

    void visitBoolLiteral(const BoolLiteral& literal) const {
        line(literal.value ? "BoolLiteral true" : "BoolLiteral false");
    }

    void visitStringLiteral(const StringLiteral& literal) const {
        line("StringLiteral \"" + literal.value + "\"");
    }

    void visitVarReference(const VarReference& variable) const {
        line("VarReference " + variable.token.lexeme);
    }

    void visitFunctionCall(const FunctionCall& call) {
        line("FunctionCall " + call.name.lexeme);
        for (const auto& argument : call.arguments) child(argument);
    }

    void visitUnary(const Unary& unary) {
        line("Unary " + unary.op.lexeme);
        child(*unary.right);
    }

    void visitCast(const Cast& cast) {
        line("Cast " + cast.type.lexeme);
        child(*cast.value);
    }

    void visitBinary(const Binary& binary) {
        line("Binary " + binary.op.lexeme);
        child(*binary.left);
        child(*binary.right);
    }
};
}

std::string AstPrinter::format(const ast::Program& program) {
    std::ostringstream out;
    Printer printer{out, 0};
    program.accept(printer);
    return out.str();
}

void AstPrinter::print(const ast::Program& program) {
    const auto text = format(program);
    const auto path = std::filesystem::path(MINIC_SOURCE_DIR) / "out" / "ast_output.txt";
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path);
    file << text;
    file.close();
    if (!file) throw std::runtime_error("Neuspesan upis u " + path.string());
}
