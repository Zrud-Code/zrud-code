#include "zrud/parser.h"
#include <iostream>
#include <stdexcept>

namespace zrud {

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

bool Parser::is_at_end() const { return check(TokenType::END_OF_FILE); }

Token Parser::peek() const { return tokens_[current_]; }

Token Parser::previous() const { return tokens_[current_ - 1]; }

bool Parser::check(TokenType type) const {
    if (is_at_end()) return false;
    return peek().type == type;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::advance() {
    if (!is_at_end()) current_++;
    return previous();
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    throw std::runtime_error("Parse error at line " + std::to_string(peek().line) + ": " + message);
}

bool Parser::check_keyword(TokenType type) const {
    return check(type);
}

std::vector<StmtPtr> Parser::parse() {
    std::vector<StmtPtr> statements;
    while (!is_at_end()) {
        statements.push_back(parse_declaration());
    }
    return statements;
}

std::vector<StmtPtr> Parser::parse_statements() {
    std::vector<StmtPtr> statements;
    while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
        statements.push_back(parse_declaration());
    }
    return statements;
}

StmtPtr Parser::parse_statement() {
    if (match({TokenType::PRINT})) return parse_print_stmt();
    if (match({TokenType::IF})) return parse_if_stmt();
    if (match({TokenType::WHILE})) return parse_while_stmt();
    if (match({TokenType::RETURN})) return parse_return_stmt();
    if (match({TokenType::LEFT_BRACE})) return parse_block();
    return parse_expr_stmt();
}

StmtPtr Parser::parse_declaration() {
    try {
        if (match({TokenType::FN})) return parse_function();
        if (match({TokenType::LET, TokenType::CONST})) return parse_var_decl();
        return parse_statement();
    } catch (const std::runtime_error&) {
        synchronize();
        return nullptr;
    }
}

StmtPtr Parser::parse_var_decl() {
    bool is_mutable = previous().type == TokenType::LET;
    Token name = consume(TokenType::IDENTIFIER, "Expect variable name.");

    std::optional<Token> type_annotation;
    if (match({TokenType::COLON})) {
        type_annotation = consume(TokenType::IDENTIFIER, "Expect type name after ':'.");
    }

    ExprPtr initializer = nullptr;
    if (match({TokenType::EQUAL})) {
        initializer = parse_expression();
    }

    consume(TokenType::SEMICOLON, "Expect ';' after variable declaration.");
    return std::make_unique<VarDecl>(VarDecl{name, type_annotation, std::move(initializer), is_mutable});
}

StmtPtr Parser::parse_function() {
    Token name = consume(TokenType::IDENTIFIER, "Expect function name.");
    bool is_async = match({TokenType::ASYNC});

    consume(TokenType::LEFT_PAREN, "Expect '(' after function name.");
    std::vector<Token> parameters;
    std::vector<Token> parameter_types;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            Token param = consume(TokenType::IDENTIFIER, "Expect parameter name.");
            parameters.push_back(param);
            if (match({TokenType::COLON})) {
                Token type_tok = consume(TokenType::IDENTIFIER, "Expect parameter type.");
                parameter_types.push_back(type_tok);
            } else {
                parameter_types.push_back(Token{TokenType::IDENTIFIER, "auto", {}, 0, 0});
            }
        } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");

    std::optional<Token> return_type;
    if (match({TokenType::COLON})) {
        // Could be -> return type or just : type
        if (match({TokenType::GREATER})) {
            consume(TokenType::EQUAL, "Expect '=' after '->'.");
            return_type = consume(TokenType::IDENTIFIER, "Expect return type.");
        } else {
            return_type = previous();
        }
    }

    consume(TokenType::LEFT_BRACE, "Expect '{' before function body.");
    auto body = parse_statements();
    consume(TokenType::RIGHT_BRACE, "Expect '}' after function body.");

    return std::make_unique<FunctionStmt>(FunctionStmt{
        name, parameters, parameter_types, return_type, is_async, std::move(body)
    });
}

StmtPtr Parser::parse_print_stmt() {
    ExprPtr value = parse_expression();
    consume(TokenType::SEMICOLON, "Expect ';' after value.");
    return std::make_unique<PrintStmt>(PrintStmt{std::move(value)});
}

StmtPtr Parser::parse_expr_stmt() {
    ExprPtr expr = parse_expression();
    consume(TokenType::SEMICOLON, "Expect ';' after expression.");
    return std::make_unique<ExpressionStmt>(ExpressionStmt{std::move(expr)});
}

StmtPtr Parser::parse_if_stmt() {
    consume(TokenType::LEFT_PAREN, "Expect '(' after 'if'.");
    ExprPtr condition = parse_expression();
    consume(TokenType::RIGHT_PAREN, "Expect ')' after if condition.");

    StmtPtr then_branch = parse_statement();
    std::optional<StmtPtr> else_branch;
    if (match({TokenType::ELSE})) {
        else_branch = parse_statement();
    }

    return std::make_unique<IfStmt>(IfStmt{std::move(condition), std::move(then_branch), std::move(else_branch)});
}

StmtPtr Parser::parse_while_stmt() {
    consume(TokenType::LEFT_PAREN, "Expect '(' after 'while'.");
    ExprPtr condition = parse_expression();
    consume(TokenType::RIGHT_PAREN, "Expect ')' after while condition.");
    StmtPtr body = parse_statement();
    return std::make_unique<WhileStmt>(WhileStmt{std::move(condition), std::move(body)});
}

