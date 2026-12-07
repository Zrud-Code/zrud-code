#include "zrud/parser.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>

namespace zrud {

Parser::Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)) {}

bool Parser::is_at_end() const { return current_ >= tokens_.size(); }

Token Parser::peek() const { return tokens_[current_]; }

Token Parser::previous() const { return tokens_[current_ - 1]; }

bool Parser::check(TokenType type) const {
    if (is_at_end()) return false;
    return tokens_[current_].type == type;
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
    throw std::runtime_error("Parser error: " + message);
}

std::vector<StmtPtr> Parser::parse() {
    return parse_statements();
}

std::vector<StmtPtr> Parser::parse_statements() {
    std::vector<StmtPtr> statements;
    while (!is_at_end()) {
        StmtPtr stmt = parse_declaration();
        if (stmt) statements.push_back(std::move(stmt));
    }
    return statements;
}

StmtPtr Parser::parse_declaration() {
    try {
        if (match({TokenType::FN})) return parse_function();
        if (match({TokenType::LET, TokenType::CONST})) return parse_var_decl();
        return parse_statement();
    } catch (std::runtime_error& e) {
        std::cerr << "Parse error: " << e.what() << "\n";
        synchronize();
        return nullptr;
    }
}

StmtPtr Parser::parse_var_decl() {
    bool is_mutable = previous().type == TokenType::LET;
    Token name = consume(TokenType::IDENTIFIER, "Expect variable name.");

    std::optional<Token> type_annotation;
    if (match({TokenType::COLON})) {
        type_annotation = consume(TokenType::IDENTIFIER, "Expect type name.");
    }

    ExprPtr initializer = nullptr;
    if (match({TokenType::EQUAL})) {
        initializer = parse_expression();
    }

    consume(TokenType::SEMICOLON, "Expect ';' after variable declaration.");
    return std::make_unique<VarDeclStmt>(VarDeclStmt{name, type_annotation, std::move(initializer), is_mutable});
}

StmtPtr Parser::parse_function() {
    std::cerr << "DEBUG parse_function: starting\n";
    Token name = consume(TokenType::IDENTIFIER, "Expect function name.");
    std::cerr << "DEBUG parse_function: name='" << name.lexeme << "'\n";

    consume(TokenType::LEFT_PAREN, "Expect '(' after function name.");
    std::vector<Token> parameters;
    std::vector<Token> parameter_types;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            Token param_name = consume(TokenType::IDENTIFIER, "Expect parameter name.");
            consume(TokenType::COLON, "Expect ':' after parameter name.");
            Token param_type = consume(TokenType::IDENTIFIER, "Expect parameter type.");
            parameters.push_back(param_name);
            parameter_types.push_back(param_type);
        } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");

    std::optional<Token> return_type;
    if (match({TokenType::ARROW})) {
        // Accept both IDENTIFIER (user types) and type keywords (VOID, I32, I64, etc.)
        if (check(TokenType::IDENTIFIER) || check(TokenType::VOID)) {
            return_type = advance();
        } else {
            throw std::runtime_error("Expect return type.");
        }
    }

    bool is_async = false;
    if (match({TokenType::ASYNC})) {
        is_async = true;
    }

    std::cerr << "DEBUG parse_function: before LEFT_BRACE\n";
    consume(TokenType::LEFT_BRACE, "Expect '{' before function body.");
    std::cerr << "DEBUG parse_function: after LEFT_BRACE\n";
    StmtPtr block_stmt = parse_block();
    std::cerr << "DEBUG parse_function: after parse_block\n";
    auto* block = dynamic_cast<BlockStmt*>(block_stmt.get());
    if (!block) {
        throw std::runtime_error("Expect block statement for function body.");
    }
    std::vector<StmtPtr> body = std::move(block->statements);

    return std::make_unique<FunctionStmt>(FunctionStmt{name, parameters, parameter_types, return_type, is_async, std::move(body)});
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
    std::vector<StmtPtr> statements;
    while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
        StmtPtr stmt = parse_declaration();
        if (stmt) statements.push_back(std::move(stmt));
    }
    consume(TokenType::RIGHT_BRACE, "Expect '}' after block.");
    return std::make_unique<BlockStmt>(BlockStmt{std::move(statements)});
}

StmtPtr Parser::parse_statement() {
    if (match({TokenType::IF})) return parse_if_stmt();
    if (match({TokenType::WHILE})) return parse_while_stmt();
    if (match({TokenType::RETURN})) return parse_return_stmt();
    if (match({TokenType::LEFT_BRACE})) return parse_block();
    if (match({TokenType::MATCH})) return parse_match_stmt();
    return parse_expr_stmt();
}

