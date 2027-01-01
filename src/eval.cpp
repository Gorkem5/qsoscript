#include "eval.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "callsign.hpp"

namespace qs {

bool parseNumber(const std::string& s, double& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    double d = std::strtod(s.c_str(), &end);
    if (end != s.c_str() + s.size()) return false;
    out = d;
    return true;
}

static std::string typeName(const Value& v) {
    switch (v.type) {
        case Value::Num: return "number";
        case Value::Str: return "string";
        case Value::Bool: return "bool";
        case Value::List: return "list";
    }
    return "?";
}

static double needNum(const Value& v, int line, const char* what) {
    if (v.type == Value::Num) return v.num;
    if (v.type == Value::Bool) return v.b ? 1 : 0;
    if (v.type == Value::Str) {
        double d;
        if (parseNumber(v.str, d)) return d;
    }
    throw Error(std::string(what) + " needs a number, got " + typeName(v) + " '" + v.toString() + "'", line);
}

static bool valuesEqual(const Value& a, const Value& b) {
    if (a.type == b.type) {
        switch (a.type) {
            case Value::Num: return a.num == b.num;
            case Value::Str: return a.str == b.str;
            case Value::Bool: return a.b == b.b;
            case Value::List:
                if (a.list.size() != b.list.size()) return false;
                for (size_t i = 0; i < a.list.size(); ++i)
                    if (!valuesEqual(a.list[i], b.list[i])) return false;
                return true;
        }
    }
    // number vs numeric string ("599" == 599) is allowed, exchange fields come in as text
    if (a.type == Value::Num && b.type == Value::Str) {
        double d;
        return parseNumber(b.str, d) && d == a.num;
    }
    if (a.type == Value::Str && b.type == Value::Num) return valuesEqual(b, a);
    return false;
}

static int compareValues(const Value& a, const Value& b, int line) {
    if (a.type == Value::Str && b.type == Value::Str) {
        return a.str < b.str ? -1 : (a.str > b.str ? 1 : 0);
    }
    double x = needNum(a, line, "ordering comparison");
    double y = needNum(b, line, "ordering comparison");
    return x < y ? -1 : (x > y ? 1 : 0);
}

static std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

static std::string upper(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

static const char* kFunctions[] = {"upper", "lower", "len", "int", "abs", "min", "max", "substr",
                                   "startswith", "str", "round", "prefix", "dxcc", "continent", "choose"};

bool isBuiltinFunction(const std::string& name) {
    for (const char* f : kFunctions)
        if (name == f) return true;
    return false;
}

static Value callFunction(const std::string& name, const std::vector<Value>& a, int line) {
    auto argc = [&](size_t lo, size_t hi) {
        if (a.size() < lo || a.size() > hi)
            throw Error(name + "() takes " + std::to_string(lo) + (lo == hi ? "" : "-" + std::to_string(hi)) +
                            " argument(s), got " + std::to_string(a.size()),
                        line);
    };
    if (name == "upper") {
        argc(1, 1);
        return Value::string(upper(a[0].toString()));
    }
    if (name == "lower") {
        argc(1, 1);
        return Value::string(lower(a[0].toString()));
    }
    if (name == "len") {
        argc(1, 1);
        if (a[0].type == Value::List) return Value::number(static_cast<double>(a[0].list.size()));
        return Value::number(static_cast<double>(a[0].toString().size()));
    }
    if (name == "int") {
        argc(1, 1);
        double d;
        if (a[0].type == Value::Str) return Value::number(parseNumber(a[0].str, d) ? std::trunc(d) : 0);
        return Value::number(std::trunc(needNum(a[0], line, "int()")));
    }
    if (name == "abs") {
        argc(1, 1);
        return Value::number(std::fabs(needNum(a[0], line, "abs()")));
    }
    if (name == "round") {
        argc(1, 1);
        return Value::number(std::round(needNum(a[0], line, "round()")));
    }
    if (name == "min" || name == "max") {
        argc(1, 16);
        double best = needNum(a[0], line, name.c_str());
        for (size_t i = 1; i < a.size(); ++i) {
            double d = needNum(a[i], line, name.c_str());
            best = name == "min" ? std::min(best, d) : std::max(best, d);
        }
        return Value::number(best);
    }
    if (name == "substr") {
        argc(2, 3);
        std::string s = a[0].toString();
        long start = static_cast<long>(needNum(a[1], line, "substr()"));
        if (start < 0) start = std::max<long>(0, static_cast<long>(s.size()) + start);
        if (static_cast<size_t>(start) >= s.size()) return Value::string("");
        if (a.size() == 3) {
            long n = static_cast<long>(needNum(a[2], line, "substr()"));
            if (n < 0) n = 0;
            return Value::string(s.substr(static_cast<size_t>(start), static_cast<size_t>(n)));
        }
        return Value::string(s.substr(static_cast<size_t>(start)));
    }
    if (name == "startswith") {
        argc(2, 2);
        std::string s = a[0].toString(), p = a[1].toString();
        return Value::boolean(s.compare(0, p.size(), p) == 0);
    }
    if (name == "str") {
        argc(1, 1);
        return Value::string(a[0].toString());
    }
    if (name == "prefix") {
        argc(1, 1);
        return Value::string(callPrefix(upper(a[0].toString())));
    }
    if (name == "dxcc") {
        argc(1, 1);
        return Value::string(lookupCall(upper(a[0].toString())).dxcc);
    }
    if (name == "continent") {
        argc(1, 1);
        return Value::string(lookupCall(upper(a[0].toString())).continent);
    }
    if (name == "choose") {
        // choose(cond, a, b): no lazy evaluation, both sides are computed
        argc(3, 3);
        return a[0].truthy() ? a[1] : a[2];
    }
    throw Error("unknown function '" + name + "'", line);
}

Value evalExpr(const Expr& e, const Env& env) {
    switch (e.kind) {
        case Expr::Literal: return e.lit;
        case Expr::Var: {
            const Value* v = env.find(e.name);
            if (!v) throw Error("unknown variable '" + e.name + "'", e.line);
            return *v;
        }
        case Expr::ListLit: {
            std::vector<Value> items;
            for (auto& a : e.args) items.push_back(evalExpr(*a, env));
            return Value::makeList(std::move(items));
        }
        case Expr::Call: {
            std::vector<Value> args;
            for (auto& a : e.args) args.push_back(evalExpr(*a, env));
            return callFunction(e.name, args, e.line);
        }
        case Expr::Unary: {
            Value v = evalExpr(*e.args[0], env);
            if (e.name == "not") return Value::boolean(!v.truthy());
            return Value::number(-needNum(v, e.line, "unary minus"));
        }
        case Expr::Binary: break;
    }

    const std::string& op = e.name;
    if (op == "and") {
        if (!evalExpr(*e.args[0], env).truthy()) return Value::boolean(false);
        return Value::boolean(evalExpr(*e.args[1], env).truthy());
    }
    if (op == "or") {
        if (evalExpr(*e.args[0], env).truthy()) return Value::boolean(true);
        return Value::boolean(evalExpr(*e.args[1], env).truthy());
    }

    Value a = evalExpr(*e.args[0], env);
    Value b = evalExpr(*e.args[1], env);

    if (op == "==") return Value::boolean(valuesEqual(a, b));
    if (op == "!=") return Value::boolean(!valuesEqual(a, b));
    if (op == "<") return Value::boolean(compareValues(a, b, e.line) < 0);
    if (op == "<=") return Value::boolean(compareValues(a, b, e.line) <= 0);
    if (op == ">") return Value::boolean(compareValues(a, b, e.line) > 0);
    if (op == ">=") return Value::boolean(compareValues(a, b, e.line) >= 0);
    if (op == "in" || op == "not in") {
        bool found = false;
        if (b.type == Value::List) {
            for (auto& item : b.list)
                if (valuesEqual(a, item)) found = true;
        } else if (b.type == Value::Str) {
            found = b.str.find(a.toString()) != std::string::npos;
        } else {
            throw Error("right side of 'in' must be a list or a string", e.line);
        }
        return Value::boolean(op == "in" ? found : !found);
    }
    if (op == "+" && a.type == Value::Str && b.type == Value::Str) return Value::string(a.str + b.str);
    double x = needNum(a, e.line, op.c_str());
    double y = needNum(b, e.line, op.c_str());
    if (op == "+") return Value::number(x + y);
    if (op == "-") return Value::number(x - y);
    if (op == "*") return Value::number(x * y);
    if (op == "/" || op == "%") {
        if (y == 0) throw Error("division by zero", e.line);
        return Value::number(op == "/" ? x / y : std::fmod(x, y));
    }
    throw Error("bad operator " + op, e.line);
}

}  // namespace qs
