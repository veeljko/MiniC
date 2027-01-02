#include "function_resolver.hpp"

namespace {
std::string position(const Token& token) {
    return std::to_string(token.line) + ":" + std::to_string(token.column);
}
}

FunctionResolver::FunctionResolver(std::ostream& report) : report(&report) {}

std::string FunctionResolver::signature(std::string_view name, const std::vector<Kind>& parameterTypes) {
    std::string result(name);
    result += '#';
    for (Kind type : parameterTypes) {
        switch (type) {
            case BOOL: result += 'B'; break;
            case INT: result += 'I'; break;
            case FLOAT: result += 'F'; break;
            case STRING: result += 'S'; break;
            default: throw std::invalid_argument("Nepoznat tip parametra");
        }
    }
    return result;
}
//Funckija radi sledece konvertovanje kako bi lakse poredili funkcije
//f(int x) → f#I; f(int x, bool y) → f#IB; fI() → fI#.
std::string FunctionResolver::signature(const ast::FunctionDeclaration& function) {
    std::vector<Kind> types;
    types.reserve(function.parameters.size());
    for (const auto& parameter : function.parameters) {
        types.push_back(parameter.type.kind);
    }
    return signature(function.name.lexeme, types);
}

// f#FI prima poziv f#II, jer int moze da postane float
bool FunctionResolver::accepts(const std::string& function, const std::string& call) {
    const auto parameters = function.find('#');
    if (function.size() != call.size() || parameters != call.find('#')) return false;
    for (std::size_t i = 0; i < function.size(); ++i) {
        const bool converts = i > parameters && call[i] == 'I' && function[i] == 'F';
        if (function[i] != call[i] && !converts) return false;
    }
    return true;
}

FunctionResolver::Functions FunctionResolver::analyze(const ast::Program& program) const {
    Functions functions;
    if (report) *report << "  Tabela potpisa:\n";
    //Posto je program niz funkcija, mi prolazimo kroz svaku funkciju i gledamo da li
    //imamo neku funkciju definisanu 2 puta (isto ime i isti tipovi parametra)
    //ako nije definisana, onda je samo dodajemo u mapu
    for (const auto& function : program.functions) {
        const auto key = signature(function);
        auto [it, inserted] = functions.emplace(key, &function);
        if (!inserted) {
            throw error(function.name, "potpis " + key + " je vec definisan (prvi put "
                        + position(it->second->name) + ")");
        }
        if (report) {
            *report << "    " << key << " -> " << function.returnType.lexeme
                    << " @" << position(function.name) << '\n';
        }
    }
    //Sada proveravamo da li postoji int main(){} u nasem programu
    //Bitno je da bude int i da nema parametre
    const auto main = functions.find("main#");
    if (main == functions.end()) {
        for (const auto& function : program.functions) {
            if (function.name.lexeme == "main") {
                throw error(function.name, "main mora imati potpis int main()");
            }
        }
        if (program.functions.empty()) {
            throw std::invalid_argument("Semanticka greska: nedostaje int main() bez parametara");
        }
        throw error(program.functions.front().name, "nedostaje int main() bez parametara");
    }
    if (main->second->returnType.kind != INT) {
        throw error(main->second->name, "main mora imati potpis int main()");
    }
    return functions;
}

std::invalid_argument FunctionResolver::error(const Token& token, std::string_view message) {
    return std::invalid_argument("Semanticka greska " + position(token)
        + " kod '" + token.lexeme + "': " + std::string(message));
}
