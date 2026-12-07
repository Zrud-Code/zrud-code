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
    BinaryExpr(ExprPtr l, Token o, ExprPtr r) : left(std::move(l)), op(o), right(std::move(r)) {}
};

struct UnaryExpr : Expr {
    Token op;
    ExprPtr right;
    UnaryExpr(Token o, ExprPtr r) : op(o), right(std::move(r)) {}
};

struct LiteralExpr : Expr {
    std::variant<int64_t, double, std::string, bool> value;
    LiteralExpr(std::variant<int64_t, double, std::string, bool> v) : value(std::move(v)) {}
};

struct VariableExpr : Expr {
    Token name;
    VariableExpr(Token n) : name(std::move(n)) {}
};

struct AssignExpr : Expr {
    Token name;
    ExprPtr value;
    AssignExpr(Token n, ExprPtr v) : name(std::move(n)), value(std::move(v)) {}
};

struct CallExpr : Expr {
    ExprPtr callee;
    Token paren;
    std::vector<ExprPtr> arguments;
    CallExpr(ExprPtr c, Token p, std::vector<ExprPtr> a) : callee(std::move(c)), paren(p), arguments(std::move(a)) {}
};

struct GroupingExpr : Expr {
    ExprPtr expression;
    GroupingExpr(ExprPtr e) : expression(std::move(e)) {}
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
    VarDeclStmt(Token n, std::optional<Token> t, ExprPtr i, bool m)
        : name(std::move(n)), type_annotation(std::move(t)), initializer(std::move(i)), is_mutable(m) {}
};

struct PrintStmt : Stmt {
    ExprPtr value;
    PrintStmt(ExprPtr v) : value(std::move(v)) {}
};

struct ExpressionStmt : Stmt {
    ExprPtr expression;
    ExpressionStmt(ExprPtr e) : expression(std::move(e)) {}
};

struct FunctionStmt : Stmt {
    Token name;
    std::vector<Token> parameters;
    std::vector<Token> parameter_types;
    std::optional<Token> return_type;
    bool is_async;
    std::vector<StmtPtr> body;
    FunctionStmt(Token n, std::vector<Token> p, std::vector<Token> pt, std::optional<Token> rt, bool async, std::vector<StmtPtr> b)
        : name(std::move(n)), parameters(std::move(p)), parameter_types(std::move(pt)),
          return_type(std::move(rt)), is_async(async), body(std::move(b)) {}
};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    BlockStmt(std::vector<StmtPtr> s) : statements(std::move(s)) {}
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr then_branch;
    std::optional<StmtPtr> else_branch;
    IfStmt(ExprPtr c, StmtPtr t, std::optional<StmtPtr> e)
        : condition(std::move(c)), then_branch(std::move(t)), else_branch(std::move(e)) {}
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    WhileStmt(ExprPtr c, StmtPtr b) : condition(std::move(c)), body(std::move(b)) {}
};

struct ReturnStmt : Stmt {
    std::optional<ExprPtr> value;
    ReturnStmt(std::optional<ExprPtr> v) : value(std::move(v)) {}
};

struct MatchArm {
    ExprPtr pattern;
    ExprPtr body;
    MatchArm(ExprPtr p, ExprPtr b) : pattern(std::move(p)), body(std::move(b)) {}
};

struct MatchStmt : Stmt {
    ExprPtr expr;
    std::vector<MatchArm> arms;
    MatchStmt(ExprPtr e, std::vector<MatchArm> a) : expr(std::move(e)), arms(std::move(a)) {}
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
