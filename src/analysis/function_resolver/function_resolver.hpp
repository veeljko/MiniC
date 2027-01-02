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

    // Bira funkciju za poziv: prvo tacan potpis, pa jedini koji odgovara uz int -> float
    static auto select(const Token& name, const std::vector<Kind>& argumentTypes, const auto& functions) {
        const auto wanted = signature(name.lexeme, argumentTypes);
        auto found = functions.find(wanted);
        if (found != functions.end()) return found;

        for (auto it = functions.begin(); it != functions.end(); ++it) {
            if (!accepts(it->first, wanted)) continue;
            if (found != functions.end()) {
                throw error(name, "poziv " + wanted + " je dvosmislen: " + found->first + " ili " + it->first);
            }
            found = it;
        }
        if (found == functions.end()) throw error(name, "ne postoji potpis " + wanted);
        return found;
    }

    // Tabela pokazuje na deklaracije u programu. Ne menjati vektor funkcija dok se koristi.
    Functions analyze(const ast::Program& program) const;
    Functions analyze(const ast::Program&&) const = delete;

private:
    std::ostream* report = nullptr;
    static bool accepts(const std::string& function, const std::string& call);
    static std::invalid_argument error(const Token& token, std::string_view message);
};
