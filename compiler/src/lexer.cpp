#include "zrud/lexer.h"
#include <cctype>
#include <iostream>
#include <unordered_map>

namespace zrud {

static const std::unordered_map<std::string, TokenType> keywords = {
    {"let", TokenType::LET}, {"const", TokenType::CONST}, {"fn", TokenType::FN},
    {"return", TokenType::RETURN}, {"if", TokenType::IF}, {"else", TokenType::ELSE},
    {"while", TokenType::WHILE}, {"for", TokenType::FOR}, {"match", TokenType::MATCH},
    {"impl", TokenType::IMPL}, {"interface", TokenType::INTERFACE},
    {"async", TokenType::ASYNC}, {"await", TokenType::AWAIT},
    {"true", TokenType::TRUE}, {"false", TokenType::FALSE},
    {"void", TokenType::VOID}, {"break", TokenType::BREAK},
    {"continue", TokenType::CONTINUE}, {"in", TokenType::IN},
    {"as", TokenType::AS}, {"mut", TokenType::MUT}, {"pub", TokenType::PUB},
    {"priv", TokenType::PRIV}, {"use", TokenType::USE}, {"mod", TokenType::MOD},
    {"struct", TokenType::STRUCT}, {"enum", TokenType::ENUM},
    {"trait", TokenType::TRAIT}, {"where", TokenType::WHERE},
    {"move", TokenType::MOVE}, {"unsafe", TokenType::UNSAFE},
    {"static", TokenType::STATIC}, {"sizeof", TokenType::SIZEOF},
    {"typeof", TokenType::TYPEOF}, {"syscall", TokenType::SYSCALL},
    {"emit_bytes", TokenType::EMIT_BYTES}
};

Lexer::Lexer(std::string source) : source_(std::move(source)) {}

bool Lexer::is_at_end() const { return current_ >= source_.size(); }

char Lexer::advance() { return source_[current_++]; }

char Lexer::peek() const { return is_at_end() ? '\0' : source_[current_]; }

char Lexer::peek_next() const {
    return (current_ + 1 >= source_.size()) ? '\0' : source_[current_ + 1];
}

bool Lexer::match(char expected) {
    if (is_at_end() || source_[current_] != expected) return false;
    current_++;
    return true;
}

void Lexer::skip_whitespace() {
    for (;;) {
        char c = peek();
        switch (c) {
            case ' ': case '\r': case '\t': advance(); break;
            case '\n': line_++; column_ = 1; advance(); break;
            case '/':
                if (peek_next() == '/') {
                    while (peek() != '\n' && !is_at_end()) advance();
                } else if (peek_next() == '*') {
                    advance(); advance();
                    while (!(peek() == '*' && peek_next() == '/') && !is_at_end()) {
                        if (peek() == '\n') { line_++; column_ = 1; }
                        advance();
                    }
                    if (!is_at_end()) { advance(); advance(); }
                } else {
                    return;
                }
                break;
            default: return;
        }
        column_++;
    }
}

Token Lexer::make_token(TokenType type, std::variant<std::monostate, int64_t, double, std::string, bool> literal) {
    return Token{type, source_.substr(start_, current_ - start_), literal, line_, column_};
}

Token Lexer::error_token(const std::string& message) {
    return Token{TokenType::ERROR, message, {}, line_, column_};
}

void Lexer::add_token(TokenType type, std::variant<std::monostate, int64_t, double, std::string, bool> literal) {
    std::string text = source_.substr(start_, current_ - start_);
    tokens_.push_back(Token{type, text, literal, line_, column_});
}

bool Lexer::is_alpha(char c) const { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

bool Lexer::is_digit(char c) const { return c >= '0' && c <= '9'; }

bool Lexer::is_alpha_numeric(char c) const { return is_alpha(c) || is_digit(c); }

TokenType Lexer::check_keyword(const std::string& text) {
    auto it = keywords.find(text);
    return (it != keywords.end()) ? it->second : TokenType::IDENTIFIER;
}

void Lexer::scan_identifier() {
    while (is_alpha_numeric(peek())) advance();
    std::string text = source_.substr(start_, current_ - start_);
    TokenType type = check_keyword(text);
    add_token(type);
}

void Lexer::scan_number() {
    while (is_digit(peek())) advance();
    if (peek() == '.' && is_digit(peek_next())) {
        advance();
        while (is_digit(peek())) advance();
        add_token(TokenType::NUMBER, std::stod(source_.substr(start_, current_ - start_)));
    } else {
        add_token(TokenType::NUMBER, std::stoll(source_.substr(start_, current_ - start_)));
    }
}

void Lexer::scan_string() {
    while (peek() != '"' && !is_at_end()) {
        if (peek() == '\n') line_++;
        if (peek() == '\\') advance();
        advance();
    }
    if (is_at_end()) {
        tokens_.push_back(error_token("Unterminated string."));
        return;
    }
    advance();
    std::string value = source_.substr(start_ + 1, current_ - start_ - 2);
    add_token(TokenType::STRING, value);
}

void Lexer::scan_char() {
    advance();
    char c = advance();
    if (peek() != '\'') {
        tokens_.push_back(error_token("Unterminated char literal."));
        return;
    }
    advance();
    add_token(TokenType::CHAR, std::string(1, c));
}

void Lexer::scan_token() {
    if (is_at_end()) return;
    char c = advance();
    switch (c) {
        case '(': add_token(TokenType::LEFT_PAREN); break;
        case ')': add_token(TokenType::RIGHT_PAREN); break;
        case '{': add_token(TokenType::LEFT_BRACE); break;
        case '}': add_token(TokenType::RIGHT_BRACE); break;
        case '[': add_token(TokenType::LEFT_BRACKET); break;
        case ']': add_token(TokenType::RIGHT_BRACKET); break;
        case ',': add_token(TokenType::COMMA); break;
        case '.': add_token(TokenType::DOT); break;
        case '-': add_token(match('>') ? TokenType::ARROW : TokenType::MINUS); break;
        case '+': add_token(TokenType::PLUS); break;
        case ';': add_token(TokenType::SEMICOLON); break;
        case ':': add_token(match(':') ? TokenType::COLON : TokenType::COLON); break;
        case '/': add_token(match('/') ? TokenType::SLASH : TokenType::SLASH); break;
        case '*': add_token(TokenType::STAR); break;
        case '%': add_token(TokenType::PERCENT); break;
        case '!': add_token(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG); break;
        case '=': add_token(match('=') ? TokenType::EQUAL_EQUAL : TokenType::EQUAL); break;
        case '<': add_token(match('=') ? TokenType::LESS_EQUAL : match('<') ? TokenType::LESS_LESS : TokenType::LESS); break;
        case '>': add_token(match('=') ? TokenType::GREATER_EQUAL : match('>') ? TokenType::GREATER_GREATER : TokenType::GREATER); break;
        case '&': add_token(match('&') ? TokenType::AMP_AMP : TokenType::AMP); break;
        case '|': add_token(match('|') ? TokenType::PIPE_PIPE : TokenType::PIPE); break;
        case '^': add_token(TokenType::CARET); break;
        case '~': add_token(TokenType::TILDE); break;
        case '"': scan_string(); break;
        case '\'': scan_char(); break;
        default:
            if (is_digit(c)) { scan_number(); }
            else if (is_alpha(c)) { scan_identifier(); }
            else { add_token(TokenType::ERROR); }
            break;
    }
}

std::vector<Token> Lexer::tokenize() {
    while (!is_at_end()) {
        start_ = current_;
        skip_whitespace();
        start_ = current_;
        scan_token();
    }
    add_token(TokenType::END_OF_FILE);
    return tokens_;
}

} // namespace zrud