StmtPtr Parser::parse_match_stmt() {
    consume(TokenType::LEFT_BRACE, "Expect '{' after match.");
    std::vector<MatchArm> arms;
    while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
        ExprPtr pattern = parse_expression();
        consume(TokenType::FAT_ARROW, "Expect '=>' in match arm.");
        ExprPtr body = parse_expression();
        arms.push_back(MatchArm{std::move(pattern), std::move(body)});
        if (!match({TokenType::COMMA})) break;
    }
    consume(TokenType::RIGHT_BRACE, "Expect '}' after match arms.");
    return std::make_unique<MatchStmt>(MatchStmt{std::move(arms)});
}

ExprPtr Parser::parse_expression() {
    return parse_assignment();
}

ExprPtr Parser::parse_assignment() {
    ExprPtr expr = parse_or();

    if (match({TokenType::EQUAL})) {
        Token equals = previous();
        ExprPtr value = parse_assignment();

        if (auto* var = dynamic_cast<VariableExpr*>(expr.get())) {
            return std::make_unique<AssignExpr>(AssignExpr{var->name, std::move(value)});
        }
        throw std::runtime_error("Invalid assignment target.");
    }

    return expr;
}

ExprPtr Parser::parse_or() {
    ExprPtr expr = parse_and();
    while (match({TokenType::PIPE_PIPE})) {
        Token op = previous();
        ExprPtr right = parse_and();
        expr = std::make_unique<BinaryExpr>(BinaryExpr{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_and() {
    ExprPtr expr = parse_equality();
    while (match({TokenType::AMP_AMP})) {
        Token op = previous();
        ExprPtr right = parse_equality();
        expr = std::make_unique<BinaryExpr>(BinaryExpr{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_equality() {
    ExprPtr expr = parse_comparison();
    while (match({TokenType::EQUAL_EQUAL, TokenType::BANG_EQUAL})) {
        Token op = previous();
        ExprPtr right = parse_comparison();
        expr = std::make_unique<BinaryExpr>(BinaryExpr{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_comparison() {
    ExprPtr expr = parse_term();
    while (match({TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL})) {
        Token op = previous();
        ExprPtr right = parse_term();
        expr = std::make_unique<BinaryExpr>(BinaryExpr{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_term() {
    ExprPtr expr = parse_factor();
    while (match({TokenType::MINUS, TokenType::PLUS})) {
        Token op = previous();
        ExprPtr right = parse_factor();
        expr = std::make_unique<BinaryExpr>(BinaryExpr{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_factor() {
    ExprPtr expr = parse_unary();
    while (match({TokenType::SLASH, TokenType::STAR, TokenType::PERCENT})) {
        Token op = previous();
        ExprPtr right = parse_unary();
        expr = std::make_unique<BinaryExpr>(BinaryExpr{std::move(expr), op, std::move(right)});
    }
    return expr;
}

ExprPtr Parser::parse_unary() {
    if (match({TokenType::BANG, TokenType::MINUS})) {
        Token op = previous();
        ExprPtr right = parse_unary();
        return std::make_unique<UnaryExpr>(UnaryExpr{op, std::move(right)});
    }
    return parse_call();
}

ExprPtr Parser::parse_call() {
    ExprPtr expr = parse_primary();

    while (true) {
        if (match({TokenType::LEFT_PAREN})) {
            std::vector<ExprPtr> arguments;
            if (!check(TokenType::RIGHT_PAREN)) {
                do {
                    arguments.push_back(parse_expression());
                } while (match({TokenType::COMMA}));
            }
            consume(TokenType::RIGHT_PAREN, "Expect ')' after arguments.");
            Token paren = previous();
            expr = std::make_unique<CallExpr>(CallExpr{std::move(expr), paren, std::move(arguments)});
        } else {
            break;
        }
    }

    return expr;
}

ExprPtr Parser::parse_primary() {
    if (match({TokenType::FALSE})) return std::make_unique<LiteralExpr>(LiteralExpr{false});
    if (match({TokenType::TRUE})) return std::make_unique<LiteralExpr>(LiteralExpr{true});
    if (match({TokenType::NUMBER})) {
        return std::make_unique<LiteralExpr>(LiteralExpr{std::stoll(previous().lexeme)});
    }
    if (match({TokenType::STRING})) {
        return std::make_unique<LiteralExpr>(LiteralExpr{previous().lexeme});
    }

    if (match({TokenType::IDENTIFIER})) {
        return std::make_unique<VariableExpr>(VariableExpr{previous()});
    }

    if (match({TokenType::LEFT_PAREN})) {
        ExprPtr expr = parse_expression();
        consume(TokenType::RIGHT_PAREN, "Expect ')' after expression.");
        return std::make_unique<GroupingExpr>(GroupingExpr{std::move(expr)});
    }

    throw std::runtime_error("Expect expression.");
}

void Parser::synchronize() {
    advance();
    while (!is_at_end()) {
        if (previous().type == TokenType::SEMICOLON) return;
        switch (peek().type) {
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
