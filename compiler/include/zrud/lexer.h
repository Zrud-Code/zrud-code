#pragma once

#include <string>
#include <vector>
#include <variant>
#include <optional>

namespace zrud {

enum class TokenType {
    // Single-char tokens
    LEFT_PAREN, RIGHT_PAREN, LEFT_BRACE, RIGHT_BRACE,
    LEFT_BRACKET, RIGHT_BRACKET, COMMA, DOT, MINUS, PLUS,
    SEMICOLON, COLON, SLASH, STAR, PERCENT,
    // One or two char tokens
    BANG, BANG_EQUAL, EQUAL, EQUAL_EQUAL,
    GREATER, GREATER_EQUAL, LESS, LESS_EQUAL,
    AMP, AMP_AMP, PIPE, PIPE_PIPE, CARET, TILDE,
    LESS_LESS, GREATER_GREATER, ARROW, FAT_ARROW,
    // Literals
    IDENTIFIER, STRING, NUMBER, CHAR,
    // Keywords
    LET, CONST, FN, RETURN, IF, ELSE, WHILE, FOR,
    MATCH, IMPL, INTERFACE, ASYNC, AWAIT, TRUE, FALSE,
    VOID, BREAK, CONTINUE, IN, AS, MUT, PUB, PRIV,
    USE, MOD, STRUCT, ENUM, TRAIT, WHERE, MOVE, UNSAFE,
    STATIC, SIZEOF, TYPEOF,
    // System / low-level
    SYSCALL, EMIT_BYTES,
    // Pseudo
    END_OF_FILE, ERROR
};

struct Token {
    TokenType type;
    std::string lexeme;
    std::variant<std::monostate, int64_t, double, std::string, bool> literal;
    int line;
    int column;
};

class Lexer {
public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string source_;
    std::vector<Token> tokens_;
    size_t start_ = 0;
    size_t current_ = 0;
    int line_ = 1;
    int column_ = 1;

    bool is_at_end() const;
    char advance();
    char peek() const;
    char peek_next() const;
    bool match(char expected);
    void skip_whitespace();
    void scan_token();
    void scan_identifier();
    void scan_number();
    void scan_string();
    void scan_char();
    Token make_token(TokenType type, std::variant<std::monostate, int64_t, double, std::string, bool> literal = {});
    Token error_token(const std::string& message);
    void add_token(TokenType type, std::variant<std::monostate, int64_t, double, std::string, bool> literal = {});
    bool is_alpha(char c) const;
    bool is_digit(char c) const;
    bool is_alpha_numeric(char c) const;
    TokenType check_keyword(const std::string& text);
};

} // namespace zrud
