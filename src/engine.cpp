#include "engine.hpp"

#include <map>
#include <set>

#include "callsign.hpp"

namespace qs {

namespace {

struct RejectSignal {
    std::string message;
};

struct Ctx {
    Env& env;
    std::set<std::string> locals;
    std::vector<std::string>* trace;
};

void note(Ctx& c, int line, const std::string& text) {
    if (c.trace) c.trace->push_back("line " + std::to_string(line) + ": " + text);
}

void execBlock(const std::vector<StmtPtr>& stmts, Ctx& c);

void execStmt(const Stmt& s, Ctx& c) {
    switch (s.kind) {
        case Stmt::Let: {
            Value v = evalExpr(*s.expr, c.env);
            c.env.set(s.name, v);
            c.locals.insert(s.name);
            note(c, s.line, "let " + s.name + " = " + v.toString());
            break;
        }
        case Stmt::Assign: {
            if (!c.locals.count(s.name))
                throw Error("assignment to '" + s.name + "', which is not a let variable (or points)", s.line);
            Value rhs = evalExpr(*s.expr, c.env);
            Value result = rhs;
            if (s.op != "=") {
                Value cur = *c.env.find(s.name);
                // reuse the evaluator for the arithmetic by building a tiny expression
                Expr bin;
                bin.kind = Expr::Binary;
                bin.line = s.line;
                bin.name = s.op.substr(0, 1);
                auto l = std::make_shared<Expr>();
                l->kind = Expr::Literal;
                l->lit = cur;
                auto r = std::make_shared<Expr>();
                r->kind = Expr::Literal;
                r->lit = rhs;
                bin.args = {l, r};
                result = evalExpr(bin, c.env);
            }
            c.env.set(s.name, result);
            note(c, s.line, s.name + " " + s.op + " " + rhs.toString() + "  ->  " + result.toString());
            break;
        }
        case Stmt::If: {
            bool cond = evalExpr(*s.expr, c.env).truthy();
            note(c, s.line, std::string("if ") + (cond ? "true" : "false"));
            execBlock(cond ? s.body : s.elseBody, c);
            break;
        }
        case Stmt::Reject: {
            bool fire = !s.expr || evalExpr(*s.expr, c.env).truthy();
            note(c, s.line, std::string("reject \"") + s.message + "\" " + (fire ? "fires" : "does not fire"));
            if (fire) throw RejectSignal{s.message};
            break;
        }
    }
}

void execBlock(const std::vector<StmtPtr>& stmts, Ctx& c) {
    for (auto& s : stmts) execStmt(*s, c);
}

std::string dupeKey(const Program& prog, const Env& env, int line) {
    static const std::vector<std::string> dflt = {"call", "band"};
    const auto& fields = prog.dupeFields.empty() ? dflt : prog.dupeFields;
    std::string key;
    for (auto& f : fields) {
        const Value* v = env.find(f);
        if (!v) throw Error("dupe field '" + f + "' is not a known variable", line);
        key += v->toString();
        key += '\x1f';
    }
    return key;
}

}  // namespace

Env constEnv(const Program& prog) {
    Env env;
    for (auto& c : prog.consts) env.set(c.name, evalExpr(*c.expr, env));
    return env;
}

Env qsoEnv(const Program& prog, const CabrilloLog& log, const Qso& q, const Env& consts, long long firstStamp) {
    Env env = consts;
    env.set("callsign", Value::string(log.callsign));
    env.set("call", Value::string(q.call));
    env.set("mycall", Value::string(q.mycall));
    env.set("band", Value::string(q.band));
    env.set("mode", Value::string(q.mode));
    env.set("freq", Value::number(q.freq));
    env.set("date", Value::string(q.date));
    env.set("time", Value::number(q.time));
    env.set("hour", Value::number(q.time / 100));
    env.set("minute", Value::number(static_cast<double>(q.stamp - firstStamp)));
    env.set("qso_no", Value::number(q.number));
    CallInfo them = lookupCall(q.call);
    CallInfo me = lookupCall(q.mycall);
    env.set("prefix", Value::string(callPrefix(q.call)));
    env.set("dxcc", Value::string(them.dxcc));
    env.set("continent", Value::string(them.continent));
    env.set("mydxcc", Value::string(me.dxcc));
    env.set("mycontinent", Value::string(me.continent));
    for (size_t i = 0; i < prog.exchange.size(); ++i) {
        env.set("sent_" + prog.exchange[i], Value::string(q.sent[i]));
        env.set("rcvd_" + prog.exchange[i], Value::string(q.rcvd[i]));
    }
    return env;
}

Result runContest(const Program& prog, const CabrilloLog& log, const RunOptions& opt) {
    Result res;
    res.contest = prog.contest;
    res.callsign = log.callsign;

    Env consts = constEnv(prog);

    long long firstStamp = 0;
    bool haveFirst = false;
    for (auto& q : log.qsos) {
        if (!q.malformed && (!haveFirst || q.stamp < firstStamp)) {
            firstStamp = q.stamp;
            haveFirst = true;
        }
    }

    std::map<std::string, int> seenDupes;  // key -> number of the QSO that counted
    std::set<std::string> seenMults;
    std::set<std::string> bands, modes;
    for (auto& m : prog.multipliers) res.multCounts.push_back({m.name, 0});

    for (auto& q : log.qsos) {
        QsoResult r;
        r.qso = &q;
        if (q.malformed) {
            r.status = QsoResult::Malformed;
            r.reason = q.problem;
            ++res.malformed;
            res.qsos.push_back(r);
            continue;
        }

        Env env = qsoEnv(prog, log, q, consts, firstStamp);
        bool tracing = opt.trace && (opt.onlyQso == 0 || opt.onlyQso == q.number);
        std::vector<std::string>* trace = tracing ? &r.trace : nullptr;
        if (tracing)
            for (auto& kv : env.vars) r.vars.push_back({kv.first, kv.second.toString()});

        // FIXME: dupes use the call exactly as logged, so K1ABC and K1ABC/P count as different
        // stations. Most contests want that, some don't, maybe a rules option later.
        std::string key = dupeKey(prog, env, q.fileLine);
        auto earlier = seenDupes.find(key);
        if (earlier != seenDupes.end()) {
            r.status = QsoResult::Dupe;
            r.reason = "already worked (" + q.call + " on " + q.band + ")";
            ++res.dupes;
            if (trace) trace->push_back("dupe of QSO #" + std::to_string(earlier->second));
            res.qsos.push_back(r);
            continue;
        }

        double pts = 1;
        if (prog.hasPoints) {
            env.set("points", Value::number(0));
            Ctx ctx{env, {"points"}, trace};
            try {
                execBlock(prog.points, ctx);
                const Value* pv = ctx.env.find("points");
                pts = pv->type == Value::Num ? pv->num : 0;
            } catch (const RejectSignal& rj) {
                r.status = QsoResult::Rejected;
                r.reason = rj.message;
                ++res.rejected;
                res.qsos.push_back(r);
                continue;
            } catch (const Error& e) {
                // add which QSO blew up, runtime errors are usually data problems
                throw Error("QSO #" + std::to_string(q.number) + " (log line " + std::to_string(q.fileLine) +
                                "): " + e.what(),
                            e.line);
            }
        } else if (trace) {
            trace->push_back("no points block, 1 point per QSO");
        }

        // only QSOs that count can make a later one a dupe
        seenDupes[key] = q.number;
        r.points = pts;
        ++res.valid;
        res.qsoPoints += pts;
        bands.insert(q.band);
        modes.insert(q.mode);
        BandStats& bs = res.perBand[q.band];
        bs.qsos++;
        bs.points += pts;

        for (size_t mi = 0; mi < prog.multipliers.size(); ++mi) {
            const Multiplier& m = prog.multipliers[mi];
            Value v;
            try {
                v = evalExpr(*m.expr, env);
            } catch (const Error& e) {
                throw Error("QSO #" + std::to_string(q.number) + ", multiplier " + m.name + ": " + e.what(), e.line);
            }
            std::string val = v.toString();
            if (val.empty() || (v.type == Value::Bool && !v.b)) continue;
            std::string mk = m.name + "|";
            if (m.scope == "band") mk += q.band + "|";
            if (m.scope == "mode") mk += q.mode + "|";
            mk += val;
            if (seenMults.insert(mk).second) {
                res.multCounts[mi].second++;
                ++res.mults;
                bs.mults++;
                r.newMults.push_back(m.name + "=" + val);
                if (trace)
                    trace->push_back("line " + std::to_string(m.line) + ": new multiplier " + m.name + "=" + val +
                                     " (" + m.scope + ")");
            }
        }
        res.qsos.push_back(r);
    }

    // log-level numbers
    Env agg = consts;
    agg.set("callsign", Value::string(log.callsign));
    agg.set("qso_points", Value::number(res.qsoPoints));
    agg.set("qsos", Value::number(res.valid));
    agg.set("dupes", Value::number(res.dupes));
    agg.set("rejected", Value::number(res.rejected));
    agg.set("malformed", Value::number(res.malformed));
    agg.set("mults", Value::number(res.mults));
    agg.set("bands", Value::number(static_cast<double>(bands.size())));
    agg.set("modes", Value::number(static_cast<double>(modes.size())));
    for (auto& mc : res.multCounts) agg.set("mult_" + mc.first, Value::number(mc.second));
    agg.set("bonus_points", Value::number(0));

    for (auto& b : prog.bonuses) {
        if (b.cond && !evalExpr(*b.cond, agg).truthy()) continue;
        Value av = evalExpr(*b.amount, agg);
        if (av.type != Value::Num)
            throw Error("bonus \"" + b.name + "\" must be a number, got '" + av.toString() + "'", b.line);
        double amt = av.num;
        res.bonuses.push_back({b.name, amt});
        res.bonusPoints += amt;
    }
    agg.set("bonus_points", Value::number(res.bonusPoints));

    if (prog.total) {
        Value t = evalExpr(*prog.total, agg);
        if (t.type != Value::Num) throw Error("total must be a number, got '" + t.toString() + "'", prog.total->line);
        res.total = t.num;
    } else if (prog.multipliers.empty()) {
        res.total = res.qsoPoints + res.bonusPoints;
    } else {
        res.total = res.qsoPoints * res.mults + res.bonusPoints;
    }
    return res;
}

}  // namespace qs
