#include "consume.hpp"
#include "../lexer.hpp"
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {
bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool isOctDigit(char c) {
    return c >= '0' && c <= '7';
}

bool isHexDigit(char c) {
    return isDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

bool isIdentStart(char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isIdentPart(char c) {
    return isIdentStart(c) || isDigit(c);
}

bool isEscapeChar(char c) {
    return c == 'n' || c == 't' || c == 'r' || c == '0'
        || c == '\\' || c == '\'' || c == '"';
}
}

Consume::Consume(std::string source, bool tolerant)
    : source(Lexer::normalize(std::move(source))), tolerant(tolerant) {}

std::vector<Token> Consume::scan() {
    while (!atEnd()) {
        try {
            scanOne();
        } catch (const std::runtime_error&) {
            if (!tolerant) throw;
        }
    }
    if (tokens.empty() || tokens.back().kind != EF) {
        add(EF, "", line, column);
    }
    return tokens;
}

void Consume::scanOne() {
    const auto start = current;
    const int startLine = line;
    const int startColumn = column;
    const char c = consume();

    if (c == ' ' || c == '\t' || c == '\n' || c == '\r') return;
    if (c == '/' && match('/')) {
        while (!atEnd() && peek() != '\n') consume();
        return;
    }
    //Dodaje token u vektor
    auto emit = [&](Kind kind) {
        add(kind, source.substr(start, current - start), startLine, startColumn);
    };
    auto error = [&](const std::string& message) {
        return std::runtime_error("Leksicka greska " + std::to_string(startLine)
            + ":" + std::to_string(startColumn) + ": " + message);
    };

    //'\'' -> '
    //'\\' -> '\'
    //Ovo prverava npr 'a' i escape znakone '\n', '\t' itd
    if (c == '\'') { 
        if (atEnd() || peek() == '\'' || peek() == '\n') {
            throw error("Nedovrseni karakter");
        }
        if (match('\\') && !isEscapeChar(peek())) {
            throw error("Neispravna escape sekvenca");
        }
        consume();
        if (!match('\'')) throw error("Karakter nije zatvoren");
        return emit(CHAR_LITERAL);
    }

    //Proverava da i je vrednost hex
    if (c == '0' && match('x')) {
        if (!isHexDigit(peek())) throw error("0x nema hex nastavak");
        while (isHexDigit(peek())) consume();
        return emit(HEX_LITERAL);
    }
    //Proverava da li je broj u ispravnom zapisu za oktalni broj
    if (c == '0' && match('o')) {
        if (!isDigit(peek())) throw error("Nedostaju cifre posle 0o");
        bool valid = true;
        while (isDigit(peek())) {
            if (!isOctDigit(consume())) valid = false;
        }
        if (!valid) throw error("Oktalni broj moze sadrzati samo cifre od 0 do 7");
        return emit(OCT_LITERAL);
    }

    //Proverava da li je broj u ispravnom formatu
    //3.14, 1e9, 25 su primeri ispravnih formata
    if (isDigit(c)) {
        while (isDigit(peek())) consume();
        bool real = false;
        if (match('.')) {
            if (!isDigit(peek())) throw error("Nedostaju cifre posle decimalne tacke");
            while (isDigit(peek())) consume();
            real = true;
        }
        if (match('e') || match('E')) {
            if (!match('+')) match('-');
            if (!isDigit(peek())) throw error("Nedostaju cifre eksponenta");
            while (isDigit(peek())) consume();
            real = true;
        }
        return emit(real ? REAL_LITERAL : NUMBER);
    }

    //Proverava da li je identifiktor
    if (isIdentStart(c)) {
        while (isIdentPart(peek())) consume();
        return emit(Lexer::keywordOrIdent(std::string_view(source).substr(start, current - start)));
    }

    //Proverava da li je string
    if (c == '"') {
        while (!atEnd() && peek() != '"' && peek() != '\\') consume();
        if (!match('"')) throw error("Nezavrsen ili neispravan string literal");
        return emit(STRING_LITERAL);
    }

    //Logicni operatori i dodela
    if (c == '=' || c == '!' || c == '<' || c == '>') match('=');
    const auto text = std::string_view(source).substr(start, current - start);
    try {
        emit(Lexer::symbol(text));
    } catch (const std::invalid_argument&) {
        throw error(std::string("Neocekivan znak '") + c + "'");
    }
}

void Consume::add(Kind kind, std::string text, int startLine, int startColumn) {
    tokens.emplace_back(kind, std::move(text), startLine, startColumn);
}

bool Consume::atEnd() const {
    return current >= source.size();
}

char Consume::peek() const {
    return atEnd() ? '\0' : source[current];
}

//Inkrimentuje pokazivac current
char Consume::consume() {
    const char c = source[current++];
    if (c == '\n') {
        ++line;
        column = 1;
    } else {
        ++column;
    }
    return c;
}
//Da li trenutni karakter ima ocekivanu vrednost
bool Consume::match(char expected) {
    if (atEnd() || peek() != expected) return false;
    consume();
    return true;
}
