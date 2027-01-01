#pragma once
#include <string>

enum Kind {
    INT, FLOAT, BOOL, STRING, AUTO, TRUE, FALSE, IF, ELSE, WHILE, PRINT, RETURN,
    IDENT, NUMBER, STRING_LITERAL,
    LPAREN, RPAREN, LBRACE, RBRACE, COMMA, SEMICOLON,
    ASSIGN, EQUAL_EQUAL, BANG, BANG_EQUAL,
    LESS, LESS_EQUAL, GREATER, GREATER_EQUAL,
    PLUS, MINUS, STAR, SLASH,
    EF, //EF = EOF (end of file) 
    HEX_LITERAL, CHAR_LITERAL, REAL_LITERAL, OCT_LITERAL
};

class Token {
public:
    Kind kind;
    std::string lexeme;
    int line;
    int column;

    Token(Kind kind, std::string lexeme, int line, int column);
    bool operator<(const Token& other) const;
};
