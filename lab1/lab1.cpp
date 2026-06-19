#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_set>
#include <cctype>
#include <iomanip>

using namespace std;

// TokenType enum
enum class TokenType {
    KEYWORD,
    IDENTIFIER,
    NUMBER,
    STRING,
    OPERATOR,
    PUNCTUATION,
    UNKNOWN
};

// Token class
class Token {
public:
    string lexeme;
    TokenType type;

    Token(const string& lexeme, TokenType type) : lexeme(lexeme), type(type) {}
};

// Lexer class
class Lexer {
private:
    string source;
    size_t pos;
    
    const unordered_set<string> KEYWORDS = {
        "int", "float", "double", "char", "bool", "void", "string",
        "if", "else", "while", "for", "do", "switch", "case", "break",
        "continue", "return", "class", "struct", "public", "private",
        "protected", "new", "delete", "true", "false", "nullptr",
        "const", "static"
    };

    char current() const {
        if (pos < source.length()) {
            return source[pos];
        }
        return '\0';
    }

    char peek(int offset = 1) const {
        size_t p = pos + offset;
        if (p < source.length()) {
            return source[p];
        }
        return '\0';
    }

    void advance() {
        if (pos < source.length()) {
            pos++;
        }
    }

    void skip_whitespace() {
        while (isspace(current())) {
            advance();
        }
    }

    Token read_number() {
        string lexeme = "";
        bool has_dot = false;

        while (isdigit(current()) || (current() == '.' && !has_dot)) {
            if (current() == '.') {
                has_dot = true;
            }
            lexeme += current();
            advance();
        }

        return Token(lexeme, TokenType::NUMBER);
    }

    Token read_word() {
        string lexeme = "";

        while (isalnum(current()) || current() == '_') {
            lexeme += current();
            advance();
        }

        TokenType token_type = (KEYWORDS.find(lexeme) != KEYWORDS.end()) 
                               ? TokenType::KEYWORD 
                               : TokenType::IDENTIFIER;

        return Token(lexeme, token_type);
    }

    Token read_string() {
        char quote = current();
        string lexeme(1, quote);
        advance();

        while (current() != quote && current() != '\0') {
            lexeme += current();
            advance();
        }

        if (current() == quote) {
            lexeme += current();
            advance();
        }

        return Token(lexeme, TokenType::STRING);
    }

    Token read_operator() {
        char c = current();
        char nx = peek();

        string lexeme(1, c);
        advance();

        unordered_set<string> two_char_ops = {
            "==", "!=", "<=", ">=",
            "&&", "||", "++", "--",
            "+=", "-=", "*=", "/="
        };

        string combined = lexeme + nx;
        if (two_char_ops.find(combined) != two_char_ops.end()) {
            lexeme += nx;
            advance();
        }

        return Token(lexeme, TokenType::OPERATOR);
    }

    Token read_punctuation() {
        string lexeme(1, current());
        advance();
        return Token(lexeme, TokenType::PUNCTUATION);
    }

public:
    Lexer(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) {
            throw runtime_error("Cannot open file: " + filename);
        }
        
        string line;
        while (getline(file, line)) {
            source += line + "\n";
        }
        file.close();
        
        pos = 0;
    }

    vector<Token> tokenize() {
        vector<Token> tokens;

        while (pos < source.length()) {
            skip_whitespace();

            if (pos >= source.length()) {
                break;
            }

            char c = current();

            // Single line comment
            if (c == '/' && peek() == '/') {
                while (current() != '\n' && current() != '\0') {
                    advance();
                }
                continue;
            }

            // Multi line comment
            if (c == '/' && peek() == '*') {
                advance();
                advance();

                while (pos < source.length()) {
                    if (current() == '*' && peek() == '/') {
                        advance();
                        advance();
                        break;
                    }
                    advance();
                }
                continue;
            }

            if (isdigit(c)) {
                tokens.push_back(read_number());
            }
            else if (isalpha(c) || c == '_') {
                tokens.push_back(read_word());
            }
            else if (c == '"' || c == '\'') {
                tokens.push_back(read_string());
            }
            else if (string("+-*/=<>!&|%^").find(c) != string::npos) {
                tokens.push_back(read_operator());
            }
            else if (string("(){}[];,.:?#").find(c) != string::npos) {
                tokens.push_back(read_punctuation());
            }
            else {
                tokens.push_back(Token(string(1, c), TokenType::UNKNOWN));
                advance();
            }
        }

        return tokens;
    }

    static void print_tokens(const vector<Token>& tokens) {
        cout << left << setw(25) << "LEXEME" << "TOKEN TYPE" << endl;
        cout << string(45, '-') << endl;

        for (const auto& token : tokens) {
            string type_str;
            switch (token.type) {
                case TokenType::KEYWORD: type_str = "KEYWORD"; break;
                case TokenType::IDENTIFIER: type_str = "IDENTIFIER"; break;
                case TokenType::NUMBER: type_str = "NUMBER"; break;
                case TokenType::STRING: type_str = "STRING"; break;
                case TokenType::OPERATOR: type_str = "OPERATOR"; break;
                case TokenType::PUNCTUATION: type_str = "PUNCTUATION"; break;
                case TokenType::UNKNOWN: type_str = "UNKNOWN"; break;
            }
            cout << left << setw(25) << token.lexeme << type_str << endl;
        }
    }
};

// Main function – now automatically tests "example.txt"
int main() {
    const string filename = "example.txt";   // Hardcoded test file
    cout << "Testing lexer on file: " << filename << endl;

    try {
        Lexer lexer(filename);
        vector<Token> tokens = lexer.tokenize();

        cout << "\nTotal tokens found: " << tokens.size() << "\n" << endl;
        Lexer::print_tokens(tokens);

    } catch (const exception& e) {
        cout << "Error: " << e.what() << endl;
        cout << "\nMake sure 'example.txt' exists in the current directory." << endl;
        return 1;
    }

    return 0;
}