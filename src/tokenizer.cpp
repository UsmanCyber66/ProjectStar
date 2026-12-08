#pragma once
#include "tokenizer.h"
#include <iostream>
#include <string>
#include <cctype>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <sstream>
#include <stdexcept>

using namespace std;

size_t token_index = 0;
bool has_error = false;
string emitted_code = "";
unordered_map<string, double> memory;
// What the generated program prints when run, worked out at transpile time
// (used by the web playground, which can't invoke g++)
unordered_map<string, string> str_memory;
string program_output = "";

Token current(const vector<Token>& tokens) {
    if (tokens.empty() || token_index >= tokens.size()) {
        throw runtime_error("Syntax Error: Unexpected end of tokens");
    }
    return tokens[token_index];
}

Token left(const vector<Token>& tokens) {
    if (tokens.empty() || token_index == 0) {
        throw runtime_error("Syntax Error: No previous token to look at");
    }
    return tokens[token_index - 1];
}

Token right(const vector<Token>& tokens) {
    if (tokens.empty() || token_index + 1 >= tokens.size()) {
        throw runtime_error("Syntax Error: No next token to look at");
    }
    return tokens[token_index + 1];
}

bool file_exists(const string& filename) {
    ifstream f(filename.c_str());
    return f.good();
}

string cat(const string& filename) {
    ifstream f(filename);
    if (!f.is_open()) return "";
    stringstream buffer;
    buffer << f.rdbuf();
    return buffer.str();
}

vector<Token> tokenize(const string& source) {
    vector<Token> tokens;
    size_t i = 0;
    int line = 1;

    while (i < source.length()) {
        char current_char = source[i];

        if (current_char == '\n') {
            line++;
            i++;
            continue;
        }

        if (isspace(static_cast<unsigned char>(current_char))) {
            i++;
            continue;
        }

        // Single-line comments: #, ##, or //
        if (current_char == '#' || (current_char == '/' && i + 1 < source.length() && source[i + 1] == '/')) {
            while (i < source.length() && source[i] != '\n') {
                i++;
            }
            continue;
        }

        // Numbers
        if (isdigit(static_cast<unsigned char>(current_char))) {
            string num_str = "";
            bool is_float = false;
            while (i < source.length() && (isdigit(static_cast<unsigned char>(source[i])) || source[i] == '.')) {
                if (source[i] == '.') is_float = true;
                num_str += source[i];
                i++;
            }
            tokens.push_back({TokenType::NUMBER_LITERAL, num_str, line});
            continue;
        }

        // Strings (double or single quotes)
        if (current_char == '"' || current_char == '\'') {
            char quote = current_char;
            i++; // skip open quote
            string str_val = "";
            while (i < source.length() && source[i] != quote) {
                if (source[i] == '\n') {
                    line++;
                }
                if (source[i] == '\\' && i + 1 < source.length()) {
                    str_val += source[i]; // preserve backslash
                    i++;
                }
                str_val += source[i];
                i++;
            }
            if (i >= source.length()) {
                throw runtime_error("Syntax Error: Unterminated string literal on line " + to_string(line));
            }
            i++; // skip close quote
            tokens.push_back({TokenType::STRING_LITERAL, str_val, line});
            continue;
        }

        // Identifiers and Keywords
        if (isalpha(static_cast<unsigned char>(current_char)) || current_char == '_') {
            string ident = "";
            while (i < source.length() && (isalnum(static_cast<unsigned char>(source[i])) || source[i] == '_')) {
                ident += source[i];
                i++;
            }

            if (ident == "int") tokens.push_back({TokenType::INT, ident, line});
            else if (ident == "float") tokens.push_back({TokenType::FLOAT, ident, line});
            else if (ident == "string") tokens.push_back({TokenType::STRING, ident, line});
            else if (ident == "bool") tokens.push_back({TokenType::BOOLEAN, ident, line});
            else if (ident == "true" || ident == "false") tokens.push_back({TokenType::BOOL_LITERAL, ident, line});
            else if (ident == "print") tokens.push_back({TokenType::PRINT, ident, line});
            else if (ident == "in") tokens.push_back({TokenType::IN,ident,line});
            else if (ident == "starimport") tokens.push_back({TokenType::STARIMPORT, ident, line});
            else if (ident == "cppimport") tokens.push_back({TokenType::CPPIMPORT, ident, line});
            else if (ident == "sqrt") tokens.push_back({TokenType::SQRT, ident, line});
            else if (ident == "if") tokens.push_back({TokenType::IF, ident, line});
            else if (ident == "else") tokens.push_back({TokenType::ELSE, ident, line});
            else if (ident == "while") tokens.push_back({TokenType::WHILE, ident, line});
            else tokens.push_back({TokenType::IDENTIFIER, ident, line});

            continue;
        }

        // symbols
        switch (current_char) {
            case '=':
                if (i + 1 < source.length() && source[i + 1] == '=') {
                    tokens.push_back({TokenType::EQUALTO, "==", line});
                    i += 2;
                    continue;
                } else {
                    tokens.push_back({TokenType::ASSIGN, "=", line});
                }
                break;
            case '!':
                if (i + 1 < source.length() && source[i + 1] == '=') {
                    tokens.push_back({TokenType::NOTEQUAL, "!=", line});
                    i += 2;
                    continue;
                } else {
                    tokens.push_back({TokenType::FACTORIAL, "!", line});
                }
                break;
            case '<':
                if (i + 1 < source.length() && source[i + 1] == '=') {
                    tokens.push_back({TokenType::LESSEQUAL, "<=", line});
                    i += 2;
                    continue;
                } else {
                    tokens.push_back({TokenType::LESS, "<", line});
                }
                break;
            case '>':
                if (i + 1 < source.length() && source[i + 1] == '=') {
                    tokens.push_back({TokenType::GREATEREQUAL, ">=", line});
                    i += 2;
                    continue;
                } else {
                    tokens.push_back({TokenType::GREATER, ">", line});
                }
                break;
            case '+': tokens.push_back({TokenType::PLUS, "+", line}); break;
            case '-': tokens.push_back({TokenType::MINUS, "-", line}); break;
            case '*': tokens.push_back({TokenType::MUL, "*", line}); break;
            case '/': tokens.push_back({TokenType::DIV, "/", line}); break;
            case '%': tokens.push_back({TokenType::MOD, "%", line}); break;
            case '^': tokens.push_back({TokenType::POWER, "^", line}); break;
            case '(': tokens.push_back({TokenType::LPAREN, "(", line}); break;
            case ')': tokens.push_back({TokenType::RPAREN, ")", line}); break;
            case '{': tokens.push_back({TokenType::LCURLY, "{", line}); break;
            case '}': tokens.push_back({TokenType::RCURLY, "}", line}); break;
            case '[': tokens.push_back({TokenType::LSQUARE, "[", line}); break;
            case ']': tokens.push_back({TokenType::RSQUARE, "]", line}); break;
            case ';': tokens.push_back({TokenType::SEMICOLON, ";", line}); break;
            case ',': tokens.push_back({TokenType::COMMA, ",", line}); break;
            default:  tokens.push_back({TokenType::UNKNOWN, string(1, current_char), line}); break;
        }
        i++;
    }

    tokens.push_back({TokenType::EOF_TOKEN, "", line});
    return tokens;
}
