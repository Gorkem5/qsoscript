#pragma once

#include <map>
#include <string>

#include "ast.hpp"

namespace qs {

struct Env {
    std::map<std::string, Value> vars;

    const Value* find(const std::string& name) const {
        auto it = vars.find(name);
        return it == vars.end() ? nullptr : &it->second;
    }
    void set(const std::string& name, Value v) { vars[name] = std::move(v); }
};

Value evalExpr(const Expr& e, const Env& env);

// names of the builtin functions, used by the static checker later
bool isBuiltinFunction(const std::string& name);

// string -> number if the whole string is a number
bool parseNumber(const std::string& s, double& out);

}  // namespace qs
