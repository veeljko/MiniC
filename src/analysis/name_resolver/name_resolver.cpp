#include "name_resolver.hpp"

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
    //Nama je program zapravo lista funkcija, tkd ovde prolazimo kroz svaku funkciju
    for (const auto& function : program.functions) {
        Scope scope(*this, "funkcija " + function.name.lexeme);
        for (const auto& parameter : function.parameters) {
            //Sada prolazimo kroz parametre funkcije i hocemo da proverimo da li imamo
            //gresku npr f(int a, bool a)
            const Token& name = parameter.name;
            Variable variable{name, parameter.type.kind};
            auto [it, inserted] = scopes.back().emplace(name.lexeme, variable);
            if (!inserted) {
                throw error(name, "parametar je vec deklarisan (prvi put "
                            + position(it->second.name) + ")");
            }
            variables.emplace(name, variable);
            line("parametar " + name.lexeme + ": " + parameter.type.lexeme
                 + " @" + position(name));
            //Ako su parametri validni, ubacujemo ih na stek te funkcije
        }
        //Posto nema greske, analiziramo tu funkciju
        //funkcija se sastoji od vise statements, pa svaki statement analiziramo
        for (const auto& stmt : function.body.statements) {
            analyzeStatement(stmt);
        }
    }
    return variables;
}

void NameResolver::analyzeBlock(const ast::Block& block, std::string_view label) {
    Scope scope(*this, label);
    //Blok nam je takodje niz statement-a pa svaki analiziramo
    for (const auto& stmt : block.statements) {
        analyzeStatement(stmt);
    }
}

void NameResolver::analyzeStatement(const ast::Stmt& stmt) {
    if (const auto* block = std::get_if<ast::Block>(&stmt.node)) {
        //Ako nam je statement blok, onda analiziramo taj blok
        analyzeBlock(*block, "blok");
    } else if (const auto* decl = std::get_if<ast::VarDeclaration>(&stmt.node)) {
        //Ako je statement deklaracija neke varijable
        //Moramo da proverimo da li smo vec u tom scope deklarisali varijablu
        //sa tim imenom
        const Token& name = decl->name;
        auto previous = scopes.back().find(name.lexeme);
        if (previous != scopes.back().end()) {
            throw error(name, "ime je vec deklarisano u ovom bloku (prvi put "
                        + position(previous->second.name) + ")");
        }

        //Kada je taj test proso, proveravamo koju vrednost dodeljujemo
        //toj varijabli, ta vrednost je generalizovana na expression,
        //pa proveravamo ekspresiju i ako je sve ispravno, dodajemo na stek
        analyzeExpression(decl->initializer);
        Variable variable{name, decl->type.kind};
        scopes.back().emplace(name.lexeme, variable);
        variables.emplace(name, variable);
        line("deklaracija " + name.lexeme + ": " + decl->type.lexeme + " @" + position(name));
    } else if (const auto* assign = std::get_if<ast::Assign>(&stmt.node)) {
        //Ovde proveravamo za asign, za to nam je dovoljno da ispitamo
        //da li je ta varijablja definisana i da ispitamo njenu expression
        requireDeclared(assign->name);
        analyzeExpression(assign->value);
    } else if (const auto* call = std::get_if<ast::CallStatement>(&stmt.node)) {
        //Kod poziva funkciju, analiziramo tu funkciju
        analyzeCall(call->call);
    } else if (const auto* print = std::get_if<ast::Print>(&stmt.node)) {
        //Ako je print u pitanju, analiziramo expression u tom printu (moze biti samo 1 expression)
        analyzeExpression(print->value);
    } else if (const auto* returned = std::get_if<ast::Return>(&stmt.node)) {
        //Slicno analiziramo expression za return (moze biti samo 1)
        analyzeExpression(returned->value);
    } else if (const auto* branch = std::get_if<ast::If>(&stmt.node)) {
        //Analiziramo uslov tj expression, a onda i if i else granu ako postoji
        analyzeExpression(branch->condition);
        analyzeBranch(*branch->thenBranch, "if grana");
        if (branch->elseBranch) analyzeBranch(*branch->elseBranch, "else grana");
    } else if (const auto* loop = std::get_if<ast::While>(&stmt.node)) {
        //Analiziramo uslov tj expression i zatim blok while petlje
        analyzeExpression(loop->condition);
        analyzeBlock(loop->body, "while blok");
    }
}

/** Deklaracija bez zagrada u if grani važi samo u toj grani. */
void NameResolver::analyzeBranch(const ast::Stmt& stmt, std::string_view label) {
    //Posto grana moze biti definisana kao blok i kao obican statement, ovde
    //analiziramo oba slucaja
    if (const auto* block = std::get_if<ast::Block>(&stmt.node)) {
        analyzeBlock(*block, label);
        return;
    }
    Scope scope(*this, label);
    analyzeStatement(stmt);
}

void NameResolver::analyzeExpression(const ast::Expr& expression) {
    if (const auto* reference = std::get_if<ast::VarReference>(&expression.node)) {
        //Ako je samo obicna varijabla, proverimo da li je ona definisana
        requireDeclared(reference->token);
    } else if (const auto* call = std::get_if<ast::FunctionCall>(&expression.node)) {
        //Ako je u pitanju poziv funkcije, onda nju analiziramo
        analyzeCall(*call);
    } else if (const auto* unary = std::get_if<ast::Unary>(&expression.node)) {
        //Slicno za unarnu operaciju
        analyzeExpression(*unary->right);
    } else if (const auto* cast = std::get_if<ast::Cast>(&expression.node)) {
        analyzeExpression(*cast->value);
    } else if (const auto* binary = std::get_if<ast::Binary>(&expression.node)) {
        //Slicno za binarnu operaciju
        analyzeExpression(*binary->left);
        analyzeExpression(*binary->right);
    }
}

void NameResolver::analyzeCall(const ast::FunctionCall& call) {
    //Analiziramo svaki argument funkcije, posto su generalizovani na expression,
    //onda proveramo svaki expression
    for (const auto& argument : call.arguments) {
        analyzeExpression(argument);
    }
}

void NameResolver::requireDeclared(const Token& name) {
    //Nalazimo prvi scope koji ima definisanu varijablu
    //ako nije u vidljivom scope definisana, vraca gresku
    for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
        auto it = scope->find(name.lexeme);
        if (it == scope->end()) continue;

        variables.emplace(name, it->second);
        line("upotreba " + name.lexeme + " @" + position(name)
             + " -> deklaracija @" + position(it->second.name));
        return;
    }
    throw error(name, "ime nije deklarisano u vidljivom opsegu");
}

void NameResolver::enterScope(std::string_view label) {
    //Ulazimo u scope i dodajemo ga na stek
    line("> " + std::string(label));
    scopes.emplace_back();
    depth++;
}

void NameResolver::exitScope() {
    //Izlazimo iz scope i izbacujemo ga sa steka
    scopes.pop_back();
    depth--;
}

std::string NameResolver::position(const Token& token) const {
    return std::to_string(token.line) + ":" + std::to_string(token.column);
}

std::invalid_argument NameResolver::error(const Token& token, std::string_view message) const {
    return std::invalid_argument("Semanticka greska " + std::to_string(token.line) + ":"
        + std::to_string(token.column) + " kod '" + (token.kind == EF ? "EOF" : token.lexeme)
        + "': " + std::string(message));
}

void NameResolver::line(const std::string& text) const {
    out << std::string(depth * 2, ' ') << text << '\n';
}
