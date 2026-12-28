#pragma once
#include "analysis/name_resolver/name_resolver.hpp"

class AutoResolver final {
public:
    AutoResolver() = default;
    explicit AutoResolver(std::ostream& report) : report(&report) {}

    // Upisuje zaključene tipove u AST i u sve veze koje je našao NameResolver.
    void analyze(ast::Program& program, NameResolver::Variables& variables) const;

private:
    std::ostream* report = nullptr;
};
