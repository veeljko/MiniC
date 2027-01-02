#include "parser.hpp"
#include <charconv>
#include <utility>

using namespace ast;

RecursiveParser::RecursiveParser(std::vector<Token> input) : tokens(std::move(input)) {
    if (tokens.empty() || tokens.back().kind != EF) {
        throw std::invalid_argument("Parser ocekuje listu tokena koja se zavrsava sa EOF");
    }
}

// program     = functionDecl { functionDecl } EOF ;
Program RecursiveParser::parse() {
    current = 0;
    std::vector<FunctionDeclaration> functions;
    if (!check(INT) && !check(FLOAT) && !check(BOOL) && !check(AUTO)) throw error(peek(), "ocekuje se funkcija");

    do { 
        functions.push_back(functionDecl()); 
    }while (check(INT) || check(FLOAT) || check(BOOL) || check(AUTO));
    
    if (current + 1 < tokens.size() && check(EF)) throw error(peek(), "neocekivan EOF");
    
    consume(EF, "ocekuje se kraj datoteke");
    return Program{std::move(functions)};
}

// functionDecl = ("int" | "float" | "bool" | "auto") IDENT "(" [ parameter { "," parameter } ] ")" block ;
FunctionDeclaration RecursiveParser::functionDecl() {
    if (!match({INT, FLOAT, BOOL, AUTO})) throw error(peek(), "ocekuje se povratni tip funkcije");

    Token type = previous();
    Token name = consume(IDENT, "ocekuje se ime funkcije");
    consume(LPAREN, "ocekuje se '(' posle imena funkcije");
    
    std::vector<Parameter> parameters;
    if (!check(RPAREN)) {
        do { 
            parameters.push_back(parameter()); 
        }while (match({COMMA}));
    }
    consume(RPAREN, "ocekuje se ')' posle parametara");
    return FunctionDeclaration{type, name, std::move(parameters), block()};
}

// parameter   = ("int" | "float" | "bool") IDENT ;
Parameter RecursiveParser::parameter() {
    if (!match({INT, FLOAT, BOOL})) throw error(peek(), "ocekuje se tip parametra");

    Token type = previous();
    Token name = consume(IDENT, "ocekuje se ime parametra");
    return Parameter{type, name};
}

// statement   = declaration | assignment | callStmt | printStmt | returnStmt | ifStmt | whileStmt | block ;
Stmt RecursiveParser::statement() {
    if (check(INT) || check(FLOAT) || check(BOOL) || check(STRING) || check(AUTO)) return {declaration()};
    if (check(IDENT) && checkNext(LPAREN)) return {callStmt()};
    if (check(IDENT)) return {assignment()};
    if (check(PRINT)) return {printStmt()};
    if (check(RETURN)) return {returnStmt()};
    if (check(IF)) return {ifStmt()};
    if (check(WHILE)) return {whileStmt()};
    if (check(LBRACE)) return {block()};
    throw error(peek(), "ocekuje se naredba");
}

// declaration = ("int" | "float" | "bool" | "string" | "auto") IDENT "=" expression ";" ;
VarDeclaration RecursiveParser::declaration() {
    if (!match({INT, FLOAT, BOOL, STRING, AUTO})) throw error(peek(), "ocekuje se tip promenljive");

    Token type = previous();
    Token name = consume(IDENT, "ocekuje se ime promenljive");
    consume(ASSIGN, "deklaracija mora da ima pocetnu vrednost ('=')");
    
    Expr initializer = expression();
    consume(SEMICOLON, "ocekuje se ';' posle deklaracije");
    return VarDeclaration{type, name, std::move(initializer)};
}

// assignment  = IDENT "=" expression ";" ;
Assign RecursiveParser::assignment() {
    Token name = consume(IDENT, "ocekuje se ime promenljive");
    consume(ASSIGN, "ocekuje se '=' posle imena promenljive");

    Expr value = expression();
    consume(SEMICOLON, "ocekuje se ';' posle dodele");
    return Assign{name, std::move(value)};
}

