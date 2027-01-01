#pragma once

#include <string>
#include <vector>

namespace qs {

enum class Tok { Number, String, Ident, Op, Newline, End };

struct Token {
    Tok kind = Tok::End;
    std::string text;  // ident name, operator, or string contents
    double num = 0;
    int line = 1;
    bool bare = false;  // a bare word like 20m, lexed as a string
};

// throws qs::Error on bad input
std::vector<Token> tokenize(const std::string& src);

}  // namespace qs
