#include "type_resolver.hpp"
#include "analysis/type_rules.hpp"
#include <limits>
#include <optional>
#include <utility>

using namespace type_rules;

//Samo setuje standard output kroz konstruktor
TypeResolver::TypeResolver(std::ostream& report) : report(&report) {}

//Prosledjujemo program (niz funkcija) i cilj nam je da za svaki poziv
//funkcije mi znamo njenu deklaraciju, samim tim i proverimo da li se return type
//poklapa sa definisanim return type-om
TypeResolver::Result TypeResolver::analyze(const ast::Program& program,
        const NameResolver::Variables& variables, const FunctionResolver::Functions& functions) const {
    //Ovde prosledjujemo variables (pogledaj type_resolver) i functions (pogledaj function_resolvers)
    Context ctx{variables, functions, EF, {}, {}};
    for (const auto& function : program.functions) {
        ctx.returnType = function.returnType.kind;
        if (report) {
            *report << "  " << FunctionResolver::signature(function) << " -> " << typeName(ctx.returnType) << '\n';
        }
        //Hocemo da proverimo da li se return type funkcije sa return type-om iz definicije
        //Pa krecemo da analiziramo block funckije
        //Funckija se sastoji od bloka, a blok u sebi moze da ima vise statement-a
        analyzeBlock(function.body, ctx);
        bool returns = guaranteesReturn(function.body);
        line(std::string("sve putanje vracaju vrednost: ") + (returns ? "da" : "ne"));
        if (!returns) throw error(function.name, "ne vracaju sve putanje vrednost");
    }
    return {std::move(ctx.expressionTypes), std::move(ctx.calls)};
}

void TypeResolver::analyzeBlock(const ast::Block& block, Context& ctx) const {
    // Ovde analiziramo svaki statement
    for (const auto& stmt : block.statements) {
        analyzeStatement(stmt, ctx);
    }
}

void TypeResolver::analyzeStatement(const ast::Stmt& stmt, Context& ctx) const {
    if (const auto* block = std::get_if<ast::Block>(&stmt.node)) {
        //Ako je statement block, onda ponovo rekurzivno pozovemo funkciju
        analyzeBlock(*block, ctx);
    } else if (const auto* decl = std::get_if<ast::VarDeclaration>(&stmt.node)) {
        //Ako je statement deklaracija neke promenljive
        //Tada imamo sledece: Tip ime = expression
        //Ovde hocemo da proverimo da li je type od expression isti kao i tip promenljive
        //ili moze da se pretvori u njega (int u float)
        Kind initializer = analyzeExpression(decl->initializer, ctx);
        requireConvertible(initializer, decl->type.kind, decl->name, "inicijalizator");
        line(decl->name.lexeme + ": " + typeName(decl->type.kind)
             + " <- inicijalizator: " + typeName(initializer));
    } else if (const auto* assign = std::get_if<ast::Assign>(&stmt.node)) {
        //Slicno kao za deklaraciju samo sto ovde imamo: ime = expression
        //posto smo iz name_resolver dobili tip promenljive, dovoljno je samo da 
        //ispitamo tip expression i proverimo da li se poklapa
        Kind value = analyzeExpression(assign->value, ctx);
        Kind expected = variableType(assign->name, ctx);
        requireConvertible(value, expected, assign->name, "dodela");
        line(assign->name.lexeme + ": " + typeName(expected) + " <- izraz: " + typeName(value));
    } else if (const auto* call = std::get_if<ast::CallStatement>(&stmt.node)) {
        //Analiza poziva funkcije
        analyzeCall(call->call, ctx);
    } else if (const auto* print = std::get_if<ast::Print>(&stmt.node)) {
        //Print sadrzi jednu expression koja moze biti bilo kod tipa
        line("print: " + typeName(analyzeExpression(print->value, ctx)));
    } else if (const auto* returned = std::get_if<ast::Return>(&stmt.node)) {
        //Posto se return sastoji od keyword return i expression, on ovde
        //proverava povratnu vrednost te expression
        Kind value = analyzeExpression(returned->value, ctx);
        requireConvertible(value, ctx.returnType, returned->keyword, "povratna vrednost");
        line("return: " + typeName(value) + " -> " + typeName(ctx.returnType));
    } else if (const auto* branch = std::get_if<ast::If>(&stmt.node)) {
        //Ovde proverava da li je uslov unutar if-a i else-a tipa bool
        requireType(analyzeExpression(branch->condition, ctx), BOOL, branch->keyword, "if uslov");
        line("if uslov: bool");
        analyzeStatement(*branch->thenBranch, ctx);
        if (branch->elseBranch) analyzeStatement(*branch->elseBranch, ctx);
    } else if (const auto* loop = std::get_if<ast::While>(&stmt.node)) {
        //Slicno kao za if, ovde proverava da li je uslov unutar while tipa bool
        requireType(analyzeExpression(loop->condition, ctx), BOOL, loop->keyword, "while uslov");
        line("while uslov: bool");
        analyzeBlock(loop->body, ctx);
    }
}