// callStmt    = functionCall ";" ;
CallStatement RecursiveParser::callStmt() {
    FunctionCall call = functionCall();
    consume(SEMICOLON, "ocekuje se ';' posle poziva funkcije");
    return CallStatement{std::move(call)};
}

// functionCall = IDENT "(" [ expression { "," expression } ] ")" ;
FunctionCall RecursiveParser::functionCall() {
    Token name = consume(IDENT, "ocekuje se ime funkcije");
    consume(LPAREN, "ocekuje se '(' posle imena funkcije");

    std::vector<Expr> arguments;
    if (!check(RPAREN)) {
        do { 
            arguments.push_back(expression()); 
        }while (match({COMMA}));
    }
    consume(RPAREN, "ocekuje se ')' posle argumenata");
    return FunctionCall{name, std::move(arguments)};
}

// printStmt   = "print" "(" expression ")" ";" ;
Print RecursiveParser::printStmt() {
    consume(PRINT, "ocekuje se 'print'");
    consume(LPAREN, "ocekuje se '(' posle print");

    Expr value = expression();
    
    consume(RPAREN, "ocekuje se ')' posle print izraza");
    consume(SEMICOLON, "ocekuje se ';' posle print naredbe");
    return Print{std::move(value)};
}

// returnStmt  = "return" expression ";" ;
Return RecursiveParser::returnStmt() {
    Token keyword = consume(RETURN, "ocekuje se 'return'");

    Expr value = expression();
    
    consume(SEMICOLON, "ocekuje se ';' posle return izraza");
    return Return{keyword, std::move(value)};
}

// ifStmt      = "if" "(" expression ")" statement [ "else" statement ] ;
If RecursiveParser::ifStmt() {
    Token keyword = consume(IF, "ocekuje se 'if'");
    consume(LPAREN, "ocekuje se '(' posle if");

    Expr condition = expression();
    consume(RPAREN, "ocekuje se ')' posle if uslova");

    auto thenBranch = std::make_unique<Stmt>(statement());
    auto elseBranch = match({ELSE}) ? std::make_unique<Stmt>(statement()) : nullptr;
    return If{keyword, std::move(condition), std::move(thenBranch), std::move(elseBranch)};
}

// whileStmt   = "while" "(" expression ")" block ;
While RecursiveParser::whileStmt() {
    Token keyword = consume(WHILE, "ocekuje se 'while'");
    consume(LPAREN, "ocekuje se '(' posle while");
    
    Expr condition = expression();
    
    consume(RPAREN, "ocekuje se ')' posle while uslova");
    return While{keyword, std::move(condition), block()};
}

// block       = "{" { statement } "}" ;
Block RecursiveParser::block() {
    consume(LBRACE, "ocekuje se '{' na pocetku bloka");
    std::vector<Stmt> statements;
    
    while (!check(RBRACE) && !check(EF)){
        statements.push_back(statement());
    }
    
    consume(RBRACE, "ocekuje se '}' na kraju bloka");
    return Block{std::move(statements)};
}

// expression  = equality ;
Expr RecursiveParser::expression() { return equality(); }

// equality    = comparison { ("==" | "!=") comparison } ;
Expr RecursiveParser::equality() {
    Expr expr = comparison();
    while (match({EQUAL_EQUAL, BANG_EQUAL})) {
        Token op = previous();
        expr = Expr{Binary{std::make_unique<Expr>(std::move(expr)), op, std::make_unique<Expr>(comparison())}};
    }
    return expr;
}

// comparison  = term { ("<" | "<=" | ">" | ">=") term } ;
Expr RecursiveParser::comparison() {
    Expr expr = term();
    while (match({LESS, LESS_EQUAL, GREATER, GREATER_EQUAL})) {
        Token op = previous();
        expr = Expr{Binary{std::make_unique<Expr>(std::move(expr)), op, std::make_unique<Expr>(term())}};
    }
    return expr;
}

// term        = factor { ("+" | "-") factor } ;
Expr RecursiveParser::term() {
    Expr expr = factor();
    while (match({PLUS, MINUS})) {
        Token op = previous();
        expr = Expr{Binary{std::make_unique<Expr>(std::move(expr)), op, std::make_unique<Expr>(factor())}};
    }
    return expr;
}

