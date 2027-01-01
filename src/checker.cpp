#include "checker.hpp"

#include <algorithm>
#include <set>

#include "eval.hpp"

namespace qs {

namespace {

// keep in sync with qsoEnv() in engine.cpp
const char* kQsoVars[] = {"callsign", "call",   "mycall", "band",   "mode",        "freq",        "date",
                          "time",     "hour",   "minute", "qso_no", "prefix",      "dxcc",        "continent",
                          "mydxcc",   "mycontinent"};

// and the log-level ones from the end of runContest()
const char* kAggVars[] = {"callsign", "qso_points", "qsos",  "dupes", "rejected",
                          "malformed", "mults",      "bands", "modes", "bonus_points"};

size_t editDistance(const std::string& a, const std::string& b) {
    std::vector<size_t> prev(b.size() + 1), cur(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) prev[j] = j;
    for (size_t i = 1; i <= a.size(); ++i) {
        cur[0] = i;
        for (size_t j = 1; j <= b.size(); ++j) {
            size_t sub = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, sub});
        }
        std::swap(prev, cur);
    }
    return prev[b.size()];
}

struct Checker {
    const Program& prog;
    std::vector<Diagnostic> out;
    std::vector<std::set<std::string>> scopes;  // innermost last
    std::set<std::string> base;                 // names that are always visible in the current context
    bool sawPointsAssign = false;

    explicit Checker(const Program& p) : prog(p) {}

    void error(int line, const std::string& msg) { out.push_back({line, true, msg}); }
    void warn(int line, const std::string& msg) { out.push_back({line, false, msg}); }

    bool known(const std::string& n) const {
        if (base.count(n)) return true;
        for (auto& s : scopes)
            if (s.count(n)) return true;
        return false;
    }

    std::string suggest(const std::string& n) const {
        std::string best;
        size_t bestD = 3;
        auto consider = [&](const std::string& cand) {
            size_t d = editDistance(n, cand);
            if (d < bestD) {
                bestD = d;
                best = cand;
            }
        };
        for (auto& c : base) consider(c);
        for (auto& s : scopes)
            for (auto& c : s) consider(c);
        return best.empty() ? "" : " (did you mean '" + best + "'?)";
    }

    void expr(const Expr& e) {
        switch (e.kind) {
            case Expr::Literal: break;
            case Expr::Var:
                if (!known(e.name)) error(e.line, "unknown variable '" + e.name + "'" + suggest(e.name));
                break;
            case Expr::Call:
                if (!isBuiltinFunction(e.name)) error(e.line, "unknown function '" + e.name + "'");
                for (auto& a : e.args) expr(*a);
                break;
            default:
                for (auto& a : e.args) expr(*a);
        }
    }

    void block(const std::vector<StmtPtr>& stmts) {
        scopes.emplace_back();
        for (auto& s : stmts) stmt(*s);
        scopes.pop_back();
    }

    void stmt(const Stmt& s) {
        switch (s.kind) {
            case Stmt::Let:
                expr(*s.expr);
                scopes.back().insert(s.name);
                break;
            case Stmt::Assign:
                expr(*s.expr);
                if (s.name == "points") sawPointsAssign = true;
                if (!known(s.name) || (base.count(s.name) && s.name != "points"))
                    error(s.line, "cannot assign to '" + s.name + "', only 'points' and let variables" +
                                      suggest(s.name));
                break;
            case Stmt::If:
                expr(*s.expr);
                block(s.body);
                block(s.elseBody);
                break;
            case Stmt::Reject:
                if (s.expr) expr(*s.expr);
                break;
        }
    }

    void run() {
        std::set<std::string> consts;
        // consts first: each one only sees the ones before it
        base.clear();
        for (auto& c : prog.consts) {
            expr(*c.expr);
            base.insert(c.name);
            consts.insert(c.name);
        }

        std::set<std::string> qso = consts;
        for (const char* v : kQsoVars) qso.insert(v);
        for (auto& f : prog.exchange) {
            qso.insert("sent_" + f);
            qso.insert("rcvd_" + f);
        }

        base = qso;
        for (auto& f : prog.dupeFields)
            if (!base.count(f)) error(0, "dupe field '" + f + "' is not a known variable" + suggest(f));

        if (prog.hasPoints) {
            base.insert("points");
            scopes.clear();
            block(prog.points);
            base = qso;
            if (!sawPointsAssign) warn(0, "the points block never assigns 'points', every QSO will be worth 0");
        }

        std::set<std::string> seenMult;
        for (auto& m : prog.multipliers) {
            if (!seenMult.insert(m.name).second) error(m.line, "multiplier '" + m.name + "' declared twice");
            expr(*m.expr);
        }

        // bonus and total see the log-level numbers
        base = consts;
        for (const char* v : kAggVars) base.insert(v);
        for (auto& m : prog.multipliers) base.insert("mult_" + m.name);
        for (auto& b : prog.bonuses) {
            expr(*b.amount);
            if (b.cond) expr(*b.cond);
        }
        if (prog.total) expr(*prog.total);
        if (prog.multipliers.empty() && prog.total == nullptr && prog.bonuses.empty() && !prog.hasPoints)
            warn(0, "nothing to score: no points, multipliers or bonuses, the result is just the QSO count");
    }
};

}  // namespace

std::vector<Diagnostic> checkProgram(const Program& prog) {
    Checker c(prog);
    c.run();
    std::stable_sort(c.out.begin(), c.out.end(), [](const Diagnostic& a, const Diagnostic& b) { return a.line < b.line; });
    return c.out;
}

}  // namespace qs
