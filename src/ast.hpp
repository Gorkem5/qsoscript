#pragma once

#include <memory>
#include <string>
#include <vector>

#include "value.hpp"

namespace qs {

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

struct Expr {
    enum Kind { Literal, Var, Unary, Binary, Call, ListLit };
    Kind kind = Literal;
    int line = 0;
    Value lit;                 // Literal
    std::string name;          // Var, Call (function name), Unary/Binary (operator)
    std::vector<ExprPtr> args;  // operands / call arguments / list items
};

}  // namespace qs
