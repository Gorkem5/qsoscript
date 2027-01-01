#include "program.hpp"

#include "parser.hpp"

namespace qs {

std::string Parser::expectIdent(const char* what) {
    if (peek().kind != Tok::Ident) fail(std::string("expected ") + what);
    return next().text;
}

void Parser::endOfLine() {
    if (peek().kind == Tok::Newline) {
        next();
        return;
    }
    if (peek().kind == Tok::End) return;
    if (isOp("}")) return;  // one-liner blocks: { points = 1 }
    fail("expected end of line");
}

std::vector<StmtPtr> Parser::block() {
    expectOp("{");
    std::vector<StmtPtr> out;
    endOfStatement();
    while (!isOp("}")) {
        if (atEnd()) fail("missing '}'");
        out.push_back(statement());
        endOfStatement();
    }
    next();  // the }
    return out;
}

StmtPtr Parser::ifStatement() {
    auto s = std::make_shared<Stmt>();
    s->kind = Stmt::If;
    s->line = peek().line;
    next();  // if / elif
    s->expr = expression();
    s->body = block();
    if (isWord("elif")) {
        s->elseBody.push_back(ifStatement());
        return s;
    }
    if (matchWord("else")) {
        s->elseBody = block();
    }
    return s;
}

StmtPtr Parser::statement() {
    const Token& t = peek();
    if (t.kind != Tok::Ident) fail("expected a statement");

    if (t.text == "else" || t.text == "elif") {
        throw Error("'" + t.text + "' has to be on the same line as the closing '}'", t.line);
    }

    if (t.text == "if") {
        StmtPtr s = ifStatement();
        endOfLine();
        return s;
    }

    auto s = std::make_shared<Stmt>();
    s->line = t.line;

    if (t.text == "let") {
        next();
        s->kind = Stmt::Let;
        s->name = expectIdent("a variable name");
        expectOp("=");
        s->expr = expression();
    } else if (t.text == "reject") {
        next();
        s->kind = Stmt::Reject;
        if (peek().kind != Tok::String) fail("expected a reason in quotes after 'reject'");
        s->message = next().text;
        if (matchWord("when")) s->expr = expression();
    } else {
        s->kind = Stmt::Assign;
        s->name = next().text;
        static const char* ops[] = {"=", "+=", "-=", "*=", "/="};
        bool found = false;
        for (const char* op : ops) {
            if (isOp(op)) {
                s->op = op;
                next();
                found = true;
                break;
            }
        }
        if (!found) fail("expected an assignment (=, +=, ...)");
        s->expr = expression();
    }
    endOfLine();
    return s;
}

Program Parser::program() {
    Program prog;
    bool sawContest = false, sawExchange = false, sawDupe = false;
    endOfStatement();
    while (!atEnd()) {
        const Token& t = peek();
        if (t.kind != Tok::Ident) fail("expected a declaration");
        int line = t.line;
        std::string kw = t.text;

        if (kw == "contest") {
            next();
            if (sawContest) throw Error("contest declared twice", line);
            sawContest = true;
            if (peek().kind != Tok::String) fail("expected the contest name in quotes");
            prog.contest = next().text;
            endOfLine();
        } else if (kw == "exchange") {
            next();
            if (sawExchange) throw Error("exchange declared twice", line);
            sawExchange = true;
            do {
                int fline = peek().line;
                std::string f = expectIdent("an exchange field name");
                for (auto& old : prog.exchange)
                    if (old == f) throw Error("exchange field '" + f + "' listed twice", fline);
                prog.exchange.push_back(f);
            } while (matchOp(",") || peek().kind == Tok::Ident);
            endOfLine();
        } else if (kw == "dupe") {
            next();
            if (sawDupe) throw Error("dupe declared twice", line);
            sawDupe = true;
            do {
                prog.dupeFields.push_back(expectIdent("a field name"));
            } while (matchOp(",") || peek().kind == Tok::Ident);
            endOfLine();
        } else if (kw == "let") {
            next();
            Const c;
            c.line = line;
            c.name = expectIdent("a constant name");
            for (auto& old : prog.consts)
                if (old.name == c.name) throw Error("constant '" + c.name + "' defined twice", line);
            expectOp("=");
            c.expr = expression();
            prog.consts.push_back(c);
            endOfLine();
        } else if (kw == "points") {
            next();
            if (prog.hasPoints) throw Error("points block declared twice", line);
            prog.hasPoints = true;
            prog.points = block();
            endOfLine();
        } else if (kw == "multiplier") {
            next();
            Multiplier m;
            m.line = line;
            m.name = expectIdent("a multiplier name");
            if (matchWord("per")) {
                m.scope = expectIdent("band, mode or all");
                if (m.scope != "band" && m.scope != "mode" && m.scope != "all")
                    throw Error("multiplier scope must be band, mode or all, not '" + m.scope + "'", line);
            }
            expectOp("=");
            m.expr = expression();
            prog.multipliers.push_back(m);
            endOfLine();
        } else if (kw == "total") {
            next();
            if (prog.total) throw Error("total declared twice", line);
            prog.total = expression();
            endOfLine();
        } else if (kw == "bonus") {
            next();
            Bonus b;
            b.line = line;
            if (peek().kind != Tok::String) fail("expected the bonus name in quotes");
            b.name = next().text;
            expectOp("=");
            b.amount = expression();
            if (matchWord("when")) b.cond = expression();
            prog.bonuses.push_back(b);
            endOfLine();
        } else {
            throw Error("unknown declaration '" + kw + "'", line);
        }
        endOfStatement();
    }
    return prog;
}

Program parseProgram(const std::string& src) {
    Parser p(tokenize(src));
    return p.program();
}

}  // namespace qs
