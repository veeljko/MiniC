#include "lexer.hpp"
#include "consume/consume.hpp"
#include <magic_enum/magic_enum.hpp>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

std::vector<Token> Lexer::consume(std::string source) {
    return Consume(std::move(source), false).scan();
}

//Pretvara \r\n -> \n
std::string Lexer::normalize(std::string source) {
    std::size_t write = 0;
    for (std::size_t read = 0; read < source.size(); ++read) {
        char c = source[read];
        if (c == '\r') {
            if (read + 1 < source.size() && source[read + 1] == '\n') ++read;
            c = '\n';
        }
        source[write++] = c;
    }
    source.resize(write);
    return source;
}

Kind Lexer::keywordOrIdent(std::string_view text) {
    if (text == "int") return INT;
    if (text == "float") return FLOAT;
    if (text == "bool") return BOOL;
    if (text == "string") return STRING;
    if (text == "auto") return AUTO;
    if (text == "true") return TRUE;
    if (text == "false") return FALSE;
    if (text == "if") return IF;
    if (text == "else") return ELSE;
    if (text == "while") return WHILE;
    if (text == "print") return PRINT;
    if (text == "return") return RETURN;
    return IDENT;
}

Kind Lexer::symbol(std::string_view text) {
    if (text == "(") return LPAREN;
    if (text == ")") return RPAREN;
    if (text == "{") return LBRACE;
    if (text == "}") return RBRACE;
    if (text == ",") return COMMA;
    if (text == ";") return SEMICOLON;
    if (text == "=") return ASSIGN;
    if (text == "==") return EQUAL_EQUAL;
    if (text == "!") return BANG;
    if (text == "!=") return BANG_EQUAL;
    if (text == "<") return LESS;
    if (text == "<=") return LESS_EQUAL;
    if (text == ">") return GREATER;
    if (text == ">=") return GREATER_EQUAL;
    if (text == "+") return PLUS;
    if (text == "-") return MINUS;
    if (text == "*") return STAR;
    if (text == "/") return SLASH;
    throw std::invalid_argument("Nepoznat simbol: " + std::string(text));
}

//Proverava da li je broj u ispravnom formatu i unutar opsega za integer
void Lexer::checkNumber(std::string_view text, int line, int column) {
    auto digits = text;
    if (digits.starts_with('+') || digits.starts_with('-')) digits.remove_prefix(1);

    if (digits.empty() || digits.find_first_not_of("0123456789") != std::string_view::npos) {
        throw std::runtime_error("Leksicka greska " + std::to_string(line) + ":"
            + std::to_string(column) + ": neispravan ceo broj: " + std::string(text));
    }

    while (digits.starts_with('0')) digits.remove_prefix(1);
    const std::string_view limit = text.starts_with('-') ? "2147483648" : "2147483647";
    if (digits.size() > limit.size() || (digits.size() == limit.size() && digits > limit)) {
        throw std::runtime_error("Leksicka greska " + std::to_string(line) + ":"
            + std::to_string(column) + ": ceo broj je van opsega int: " + std::string(text));
    }
}

//Proverava da li string sadrzi samo validne karaktere
void Lexer::checkString(std::string_view text, int line, int column) {
    for (std::size_t i = 1; i + 1 < text.size(); ++i) {
        const unsigned char c = text[i];
        if (c < 32 || c > 126) {
            throw std::runtime_error("Leksicka greska " + std::to_string(line) + ":"
                + std::to_string(column + i) + ": string literal podrzava samo vidljive ASCII znakove");
        }
    }
}


void Lexer::printTokens(const std::vector<Token>& tokens) {
    std::ostringstream output;
    output << std::left;
    for (const auto& token : tokens) {
        const auto position = std::to_string(token.column) + ":" + std::to_string(token.line);
        output << std::setw(12) << position << "  ";
        if (!token.lexeme.empty()) output << std::setw(14);
        // magic_enum sluzi samo za ispis imena enum vrednosti kao stringa.
        output << magic_enum::enum_name(token.kind);
        if (!token.lexeme.empty()) output << "  ";
        for (char c : token.lexeme) {
            switch (c) {
                case '\n': output << "\\n"; break;
                case '\r': output << "\\r"; break;
                case '\t': output << "\\t"; break;
                default: output << c;
            }
        }
        output << '\n';
    }

    const auto path = std::filesystem::path(MINIC_SOURCE_DIR) / "out" / "lexer_output.txt";
    std::filesystem::create_directories(path.parent_path());
    std::ofstream file(path);
    const auto text = output.str();
    file << text;
    file.close();
    if (!file) throw std::runtime_error("Neuspesan upis u " + path.string());
}
