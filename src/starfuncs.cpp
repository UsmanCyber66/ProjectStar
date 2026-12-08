#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <stdexcept>
#include <cctype>
#include <chrono>
#include <cmath>
#include <climits>
#include <memory>
#include <variant>
#include "tokenizer.cpp"
#include "tokenizer.h"

using namespace std;

struct ArrayNode;
using ArrayPtr = shared_ptr<ArrayNode>;
using Value    = variant<int, double, string, ArrayPtr>;

struct ArrayNode {
    vector<Value> elements;
};

enum class vartypes {
    STR,
    INT,
    FLT,
    ARR,
};

struct variable {
    vartypes type;
    Value value;
    variable() : type(vartypes::INT), value(0) {}
    variable(vartypes t, Value v) : type(t), value(std::move(v)) {}
};

// Global variables
unordered_map<string, variable> vars;
bool has_error = false;
string emitted_code = "";
vector<string> error_messages;

// Escapes quotes/backslashes so string literals emit safely into generated C++
static string escape_cpp_string(const string& s) {
    string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

static string value_to_string(const Value& v) {
    if (holds_alternative<int>(v)) return to_string(get<int>(v));
    if (holds_alternative<double>(v)) return to_string(get<double>(v));
    if (holds_alternative<string>(v)) return "\"" + escape_cpp_string(get<string>(v)) + "\"";
    const auto& ptr = get<ArrayPtr>(v);
    if (!ptr) return "[]";
    string out = "[";
    for (size_t i = 0; i < ptr->elements.size(); ++i) {
        if (i > 0) out += ", ";
        out += value_to_string(ptr->elements[i]);
    }
    out += "]";
    return out;
}

// Emits a C++ expression that reconstructs `v` in generated code
static string value_to_cpp_expr(const Value& v) {
    if (holds_alternative<int>(v)) return to_string(get<int>(v));
    if (holds_alternative<double>(v)) return to_string(get<double>(v));
    if (holds_alternative<string>(v)) return "std::string(\"" + escape_cpp_string(get<string>(v)) + "\")";
    const auto& ptr = get<ArrayPtr>(v);
    string out = "make_star_array({";
    if (ptr) {
        for (size_t i = 0; i < ptr->elements.size(); ++i) {
            if (i > 0) out += ", ";
            out += "StarValue{" + value_to_cpp_expr(ptr->elements[i]) + "}";
        }
    }
    out += "})";
    return out;
}

// Thrown by error() so that the current statement is aborted immediately.
// Without unwinding, the half-parsed statement would keep consuming tokens and
// report bogus follow-up errors (e.g. "Expected ')'" long after the real one).
struct StarError : public runtime_error {
    int line;
    StarError(int l, const string& msg) : runtime_error(msg), line(l) {}
};

// Error handler: records the error and aborts the statement being parsed.
// Recovery (skipping to the end of the offending line) is done by the catcher,
// parse_statement(), which knows where the statement began.
void error(int line, const string& msg, const vector<Token>& tokens) {
    int err_line = line;
    if (err_line <= 0 && token_index < tokens.size()) {
        err_line = tokens[token_index].line;
    }
    has_error = true;
    error_messages.push_back("Line " + to_string(err_line) + ": " + msg);
    throw StarError(err_line, msg);
}

// Skips a balanced { ... } block, assuming tokens[token_index] is the '{'.
static void skip_block(const vector<Token>& tokens) {
    int depth = 0;
    while (token_index < tokens.size() && tokens[token_index].type != TokenType::EOF_TOKEN) {
        TokenType t = tokens[token_index].type;
        token_index++;
        if (t == TokenType::LCURLY) depth++;
        else if (t == TokenType::RCURLY) {
            depth--;
            if (depth <= 0) break;
        }
    }
}

// Skips past the remainder of `err_line` (or up to the next ';'), so parsing
// resumes at the start of the next line instead of swallowing the whole file.
static void recover_statement(const vector<Token>& tokens, int err_line) {
    while (token_index < tokens.size() && tokens[token_index].type != TokenType::EOF_TOKEN) {
        TokenType t = tokens[token_index].type;
        int tok_line = tokens[token_index].line;

        if (t == TokenType::SEMICOLON) {
            token_index++; // consume the ';'
            break;
        }
        if (t == TokenType::RCURLY) break; // leave the '}' for the enclosing block
        if (t == TokenType::LCURLY) {      // a block that belongs to the failed statement
            skip_block(tokens);
            break;
        }
        if (tok_line > err_line) break;    // next line reached
        token_index++;
    }
}

// Forward declarations
void parse_statement(const vector<Token>& tokens, string& body_code, string& header_code, const string& indent);
void ifloop(const vector<Token>& tokens, string& body_code, string& header_code, const string& indent);
long double tier1_expr(const vector<Token>& tokens, bool& is_comparison);
long double primary_expr(const vector<Token>& tokens, bool& is_comparison);
ArrayPtr parse_array(const vector<Token>& tokens);

// ==========================================
// Preprocessor / Star Imports
// ==========================================
void starimports(const string& filepath, vector<string>& source_lines, unordered_set<string>& visited) {
    if (visited.count(filepath)) return;
    visited.insert(filepath);

    ifstream file(filepath);
    if (!file.is_open()) {
        // No token stream exists at import time, so report the error directly
        // instead of going through error() (which needs tokens to skip ahead).
        has_error = true;
        error_messages.push_back("Line 0: Could not open file '" + filepath + "'");
        cerr << "Error: Line 0: Could not open file '" << filepath << "'" << endl;
        return;
    }

    string line;
    while (getline(file, line)) {
        string trimmed = line;
        size_t first = trimmed.find_first_not_of(" \t");
        if (first != string::npos) trimmed = trimmed.substr(first);

        if (trimmed.rfind("starimport", 0) == 0) {
            size_t start_q = trimmed.find('"');
            size_t end_q = trimmed.rfind('"');
            if (start_q != string::npos && end_q != string::npos && end_q > start_q) {
                string imported_path = trimmed.substr(start_q + 1, end_q - start_q - 1);
                starimports(imported_path, source_lines, visited);
            }
        } else {
            source_lines.push_back(line);
        }
    }
}

// ==========================================
// Expression & Array Parsing
// ==========================================
long double primary_expr(const vector<Token>& tokens) {
    bool dummy = false;
    return primary_expr(tokens, dummy);
}

long double primary_expr(const vector<Token>& tokens, bool& is_comparison) {
    if (token_index >= tokens.size()) {
        error(0, "Unexpected end of tokens", tokens);
        return 0.0;
    }

    Token cur = current(tokens);

    if (cur.type == TokenType::NUMBER_LITERAL) {
        token_index++;
        return stold(cur.value);
    } else if (cur.type == TokenType::BOOL_LITERAL) {
        token_index++;
        return (cur.value == "true") ? 1.0 : 0.0;
    } else if (cur.type == TokenType::IDENTIFIER) {
        string var_name = cur.value;
        token_index++;
        if (vars.find(var_name) != vars.end()) {
            if (vars[var_name].type == vartypes::INT) return get<int>(vars[var_name].value);
            if (vars[var_name].type == vartypes::FLT) return get<double>(vars[var_name].value);
        }
        error(cur.line, "Variable '" + var_name + "' does not exist", tokens);
        return 0.0;
    } else if (cur.type == TokenType::SQRT) {
        token_index++; // consume sqrt
        if (token_index >= tokens.size() || current(tokens).type != TokenType::LPAREN) {
            error(cur.line, "Expected '(' after 'sqrt'", tokens);
        }
        token_index++; // consume '('
        long double val = tier1_expr(tokens, is_comparison);
        if (token_index >= tokens.size() || current(tokens).type != TokenType::RPAREN) {
            int err_line = (token_index < tokens.size()) ? current(tokens).line : cur.line;
            error(err_line, "Expected ')' after 'sqrt' argument", tokens);
        }
        token_index++; // consume ')'
        if (val < 0) {
            error(cur.line, "Cannot take square root of negative number", tokens);
        }
        return sqrt(val);
    } else if (cur.type == TokenType::LPAREN) {
        token_index++; // Consume '('
        long double val = tier1_expr(tokens, is_comparison);
        if (token_index < tokens.size() && current(tokens).type == TokenType::RPAREN) {
            token_index++; // Consume ')'
        } else {
            int err_line = (token_index < tokens.size()) ? current(tokens).line : cur.line;
            error(err_line, "Expected closing parenthesis", tokens);
        }
        return val;
    } else if (cur.type == TokenType::MINUS) {
        token_index++;
        return -primary_expr(tokens, is_comparison);
    } else if (cur.type == TokenType::PLUS) {
        token_index++;
        return primary_expr(tokens, is_comparison);
    }

    error(cur.line, "Invalid primary expression '" + cur.value + "'", tokens);
    return 0.0;
}

long double tier1_expr(const vector<Token>& tokens) {
    bool dummy = false;
    return tier1_expr(tokens, dummy);
}

long double tier1_expr(const vector<Token>& tokens, bool& is_comparison) {
    long double left_val = primary_expr(tokens, is_comparison);

    while (token_index < tokens.size()) {
        TokenType op = current(tokens).type;
        if (op == TokenType::PLUS || op == TokenType::MINUS || op == TokenType::MUL || op == TokenType::DIV || op == TokenType::MOD || op == TokenType::POWER) {
            token_index++;
            long double right_val = primary_expr(tokens, is_comparison);
            if (op == TokenType::PLUS) left_val += right_val;
            else if (op == TokenType::MINUS) left_val -= right_val;
            else if (op == TokenType::MUL) left_val *= right_val;
            else if (op == TokenType::DIV) {
                if (right_val == 0) error(current(tokens).line, "Division by zero", tokens);
                left_val /= right_val;
            } else if (op == TokenType::MOD) {
                if ((long long)right_val == 0) error(current(tokens).line, "Division by zero", tokens);
                left_val = (long long)left_val % (long long)right_val;
            } else if (op == TokenType::POWER) {
                left_val = pow(left_val, right_val);
            }
        } else if (op == TokenType::EQUALTO) {
            token_index++;
            is_comparison = true;
            long double right_val = primary_expr(tokens, is_comparison);
            left_val = (left_val == right_val) ? 1.0 : 0.0;
        } else if (op == TokenType::NOTEQUAL) {
            token_index++;
            is_comparison = true;
            long double right_val = primary_expr(tokens, is_comparison);
            left_val = (left_val != right_val) ? 1.0 : 0.0;
        } else if (op == TokenType::LESS) {
            token_index++;
            is_comparison = true;
            long double right_val = primary_expr(tokens, is_comparison);
            left_val = (left_val < right_val) ? 1.0 : 0.0;
        } else if (op == TokenType::GREATER) {
            token_index++;
            is_comparison = true;
            long double right_val = primary_expr(tokens, is_comparison);
            left_val = (left_val > right_val) ? 1.0 : 0.0;
        } else if (op == TokenType::LESSEQUAL) {
            token_index++;
            is_comparison = true;
            long double right_val = primary_expr(tokens, is_comparison);
            left_val = (left_val <= right_val) ? 1.0 : 0.0;
        } else if (op == TokenType::GREATEREQUAL) {
            token_index++;
            is_comparison = true;
            long double right_val = primary_expr(tokens, is_comparison);
            left_val = (left_val >= right_val) ? 1.0 : 0.0;
        } else {
            break;
        }
    }
    return left_val;
}

ArrayPtr parse_array(const vector<Token>& tokens) {
    Token open_tok = current(tokens);
    token_index++; // consume '['

    auto node = make_shared<ArrayNode>();

    while (token_index < tokens.size() && current(tokens).type != TokenType::RSQUARE) {
        Token cur = current(tokens);

        if (cur.type == TokenType::LSQUARE) {
            node->elements.push_back(parse_array(tokens));
        } else if (cur.type == TokenType::STRING_LITERAL) {
            node->elements.push_back(cur.value);
            token_index++;
        } else if (cur.type == TokenType::BOOL_LITERAL) {
            node->elements.push_back((cur.value == "true") ? 1 : 0);
            token_index++;
        } else {
            long double num = tier1_expr(tokens);
            if (floor(num) == num && num >= INT_MIN && num <= INT_MAX) {
                node->elements.push_back((int)num);
            } else {
                node->elements.push_back((double)num);
            }
        }

        if (token_index < tokens.size() && current(tokens).type == TokenType::COMMA) {
            token_index++; // consume ','
        } else if (token_index < tokens.size() && current(tokens).type != TokenType::RSQUARE) {
            error(current(tokens).line, "Expected ',' or ']' in array literal", tokens);
        }
    }

    if (token_index >= tokens.size() || current(tokens).type != TokenType::RSQUARE) {
        error(open_tok.line, "Expected closing ']'", tokens);
    }
    token_index++; // consume ']'
    return node;
}

// ==========================================
// Statement Parsers
// ==========================================
void VarDecl(const vector<Token>& tokens) {
    if (token_index >= tokens.size()) {
        error(0, "Unexpected EOF in variable declaration", tokens);
    }
    Token var_tok = current(tokens);
    string var_name = var_tok.value;
    token_index++; // Consume variable identifier

    if (token_index < tokens.size() && current(tokens).type == TokenType::ASSIGN) {
        token_index++; // Consume '='

        if (token_index < tokens.size() && current(tokens).type == TokenType::LSQUARE) {
            ArrayPtr arr = parse_array(tokens);
            vars[var_name] = variable(vartypes::ARR, arr);
            emitted_code += "    auto " + var_name + " = " + value_to_cpp_expr(Value{arr}) + ";\n";
        } else if (token_index < tokens.size() && current(tokens).type == TokenType::STRING_LITERAL) {
            string str_val = current(tokens).value;
            token_index++;
            vars[var_name] = variable(vartypes::STR, str_val);
<<<<<<< HEAD
            emitted_code += "    std::string " + var_name + " = \"" + escape_cpp_string(str_val) + "\";\n";
        } else {
            long double val = tier1_expr(tokens);
            if (floor(val) == val && val >= INT_MIN && val <= INT_MAX) {
                vars[var_name] = variable(vartypes::INT, (int)val);
            } else {
                vars[var_name] = variable(vartypes::FLT, (double)val);
            }
=======
            emitted_code += "    std::string " + var_name + " = \"" + str_val + "\";\n";
            str_memory[var_name] = str_val;
            memory.erase(var_name);
        } else {
            long double val = tier1_expr(tokens);
<<<<<<< HEAD
            vars[var_name] = variable(vartypes::INT, (int)val);
>>>>>>> main
            emitted_code += "    double " + var_name + " = " + to_string(val) + ";\n";
=======
            string literal = to_string(val);
            memory[var_name] = stod(literal);
            str_memory.erase(var_name);
            emitted_code += "    double " + var_name + " = " + literal + ";\n";
>>>>>>> 968fbfe7055e493f4546db5dea48ce2623cae9b2
        }
    } else {
        error(var_tok.line, "Expected '='", tokens);
    }
}

void cppimport(const vector<Token>& tokens) {
    Token imp_tok = current(tokens);
    token_index++; // Consume 'cppimport' keyword

    if (token_index >= tokens.size() || current(tokens).type != TokenType::STRING_LITERAL) {
        error(imp_tok.line, "Expected File Name after cppimport", tokens);
    }

    string file_path = current(tokens).value;

    if (file_exists(file_path)) {
        emitted_code += cat(file_path) + "\n";
        token_index++;
    } else {
        error(0, "File '" + file_path + "' was not found in this directory", tokens);
    }
}

void SquareRoot(const vector<Token>& tokens) {
    Token tok = current(tokens);
    token_index++; // consume sqrt
    if (token_index < tokens.size() && current(tokens).type == TokenType::ASSIGN) {
        error(tok.line, "Cannot name a variable sqrt", tokens);
    } else if (token_index >= tokens.size() || current(tokens).type != TokenType::LPAREN) {
        error(tok.line, "Expected '(' after sqrt", tokens);
    }
}

void PrintStatement(const vector<Token>& tokens) {
    Token print_tok = current(tokens);
    token_index++; // Consume 'print'

    if (token_index >= tokens.size() || current(tokens).type != TokenType::LPAREN) {
        error(print_tok.line, "Expected '(' after 'print'", tokens);
    }
    token_index++; // Consume '('

    string print_arg = "";
<<<<<<< HEAD
    if (token_index < tokens.size() && current(tokens).type == TokenType::STRING_LITERAL) {
        print_arg = "\"" + escape_cpp_string(current(tokens).value) + "\"";
        token_index++;
    } else if (token_index < tokens.size() && current(tokens).type == TokenType::IDENTIFIER &&
               token_index + 1 < tokens.size() && right(tokens).type == TokenType::RPAREN &&
               vars.find(current(tokens).value) != vars.end()) {
        const auto& var_entry = vars[current(tokens).value];
        if (var_entry.type == vartypes::ARR) {
            print_arg = "\"" + escape_cpp_string(value_to_string(var_entry.value)) + "\"";
        } else {
            print_arg = current(tokens).value;
        }
        token_index++;
    } else {
        bool is_comp = false;
        long double val = tier1_expr(tokens, is_comp);
        if (is_comp) {
            print_arg = (val != 0.0) ? "\"true\"" : "\"false\"";
        } else {
            print_arg = to_string(val);
        }
=======
    ostringstream shown; // formatted the way std::cout would print it
    if (token_index < tokens.size() && tokens[token_index].type == TokenType::STRING_LITERAL) {
        print_arg = "\"" + tokens[token_index].value + "\"";
        shown << tokens[token_index].value;
        token_index++;
    }
    else if (token_index < tokens.size() && tokens[token_index].type == TokenType::IDENTIFIER) {
        print_arg = tokens[token_index].value;
        if (str_memory.count(print_arg)) shown << str_memory[print_arg];
        else if (memory.count(print_arg)) shown << memory[print_arg];
        else throw runtime_error("Error: Variable '" + print_arg + "' is not defined (line " + to_string(tokens[token_index].line) + ")");
        token_index++;
    }
    else {
        long double val = tier1_expr(tokens);
        print_arg = to_string(val);
        shown << stod(print_arg);
>>>>>>> 968fbfe7055e493f4546db5dea48ce2623cae9b2
    }

    if (token_index >= tokens.size() || current(tokens).type != TokenType::RPAREN) {
        int err_line = (token_index < tokens.size()) ? current(tokens).line : print_tok.line;
        error(err_line, "Expected ')' in print statement", tokens);
    }
    token_index++; // Consume ')'

    if (!has_error) {
        emitted_code += "    std::cout << " + print_arg + " << std::endl;\n";
        program_output += shown.str() + "\n";
    }
}

// ==========================================
// Transpiler: Star source (imports already resolved) -> C++ source
// ==========================================
string transpile_source(const string& combined_source) {
    token_index = 0;
    has_error = false;
    emitted_code = "";
    program_output = "";
    memory.clear();
    str_memory.clear();

<<<<<<< HEAD
void ifloop(const vector<Token>& tokens, string& body_code, string& header_code, const string& indent) {
    Token if_tok = current(tokens);
    token_index++; // consume "if"

    if (token_index >= tokens.size()) {
        error(if_tok.line, "Unexpected EOF in if statement", tokens);
    }

    bool is_comp = false;
    long double cond = tier1_expr(tokens, is_comp);

    if (token_index >= tokens.size() || current(tokens).type != TokenType::LCURLY) {
        int err_line = (token_index < tokens.size()) ? current(tokens).line : if_tok.line;
        error(err_line, "Expected '{' after if condition", tokens);
    }
    token_index++; // consume '{'

    body_code += indent + "if (" + to_string(cond) + ") {\n";

    string inner_indent = indent + "    ";
    while (token_index < tokens.size() && current(tokens).type != TokenType::RCURLY && current(tokens).type != TokenType::EOF_TOKEN) {
        parse_statement(tokens, body_code, header_code, inner_indent);
    }

    if (token_index >= tokens.size() || current(tokens).type != TokenType::RCURLY) {
        error(if_tok.line, "Expected '}' to close if block", tokens);
    }
    token_index++; // consume '}'

    body_code += indent + "}\n";

    // Optional 'else' or 'else if'
    if (token_index < tokens.size() && current(tokens).type == TokenType::ELSE) {
        token_index++; // consume 'else'
        if (token_index < tokens.size() && current(tokens).type == TokenType::IF) {
            body_code += indent + "else ";
            string else_if_code = "";
            ifloop(tokens, else_if_code, header_code, indent);
            if (else_if_code.rfind(indent, 0) == 0) {
                else_if_code = else_if_code.substr(indent.length());
            }
            body_code += else_if_code;
        } else if (token_index < tokens.size() && current(tokens).type == TokenType::LCURLY) {
            token_index++; // consume '{'
            body_code += indent + "else {\n";
            while (token_index < tokens.size() && current(tokens).type != TokenType::RCURLY && current(tokens).type != TokenType::EOF_TOKEN) {
                parse_statement(tokens, body_code, header_code, inner_indent);
            }
            if (token_index >= tokens.size() || current(tokens).type != TokenType::RCURLY) {
                error(if_tok.line, "Expected '}' to close else block", tokens);
            }
            token_index++; // consume '}'
            body_code += indent + "}\n";
        } else {
            int err_line = (token_index < tokens.size()) ? current(tokens).line : if_tok.line;
            error(err_line, "Expected '{' or 'if' after 'else'", tokens);
        }
    }
}



void parse_statement(const vector<Token>& tokens, string& body_code, string& header_code, const string& indent = "    ") {
    if (token_index >= tokens.size() || current(tokens).type == TokenType::EOF_TOKEN) {
        return;
    }

    try {
        TokenType type = current(tokens).type;

        if (type == TokenType::PRINT) {
=======
    vector<Token> tokens = tokenize(combined_source);

    string header_code = "#include <iostream>\n";
    string body_code = "";

    while (token_index < tokens.size() && tokens[token_index].type != TokenType::EOF_TOKEN) {
        if (tokens[token_index].type == TokenType::PRINT) {
>>>>>>> main
            PrintStatement(tokens);
            body_code += emitted_code;
            emitted_code = "";
        } else if (tokens[token_index].type == TokenType::CPPIMPORT) {
            cppimport(tokens);
            header_code += emitted_code + "\n";
            emitted_code = "";
        } else if (tokens[token_index].type == TokenType::IDENTIFIER) {
            VarDecl(tokens);
            body_code += emitted_code;
            emitted_code = "";
        } else {
            token_index++;
        }
    }

    // Assembly of valid C++ source structure
    return header_code + "int main() {\n" + body_code + "    return 0;\n}\n";
}
