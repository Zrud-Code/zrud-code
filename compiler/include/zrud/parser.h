#pragma once

#include "zrud/lexer.h"
#include <memory>
#include <vector>
#include <string>
#include <variant>
#include <optional>

namespace zrud {

// ---------- Expressions ----------
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Binary;
struct Unary;
struct Literal;
struct Variable;
struct Assign;
struct Call;
struct Grouping;
struct Match;
struct MatchArm;

struct Expr {
    virtual ~Expr() = default;
};

struct Binary : Expr {
    ExprPtr left;
    Token op;
    ExprPtr right;
};

struct Unary : Expr {
    Token op;
    ExprPtr operand;
};

struct Literal : Expr {
    std::variant<std::monostate, int64_t, double, std::string, bool> value;
};

struct Variable : Expr {
    Token name;
};

struct Assign : Expr {
    Token name;
    ExprPtr value;
};

struct Call : Expr {
    ExprPtr callee;
    Token paren;
    std::vector<ExprPtr> arguments;
};

struct Grouping : Expr {
    ExprPtr expression;
};

struct MatchArm : Expr {
    ExprPtr pattern;
    ExprPtr body;
};

struct Match : Expr {
    ExprPtr subject;
    std::vector<MatchArm> arms;
};

// ---------- Statements ----------
struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

struct ExpressionStmt;
struct PrintStmt;
struct VarDecl;
struct FunctionStmt;
struct BlockStmt;
struct IfStmt;
struct WhileStmt;
struct ReturnStmt;

struct Stmt {
    virtual ~Stmt() = default;
};

struct ExpressionStmt : Stmt {
    ExprPtr expression;
};

struct PrintStmt : Stmt {
    ExprPtr expression;
};

struct VarDecl : Stmt {
    Token name;
    std::optional<Token> type_annotation;
    ExprPtr initializer;
    bool is_mutable;
};

struct FunctionStmt : Stmt {
    Token name;
    std::vector<Token> parameters;
    std::vector<Token> parameter_types;
    std::optional<Token> return_type;
    bool is_async;
    std::vector<StmtPtr> body;
};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr then_branch;
    std::optional<StmtPtr> else_branch;
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
};

struct ReturnStmt : Stmt {
    std::optional<ExprPtr> value;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    std::vector<StmtPtr> parse();

private:
    std::vector<Token> tokens_;
    size_t current_ = 0;

    bool is_at_end() const;
    Token peek() const;
    Token previous() const;
    bool check(TokenType type) const;
    bool match(std::initializer_list<TokenType> types);
    Token advance();
    Token consume(TokenType type, const std::string& message);
    bool check_keyword(TokenType type) const;

    // Grammar
    std::vector<StmtPtr> parse_statements();
    StmtPtr parse_statement();
    StmtPtr parse_declaration();
    StmtPtr parse_var_decl();
    StmtPtr parse_function();
    StmtPtr parse_print_stmt();
    StmtPtr parse_expr_stmt();
    StmtPtr parse_if_stmt();
    StmtPtr parse_while_stmt();
    StmtPtr parse_return_stmt();
    StmtPtr parse_block();

    ExprPtr parse_expression();
    ExprPtr parse_assignment();
    ExprPtr parse_match();
    ExprPtr parse_or();
    ExprPtr parse_and();
    ExprPtr parse_equality();
    ExprPtr parse_comparison();
    ExprPtr parse_term();
    ExprPtr parse_factor();
    ExprPtr parse_unary();
    ExprPtr parse_call();
    ExprPtr parse_primary();

    void synchronize();
};

} // namespace zrud
