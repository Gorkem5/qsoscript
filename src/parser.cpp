#include "parser.hpp"

namespace qs {

const Token& Parser::peek(size_t ahead) const {
    size_t i = pos_ + ahead;
    if (i >= toks_.size()) return toks_.back();
    return toks_[i];
}

const Token& Parser::next() {
    const Token& t = peek();
    if (pos_ < toks_.size() - 1) ++pos_;
    return t;
}

bool Parser::isOp(const char* op, size_t ahead) const {
    const Token& t = peek(ahead);
    return t.kind == Tok::Op && t.text == op;
}

bool Parser::isWord(const char* w, size_t ahead) const {
    const Token& t = peek(ahead);
    return t.kind == Tok::Ident && t.text == w;
}

bool Parser::matchOp(const char* op) {
    if (isOp(op)) {
        next();
        return true;
    }
    return false;
}

bool Parser::matchWord(const char* w) {
    if (isWord(w)) {
        next();
        return true;
    }
    return false;
}

void Parser::expectOp(const char* op) {
    if (!matchOp(op)) fail(std::string("expected '") + op + "'");
}

void Parser::fail(const std::string& msg) const {
    const Token& t = peek();
    std::string got = t.kind == Tok::End ? "end of input" : t.kind == Tok::Newline ? "end of line" : "'" + t.text + "'";
    throw Error(msg + ", got " + got, t.line);
}

ExprPtr Parser::mk(Expr::Kind k, const std::string& name) const {
    auto e = std::make_shared<Expr>();
    e->kind = k;
    e->name = name;
    e->line = peek().line;
    return e;
}

ExprPtr Parser::expression() { return orExpr(); }

ExprPtr Parser::orExpr() {
    ExprPtr left = andExpr();
    while (isWord("or")) {
        auto e = mk(Expr::Binary, "or");
        next();
        e->args = {left, andExpr()};
        left = e;
    }
    return left;
}

ExprPtr Parser::andExpr() {
    ExprPtr left = notExpr();
    while (isWord("and")) {
        auto e = mk(Expr::Binary, "and");
        next();
        e->args = {left, notExpr()};
        left = e;
    }
    return left;
}

ExprPtr Parser::notExpr() {
    if (isWord("not") && !isWord("in", 1)) {
        auto e = mk(Expr::Unary, "not");
        next();
        e->args = {notExpr()};
        return e;
    }
    return comparison();
}

ExprPtr Parser::comparison() {
    ExprPtr left = additive();
    static const char* ops[] = {"==", "!=", "<=", ">=", "<", ">"};
    for (const char* op : ops) {
        if (isOp(op)) {
            auto e = mk(Expr::Binary, op);
            next();
            e->args = {left, additive()};
            return e;
        }
    }
    if (isWord("in")) {
        auto e = mk(Expr::Binary, "in");
        next();
        e->args = {left, additive()};
        return e;
    }
    if (isWord("not") && isWord("in", 1)) {
        auto e = mk(Expr::Binary, "not in");
        next();
        next();
        e->args = {left, additive()};
        return e;
    }
    return left;
}

ExprPtr Parser::additive() {
    ExprPtr left = term();
    while (isOp("+") || isOp("-")) {
        auto e = mk(Expr::Binary, peek().text);
        next();
        e->args = {left, term()};
        left = e;
    }
    return left;
}

ExprPtr Parser::term() {
    ExprPtr left = unary();
    while (isOp("*") || isOp("/") || isOp("%")) {
        auto e = mk(Expr::Binary, peek().text);
        next();
        e->args = {left, unary()};
        left = e;
    }
    return left;
}

ExprPtr Parser::unary() {
    if (isOp("-")) {
        auto e = mk(Expr::Unary, "-");
        next();
        e->args = {unary()};
        return e;
    }
    return primary();
}

ExprPtr Parser::primary() {
    const Token& t = peek();
    if (t.kind == Tok::Number) {
        auto e = mk(Expr::Literal);
        e->lit = Value::number(t.num);
        next();
        return e;
    }
    if (t.kind == Tok::String) {
        auto e = mk(Expr::Literal);
        e->lit = Value::string(t.text);
        next();
        return e;
    }
    if (t.kind == Tok::Ident) {
        if (t.text == "true" || t.text == "false") {
            auto e = mk(Expr::Literal);
            e->lit = Value::boolean(t.text == "true");
            next();
            return e;
        }
        std::string name = t.text;
        if (isOp("(", 1)) {
            auto e = mk(Expr::Call, name);
            next();
            next();
            if (!isOp(")")) {
                do {
                    e->args.push_back(expression());
                } while (matchOp(","));
            }
            expectOp(")");
            return e;
        }
        auto e = mk(Expr::Var, name);
        next();
        return e;
    }
    if (isOp("(")) {
        next();
        ExprPtr e = expression();
        expectOp(")");
        return e;
    }
    if (isOp("[")) {
        auto e = mk(Expr::ListLit);
        next();
        if (!isOp("]")) {
            do {
                e->args.push_back(expression());
            } while (matchOp(","));
        }
        expectOp("]");
        return e;
    }
    fail("expected an expression");
}

ExprPtr parseExpression(const std::string& src) {
    Parser p(tokenize(src));
    ExprPtr e = p.expression();
    if (!p.atEnd()) {
        // trailing newline token is fine, anything else is junk
        Parser q(tokenize(src));
        q.expression();
    }
    return e;
}

}  // namespace qs
