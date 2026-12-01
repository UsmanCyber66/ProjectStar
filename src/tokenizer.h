#pragma once

#include <vector>
#include <string>
#include <cstddef>

using namespace std;

enum class TokenType {
    INT,
    FLOAT,
    STRING,
    BOOLEAN,
    NUMBER_LITERAL,
    STRING_LITERAL,
    BOOL_LITERAL,
    IDENTIFIER,
    ASSIGN,
    IF,
    WHILE,
    ELSE,
    EQUALTO,
    NOTEQUAL,
    LESS,
    GREATER,
    LESSEQUAL,
    GREATEREQUAL,
    FACTORIAL,
    PLUS,
    SQRT,
    MINUS,
    MUL,
    DIV,
    MOD,
    POWER,
    LPAREN,
    RPAREN,
    RCURLY,
    LCURLY,
    RSQUARE,
    LSQUARE,
    SEMICOLON,
    COMMA,
    PRINT,
    IN,
    NOT,
    IS,
    STARIMPORT,
    CPPIMPORT,
    EOF_TOKEN,
    UNKNOWN
};

struct Token {
    TokenType type;
    string value;
    int line;
};

Token current(const vector<Token>& tokens);
Token left(const vector<Token>& tokens);
Token right(const vector<Token>& tokens);

extern size_t token_index;

bool file_exists(const string& filename);
string cat(const string& filename);
vector<Token> tokenize(const string& source);
