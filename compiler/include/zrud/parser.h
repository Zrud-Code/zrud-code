#pragma once

#include "zrud/lexer.h"
#include <memory>
#include <vector>
#include <string>
#include <variant>
#include <optional>

namespace zrud {

// ---------- Statements ----------
struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

struct VarDecl {
    Token name;
    std::optional<Token> type_annotation;
    std::unique_ptr<Expr> initializer;
    bool is_mutable;
};

struct PrintStmt {
    std::unique_ptr<Expr> value;
};

struct ExpressionStmt {
    std::unique_ptr<Expr> expression;
};

struct FunctionStmt {
    Token name;
    std::vector<Token> parameters;
    std::vector<Token> parameter_types;
    std::optional<Token> return_type;
    bool is_async;
    std::vector<StmtPtr> body;
};

struct BlockStmt {
    std::vector<StmtPtr> statements;
};

struct IfStmt {
    std::unique_ptr<Expr> condition;
    StmtPtr then_branch;
    std::optional<StmtPtr> else_branch;
};

struct WhileStmt {
    std::unique_ptr<Expr> condition;
    StmtPtr body;
};

struct ReturnStmt {
    std::optional<std::unique_ptr<Expr>> value;
};

struct MatchArm {
    std::unique_ptr<Expr> pattern;
    std::unique_ptr<Expr> body;
};

struct Match {
    std::unique_ptr<Expr> expr;
    std::vector<MatchArm> arms;
};

struct Stmt {
    virtual ~Stmt() = default;
};

struct VarDeclStmt : Stmt {
    VarDecl decl;
};

struct PrintStmtStmt : Stmt {
    PrintStmt print;
};

struct ExpressionStmtStmt : Stmt {
    ExpressionStmt expr;
};

struct FunctionStmtStmt : Stmt {
    FunctionStmt fn;
};

struct BlockStmtStmt : Stmt {
    BlockStmt block;
};

struct IfStmtStmt : Stmt {
    IfStmt if_stmt;
};

struct WhileStmtStmt : Stmt {
    WhileStmt while_stmt;
};

struct ReturnStmtStmt : Stmt {
    ReturnStmt ret;
};

struct MatchStmtStmt : Stmt {
    Match match;
};

// ---------- Expressions ----------
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Binary {
    std::unique_ptr<Expr> left;
    Token op;
    std::unique_ptr<Expr> right;
};

struct Unary {
    Token op;
    std::unique_ptr<Expr> right;
};

struct Literal {
    std::variant<int64_t, double, std::string, bool> value;
};

struct Variable {
    Token name;
};

struct Assign {
    Token name;
    std::unique_ptr<Expr> value;
};

struct Call {
    std::unique_ptr<Expr> callee;
    Token paren;
    std::vector<std::unique_ptr<Expr>> arguments;
};

struct Grouping {
    std::unique_ptr<Expr> expression;
};

struct Expr {
    virtual ~Expr() = default;
};

struct BinaryExpr : Expr {
    Binary binary;
};

struct UnaryExpr : Expr {
    Unary unary;
};

struct LiteralExpr : Expr {
    Literal literal;
};

struct VariableExpr : Expr {
    Variable variable;
};

struct AssignExpr : Expr {
    Assign assign;
};

struct CallExpr : Expr {
    Call call;
};

struct GroupingExpr : Expr {
    Grouping grouping;
};

// ---------- Parser ----------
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

    // Declarations
    std::vector<StmtPtr> parse_statements();
    StmtPtr parse_declaration();
    StmtPtr parse_var_decl();
    StmtPtr parse_function();
    StmtPtr parse_print_stmt();
    StmtPtr parse_expr_stmt();

    // Statements
    StmtPtr parse_statement();
    StmtPtr parse_if_stmt();
    StmtPtr parse_while_stmt();
    StmtPtr parse_return_stmt();
    StmtPtr parse_block();

    // Expressions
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