StmtPtr Parser::parse_return_stmt() {
    std::optional<ExprPtr> value;
    if (!check(TokenType::SEMICOLON)) {
        value = parse_expression();
    }
    consume(TokenType::SEMICOLON, "Expect ';' after return value.");
    return std::make_unique<ReturnStmt>(ReturnStmt{std::move(value)});
}

StmtPtr Parser::parse_block() {
    auto statements = parse_statements();
    consume(TokenType::RIGHT_BRACE, "Expect '}' after block.");
    return std::make_unique<BlockStmt>(BlockStmt{std::move(statements)});
}

ExprPtr Parser::parse_expression() {
    return parse_assignment();
}

ExprPtr Parser::parse_assignment() {
    ExprPtr expr = parse_match();
    if (match({TokenType::EQUAL})) {
        Token equals = previous();
        ExprPtr value = parse_assignment();
        if (auto* var = dynamic_cast<Variable*>(expr.get())) {
            return std::make_unique<Assign>(Assign{var->name, std::move(value)});
        }
        throw std::runtime_error("Invalid assignment target at line " + std::to_string(equals.line));
    }
    return expr;
}

ExprPtr Parser::parse_match() {
    ExprPtr expr = parse_or();
    if (match({TokenType::MATCH})) {
        std::vector<MatchArm> arms;
        consume(TokenType::LEFT_BRACE, "Expect '{' after match subject.");
        while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
            ExprPtr pattern = parse_expression();
            consume(TokenType::FAT_ARROW, "Expect '=>' after match pattern.");
            ExprPtr body = parse_expression();
            consume(TokenType::COMMA, "Expect ',' after match arm.");
            arms.push_back(MatchArm{std::move(pattern), std::move(body)});
        }
        consume(TokenType::RIGHT_BRACE, "Expect '}' after match arms.");
        return std::make_unique<Match>(Match{std::move(expr), std::move(arms)});
    }
    return expr;
}

ExprPtr Parser::parse_or() {
    ExprPtr expr = parse_and();
    while (match({TokenType::PIPE_PIPE})) {
        Token op = previous();
        ExprPtr right = parse_and();
        expr = std::make_unique<Binary>(Binary{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_and() {
    ExprPtr expr = parse_equality();
    while (match({TokenType::AMP_AMP})) {
        Token op = previous();
        ExprPtr right = parse_equality();
        expr = std::make_unique<Binary>(Binary{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_equality() {
    ExprPtr expr = parse_comparison();
    while (match({TokenType::BANG_EQUAL, TokenType::EQUAL_EQUAL})) {
        Token op = previous();
        ExprPtr right = parse_comparison();
        expr = std::make_unique<Binary>(Binary{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_comparison() {
    ExprPtr expr = parse_term();
    while (match({TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL})) {
        Token op = previous();
        ExprPtr right = parse_term();
        expr = std::make_unique<Binary>(Binary{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_term() {
    ExprPtr expr = parse_factor();
    while (match({TokenType::MINUS, TokenType::PLUS})) {
        Token op = previous();
        ExprPtr right = parse_factor();
        expr = std::make_unique<Binary>(Binary{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_factor() {
    ExprPtr expr = parse_unary();
    while (match({TokenType::STAR, TokenType::SLASH, TokenType::PERCENT})) {
        Token op = previous();
        ExprPtr right = parse_unary();
        expr = std::make_unique<Binary>(Binary{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_unary() {
    if (match({TokenType::BANG, TokenType::MINUS})) {
        Token op = previous();
        ExprPtr operand = parse_unary();
        return std::make_unique<Unary>(Unary{op, std::move(operand)});
    }
    return parse_call();
}

ExprPtr Parser::parse_call() {
    ExprPtr expr = parse_primary();
    while (true) {
        if (match({TokenType::LEFT_PAREN})) {
            Token paren = previous();
            std::vector<ExprPtr> arguments;
            if (!check(TokenType::RIGHT_PAREN)) {
                do {
                    arguments.push_back(parse_expression());
                } while (match({TokenType::COMMA}));
            }
            consume(TokenType::RIGHT_PAREN, "Expect ')' after arguments.");
            expr = std::make_unique<Call>(Call{std::move(expr), paren, std::move(arguments)});
        } else {
            break;
        }
    }
    return expr;
}

ExprPtr Parser::parse_primary() {
    if (match({TokenType::FALSE})) return std::make_unique<Literal>(Literal{false});
    if (match({TokenType::TRUE})) return std::make_unique<Literal>(Literal{true});
    if (match({TokenType::NUMBER, TokenType::STRING, TokenType::CHAR})) {
        return std::make_unique<Literal>(Literal{previous().literal});
    }
    if (match({TokenType::IDENTIFIER})) {
        return std::make_unique<Variable>(Variable{previous()});
    }
    if (match({TokenType::LEFT_PAREN})) {
        ExprPtr expr = parse_expression();
        consume(TokenType::RIGHT_PAREN, "Expect ')' after expression.");
        return std::make_unique<Grouping>(Grouping{std::move(expr)});
    }
    throw std::runtime_error("Expect expression at line " + std::to_string(peek().line));
}

void Parser::synchronize() {
    advance();
    while (!is_at_end()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
            case TokenType::FN:
            case TokenType::LET:
            case TokenType::CONST:
            case TokenType::IF:
            case TokenType::WHILE:
            case TokenType::FOR:
            case TokenType::RETURN:
                return;
            default: break;
        }
        advance();
    }
}

} // namespace zrud
