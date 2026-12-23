#pragma once
#include "../token/token.hpp"
#include <string>
#include <vector>

class Consume {
public:
    Consume(std::string source, bool tolerant);
    std::vector<Token> scan();

private:
    std::string source;
    bool tolerant;
    std::vector<Token> tokens;
    std::string::size_type current = 0;
    int line = 1;
    int column = 1;

    void scanOne();
    void add(Kind kind, std::string text, int startLine, int startColumn);
    bool atEnd() const;
    char peek() const;
    char consume();
    bool match(char expected);
};
