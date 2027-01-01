#pragma once

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace qs {

// anything that goes wrong while lexing/parsing/running a rules file
struct Error : std::runtime_error {
    int line;
    Error(const std::string& msg, int line_ = 0) : std::runtime_error(msg), line(line_) {}
};

struct Value {
    enum Type { Num, Str, Bool, List };
    Type type = Num;
    double num = 0;
    std::string str;
    bool b = false;
    std::vector<Value> list;

    static Value number(double d) {
        Value v;
        v.type = Num;
        v.num = d;
        return v;
    }
    static Value string(std::string s) {
        Value v;
        v.type = Str;
        v.str = std::move(s);
        return v;
    }
    static Value boolean(bool x) {
        Value v;
        v.type = Bool;
        v.b = x;
        return v;
    }
    static Value makeList(std::vector<Value> items) {
        Value v;
        v.type = List;
        v.list = std::move(items);
        return v;
    }

    bool truthy() const {
        switch (type) {
            case Num: return num != 0;
            case Str: return !str.empty();
            case Bool: return b;
            case List: return !list.empty();
        }
        return false;
    }

    std::string toString() const {
        switch (type) {
            case Str: return str;
            case Bool: return b ? "true" : "false";
            case Num: {
                if (std::floor(num) == num && std::fabs(num) < 1e15) {
                    return std::to_string(static_cast<long long>(num));
                }
                std::ostringstream os;
                os << num;
                return os.str();
            }
            case List: {
                std::string out = "[";
                for (size_t i = 0; i < list.size(); ++i) {
                    if (i) out += ", ";
                    out += list[i].toString();
                }
                return out + "]";
            }
        }
        return "";
    }
};

}  // namespace qs
