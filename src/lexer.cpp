#include "lexer.hpp"

#include <cctype>

#include "value.hpp"

namespace qs {

static bool identStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
static bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

std::vector<Token> tokenize(const std::string& src) {
    std::vector<Token> out;
    int line = 1;
    int depth = 0;  // () and [] nesting, newlines inside are ignored
    size_t i = 0;

    auto push = [&](Tok k, const std::string& text) {
        Token t;
        t.kind = k;
        t.text = text;
        t.line = line;
        out.push_back(t);
    };
    auto newline = [&]() {
        if (depth > 0) return;
        if (out.empty() || out.back().kind == Tok::Newline) return;
        push(Tok::Newline, "\n");
    };

    while (i < src.size()) {
        char c = src[i];
        if (c == '\n') {
            newline();
            ++line;
            ++i;
        } else if (c == ';') {
            newline();
            ++i;
        } else if (c == ' ' || c == '\t' || c == '\r') {
            ++i;
        } else if (c == '#') {
            while (i < src.size() && src[i] != '\n') ++i;
        } else if (c == '"') {
            std::string s;
            ++i;
            bool closed = false;
            while (i < src.size()) {
                if (src[i] == '"') {
                    closed = true;
                    ++i;
                    break;
                }
                if (src[i] == '\n') break;
                if (src[i] == '\\' && i + 1 < src.size()) {
                    char n = src[i + 1];
                    s += (n == 'n') ? '\n' : n;
                    i += 2;
                    continue;
                }
                s += src[i++];
            }
            if (!closed) throw Error("unterminated string", line);
            push(Tok::String, s);
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i;
            while (i < src.size() && std::isdigit(static_cast<unsigned char>(src[i]))) ++i;
            if (i + 1 < src.size() && src[i] == '.' && std::isdigit(static_cast<unsigned char>(src[i + 1]))) {
                ++i;
                while (i < src.size() && std::isdigit(static_cast<unsigned char>(src[i]))) ++i;
            }
            if (i < src.size() && std::isalpha(static_cast<unsigned char>(src[i]))) {
                // 20m, 160m, 70cm ...
                while (i < src.size() && std::isalnum(static_cast<unsigned char>(src[i]))) ++i;
                push(Tok::String, src.substr(start, i - start));
                out.back().bare = true;
            } else {
                push(Tok::Number, src.substr(start, i - start));
                out.back().num = std::stod(out.back().text);
            }
        } else if (identStart(c)) {
            size_t start = i;
            while (i < src.size() && identChar(src[i])) ++i;
            push(Tok::Ident, src.substr(start, i - start));
        } else {
            std::string two = src.substr(i, 2);
            if (two == "==" || two == "!=" || two == "<=" || two == ">=" || two == "+=" || two == "-=" ||
                two == "*=" || two == "/=") {
                push(Tok::Op, two);
                i += 2;
            } else if (std::string("+-*/%<>=(){}[],").find(c) != std::string::npos) {
                if (c == '(' || c == '[') ++depth;
                if ((c == ')' || c == ']') && depth > 0) --depth;
                push(Tok::Op, std::string(1, c));
                ++i;
            } else {
                throw Error(std::string("unexpected character '") + c + "'", line);
            }
        }
    }
    newline();
    push(Tok::End, "");
    return out;
}

}  // namespace qs
