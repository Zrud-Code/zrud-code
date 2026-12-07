#pragma once

#include "zrud/lexer.h"
#include <memory>
#include <vector>
#include <string>
#include <variant>
#include <optional>

namespace zrud {

// ============ Forward declarations ============
struct Expr;
using ExprPtr = std::unique_ptr<Expr>;

struct Stmt;
using StmtPtr = std::unique_ptr<Stmt>;

// ============ Expressions (all derive from Expr) ============
struct Expr {
    virtual ~Expr() = default;
};

struct BinaryExpr : Expr {
    ExprPtr left;
    Token op;
    ExprPtr right;
};

struct UnaryExpr : Expr {
    Token op;
    ExprPtr right;
};

struct LiteralExpr : Expr {
    std::variant<int64_t, double, std::string, bool> value;
};

struct VariableExpr : Expr {
    Token name;
};

struct AssignExpr : Expr {
    Token name;
    ExprPtr value;
};

struct CallExpr : Expr {
    ExprPtr callee;
    Token paren;
    std::vector<ExprPtr> arguments;
};

struct GroupingExpr : Expr {
    ExprPtr expression;
};

// ============ Statements (all derive from Stmt) ============
struct Stmt {
    virtual ~Stmt() = default;
};

struct VarDeclStmt : Stmt {
    Token name;
    std::optional<Token> type_annotation;
    ExprPtr initializer;
    bool is_mutable;
};

struct PrintStmt : Stmt {
    ExprPtr value;
};

struct ExpressionStmt : Stmt {
    ExprPtr expression;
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

struct MatchArm {
    ExprPtr pattern;
    ExprPtr body;
};

struct MatchStmt : Stmt {
    ExprPtr expr;
    std::vector<MatchArm> arms;
};

// ============ Parser ============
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
