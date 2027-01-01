#pragma once

#include <string>
#include <vector>

#include "ast.hpp"
#include "lexer.hpp"
#include "program.hpp"

namespace qs {

class Parser {
public:
    explicit Parser(std::vector<Token> toks) : toks_(std::move(toks)) {}

    ExprPtr expression();
    Program program();
    bool atEnd() const { return peek().kind == Tok::End; }
    // skip newline tokens, used between statements
    void endOfStatement() {
        while (peek().kind == Tok::Newline) next();
    }
    [[noreturn]] void failHere(const std::string& msg) const { fail(msg); }

private:
    const Token& peek(size_t ahead = 0) const;
    const Token& next();
    bool isOp(const char* op, size_t ahead = 0) const;
    bool isWord(const char* w, size_t ahead = 0) const;
    bool matchOp(const char* op);
    bool matchWord(const char* w);
    void expectOp(const char* op);
    [[noreturn]] void fail(const std::string& msg) const;

    ExprPtr orExpr();
    ExprPtr andExpr();
    ExprPtr notExpr();
    ExprPtr comparison();
    ExprPtr additive();
    ExprPtr term();
    ExprPtr unary();
    ExprPtr primary();

    std::string expectIdent(const char* what);
    void endOfLine();
    std::vector<StmtPtr> block();
    StmtPtr statement();
    StmtPtr ifStatement();

    ExprPtr mk(Expr::Kind k, const std::string& name = "") const;

    std::vector<Token> toks_;
    size_t pos_ = 0;
};

// convenience for tests and small tools: parse a whole string as one expression
ExprPtr parseExpression(const std::string& src);

}  // namespace qs
