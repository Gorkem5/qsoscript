#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ast.hpp"

namespace qs {

struct Stmt;
using StmtPtr = std::shared_ptr<Stmt>;

struct Stmt {
    enum Kind { Let, Assign, If, Reject };
    Kind kind = Let;
    int line = 0;
    std::string name;     // Let / Assign target
    std::string op;       // Assign: = += -= *= /=
    ExprPtr expr;         // value, condition, or the optional 'when' of reject
    std::string message;  // Reject
    std::vector<StmtPtr> body;
    std::vector<StmtPtr> elseBody;  // an elif is a single nested If in here
};

struct Multiplier {
    std::string name;
    std::string scope = "all";  // band | mode | all
    ExprPtr expr;
    int line = 0;
};

struct Bonus {
    std::string name;
    ExprPtr amount;
    ExprPtr cond;  // may be null = always
    int line = 0;
};

struct Const {
    std::string name;
    ExprPtr expr;
    int line = 0;
};

struct Program {
    std::string contest = "(unnamed contest)";
    std::vector<std::string> exchange;
    std::vector<std::string> dupeFields;  // empty = default (call + band)
    std::vector<Const> consts;
    std::vector<StmtPtr> points;
    bool hasPoints = false;
    std::vector<Multiplier> multipliers;
    ExprPtr total;  // null = default formula
    std::vector<Bonus> bonuses;
};

Program parseProgram(const std::string& src);

}  // namespace qs
