#pragma once
#include "parser/ast/ast.hpp"
#include <map>
#include <ostream>
#include <stdexcept>
#include <string_view>

class FunctionResolver final {
public:
    //Ovde koristimo ast cvor FunctionDeclaration zato sto kasnije hocemo da mapiramo
    //FunctionCall sa njenim FunctionDeclaration
    //A trenutno u ovom kodu samo za svako definisanje funkcije, mi cuvamo njenu deklaraciju
    //jer u ast::FunctionDeclaration imamo njen body i njen return type
    using Functions = std::map<std::string, const ast::FunctionDeclaration*>;

    FunctionResolver() = default;
    explicit FunctionResolver(std::ostream& report);

    /** f(int x) → f#I; f(int x, bool y) → f#IB; fI() → fI#. */
    static std::string signature(std::string_view name, const std::vector<Kind>& parameterTypes);
    static std::string signature(const ast::FunctionDeclaration& function);

    // Tabela pokazuje na deklaracije u programu. Ne menjati vektor funkcija dok se koristi.
    Functions analyze(const ast::Program& program) const;
    Functions analyze(const ast::Program&&) const = delete;

private:
    std::ostream* report = nullptr;
    static std::invalid_argument error(const Token& token, std::string_view message);
};