// factor      = unary { ("*" | "/") unary } ;
Expr RecursiveParser::factor() {
    Expr expr = unary();
    while (match({STAR, SLASH})) {
        Token op = previous();
        expr = Expr{Binary{std::make_unique<Expr>(std::move(expr)), op, std::make_unique<Expr>(unary())}};
    }
    return expr;
}

// unary       = ("-" | "!") unary | "(" ("int" | "float") ")" unary | primary ;
Expr RecursiveParser::unary() {
    if (match({MINUS, BANG})) {
        Token op = previous();
        return {Unary{op, std::make_unique<Expr>(unary())}};
    }
    if (check(LPAREN) && (checkNext(INT) || checkNext(FLOAT))) {
        match({LPAREN});
        match({INT, FLOAT});
        Token type = previous();
        consume(RPAREN, "ocekuje se ')' posle tipa");
        return {Cast{type, std::make_unique<Expr>(unary())}};
    }
    return primary();
}

// primary     = NUMBER | HEX_LITERAL | OCT_LITERAL | REAL_LITERAL | STRING_LITERAL | "true" | "false" | functionCall | IDENT | "(" expression ")" ;
Expr RecursiveParser::primary() {
    if (match({NUMBER, HEX_LITERAL, OCT_LITERAL})) {
        const Token& token = previous();
        std::string_view text = token.lexeme;
        int base = 10;
        if (token.kind == HEX_LITERAL || token.kind == OCT_LITERAL) {
            base = token.kind == HEX_LITERAL ? 16 : 8;
            text = text.substr(2); // Preskoči prefiks 0x ili 0o.
        }

        int value;
        const auto end = text.data() + text.size();
        const auto [ptr, ec] = std::from_chars(text.data(), end, value, base);
        if (ec != std::errc{} || ptr != end) throw error(token, "neispravan ili prevelik ceo broj");
        return {IntLiteral{value}};
    }
    if (match({REAL_LITERAL})) {
        const Token& token = previous();
        const auto end = token.lexeme.data() + token.lexeme.size();
        float value;
        const auto [ptr, ec] = std::from_chars(token.lexeme.data(), end, value);
        if (ec != std::errc{} || ptr != end) throw error(token, "realan broj ne staje u float");
        return {FloatLiteral{value}};
    }
    if (match({STRING_LITERAL})) {
        const auto& text = previous().lexeme;
        return {StringLiteral{text.substr(1, text.size() - 2)}};
    }
    if (match({TRUE})) return {BoolLiteral{true}};
    if (match({FALSE})) return {BoolLiteral{false}};
    if (check(IDENT) && checkNext(LPAREN)) return {functionCall()};
    if (match({IDENT})) return {VarReference{previous()}};
    if (match({LPAREN})) {
        Expr expr = expression();
        consume(RPAREN, "ocekuje se ')' posle izraza");
        return expr;
    }
    throw error(peek(), "ocekuje se izraz");
}

bool RecursiveParser::match(std::initializer_list<Kind> kinds) {
    for (Kind kind : kinds) {
        if (check(kind)) {
            ++current;
            return true;
        }
    }
    return false;
}

Token RecursiveParser::consume(Kind kind, std::string_view message) {
    if (!check(kind)) throw error(peek(), message);
    return tokens[current++];
}

bool RecursiveParser::check(Kind kind) const {
    return peek().kind == kind;
}

bool RecursiveParser::checkNext(Kind kind) const {
    return current + 1 < tokens.size() && tokens[current + 1].kind == kind;
}

const Token& RecursiveParser::peek() const { return tokens[current]; }
const Token& RecursiveParser::previous() const { return tokens[current - 1]; }

std::invalid_argument RecursiveParser::error(const Token& token, std::string_view message) const {
    return std::invalid_argument("Sintaksna greska " + std::to_string(token.line) + ":"
        + std::to_string(token.column) + " kod '" + (token.kind == EF ? "EOF" : token.lexeme)
        + "': " + std::string(message));
}