Kind TypeResolver::analyzeExpression(const ast::Expr& expr, Context& ctx) const {
    Kind type;
    if (std::holds_alternative<ast::IntLiteral>(expr.node)) {
        type = INT;
    } else if (std::holds_alternative<ast::FloatLiteral>(expr.node)) {
        type = FLOAT;
    } else if (std::holds_alternative<ast::BoolLiteral>(expr.node)) {
        type = BOOL;
    } else if (std::holds_alternative<ast::StringLiteral>(expr.node)) {
        type = STRING;
    } else if (const auto* ref = std::get_if<ast::VarReference>(&expr.node)) {
        //Ako je referenciranje promenljive, uzima njen type iz name_resolver
        type = variableType(ref->token, ctx);
    } else if (const auto* call = std::get_if<ast::FunctionCall>(&expr.node)) {
        //Uzima njen tip tako sto analizira celu funkciju
        type = analyzeCall(*call, ctx);
    } else if (const auto* unary = std::get_if<ast::Unary>(&expr.node)) {
        //Unari se jednostavno odredjuje jer imamo samo 2 slucaja {-, !} i
        //expression koji dolazi nakon toga mora biti INT ili BOOL u zavisnosti
        //od toga da li je u pitanju - ili !
        type = unaryType(unary->op, analyzeExpression(*unary->right, ctx));
        line(unary->op.lexeme + " " + typeName(type) + " -> " + typeName(type));
    } else if (const auto* cast = std::get_if<ast::Cast>(&expr.node)) {
        Kind value = analyzeExpression(*cast->value, ctx);
        type = castType(cast->type, value);
        line("konverzija " + typeName(value) + " -> " + typeName(type));
    } else {
        type = analyzeBinary(std::get<ast::Binary>(expr.node), ctx);
    }
    //Setuje povratnu vrednost za expression
    ctx.expressionTypes.emplace(&expr, type);
    return type;
}

Kind TypeResolver::analyzeCall(const ast::FunctionCall& call, Context& ctx) const {
    //uzimamo tipove argumenata da bi pretvorili u signature funkciju
    std::vector<Kind> types;
    for (const auto& argument : call.arguments) {
        types.push_back(analyzeExpression(argument, ctx));
    }

    //Nalazimo definiciju te funkcije tj bacamo gresku ako ne posotji
    auto it = FunctionResolver::select(call.name, types, ctx.functions);
    
    //Povezujemo poziv funkcije sa njenom deklaracijom/definicijom
    ctx.calls.emplace(&call, it->second);
    Kind type = it->second->returnType.kind;
    line("poziv " + it->first + " -> " + typeName(type) + " @" + position(call.name));
    return type;
}

// Vrednost izraza ako je poznata pri prevodjenju, inace prazno
static std::optional<int> constantValue(const ast::Expr& expr) {
    if (const auto* number = std::get_if<ast::IntLiteral>(&expr.node)) {
        return number->value;
    }
    if (const auto* cast = std::get_if<ast::Cast>(&expr.node)) {
        if (cast->type.kind != INT) return std::nullopt;
        // (int) 0.5 je 0
        if (const auto* real = std::get_if<ast::FloatLiteral>(&cast->value->node)) {
            if (real->value < 1) return 0;
            return std::nullopt;
        }
        return constantValue(*cast->value);
    }

    long long result;
    if (const auto* unary = std::get_if<ast::Unary>(&expr.node)) {
        auto right = constantValue(*unary->right);
        if (!right || unary->op.kind != MINUS) return std::nullopt;
        result = -static_cast<long long>(*right);
    } else if (const auto* binary = std::get_if<ast::Binary>(&expr.node)) {
        auto left = constantValue(*binary->left);
        auto right = constantValue(*binary->right);
        if (!left || !right) return std::nullopt;

        long long a = *left;
        long long b = *right;
        switch (binary->op.kind) {
            case PLUS: result = a + b; break;
            case MINUS: result = a - b; break;
            case STAR: result = a * b; break;
            case SLASH:
                if (b == 0) return std::nullopt;
                result = a / b;
                break;
            default: return std::nullopt;
        }
    } else {
        return std::nullopt;
    }

    // Rezultat koji ne staje u int ne racunamo
    if (result < std::numeric_limits<int>::min() || result > std::numeric_limits<int>::max()) {
        return std::nullopt;
    }
    return static_cast<int>(result);
}

Kind TypeResolver::analyzeBinary(const ast::Binary& binary, Context& ctx) const {
    //Ovde moramo prvo da analiziramo levu i desnu expression 
    //i na osnovu toga racunamo tip koji se dobija kada se primeni ta operacija
    Kind left = analyzeExpression(*binary.left, ctx);
    Kind right = analyzeExpression(*binary.right, ctx);
    const auto& op = binary.op;
    Kind result = binaryType(op, left, right);

    // Samo int deljenje nulom je greska
    if (op.kind == SLASH && result == INT) {
        auto divisor = constantValue(*binary.right);
        if (divisor && *divisor == 0) {
            throw error(op, "nije dozvoljeno deliti nulom");
        }
    }

    line(typeName(left) + " " + op.lexeme + " " + typeName(right) + " -> " + typeName(result));
    return result;
}

bool TypeResolver::guaranteesReturn(const ast::Block& block) {
    for (const auto& stmt : block.statements) {
        if (guaranteesReturn(stmt)) return true;
    }
    return false;
}

/** Petlja sama ne garantuje povratak: može da se ne izvrši nijednom. */
bool TypeResolver::guaranteesReturn(const ast::Stmt& stmt) {
    //Ovde proverava da se funkcija garantovano zavrsava returnom,
    //tj handluje gresku kada se izvrsi funkcija i ne dodje ni do jednog returna
    if (std::holds_alternative<ast::Return>(stmt.node)) return true;
    if (const auto* block = std::get_if<ast::Block>(&stmt.node)) return guaranteesReturn(*block);
    if (const auto* branch = std::get_if<ast::If>(&stmt.node)) {
        return branch->elseBranch && guaranteesReturn(*branch->thenBranch)
            && guaranteesReturn(*branch->elseBranch);
    }
    return false;
}

void TypeResolver::line(const std::string& text) const {
    if (report) *report << "    " << text << '\n';
}

Kind TypeResolver::variableType(const Token& name, const Context& ctx) {
    auto it = ctx.variables.find(name);
    if (it == ctx.variables.end()) throw error(name, "ime nije deklarisano u vidljivom opsegu");
    return it->second.type;
}
