#include "check.hpp"
#include "eval.hpp"
#include "lexer.hpp"
#include "parser.hpp"

using namespace qs;

static Value ev(const std::string& src, const Env& env = Env()) {
    return evalExpr(*parseExpression(src), env);
}

TEST(lex_basic_tokens) {
    auto t = tokenize("points += 2 # bonus\nx == \"cw\"");
    CHECK_EQ(t[0].text, std::string("points"));
    CHECK_EQ(t[1].text, std::string("+="));
    CHECK_EQ(t[2].num, 2.0);
    CHECK(t[3].kind == Tok::Newline);
    CHECK(t[6].kind == Tok::String);
}

TEST(lex_bare_band_word) {
    auto t = tokenize("band in [160m, 80m, 10]");
    CHECK(t[3].kind == Tok::String);
    CHECK(t[3].bare);
    CHECK_EQ(t[3].text, std::string("160m"));
    CHECK(t[7].kind == Tok::Number);
}

TEST(lex_newline_inside_brackets_ignored) {
    auto t = tokenize("[1,\n 2]\nx");
    int newlines = 0;
    for (auto& k : t)
        if (k.kind == Tok::Newline) ++newlines;
    CHECK_EQ(newlines, 2);
}

TEST(lex_errors) {
    CHECK_THROWS(tokenize("\"abc"));
    CHECK_THROWS(tokenize("a $ b"));
}

TEST(arithmetic_precedence) {
    CHECK_EQ(ev("1 + 2 * 3").num, 7.0);
    CHECK_EQ(ev("(1 + 2) * 3").num, 9.0);
    CHECK_EQ(ev("10 - 4 - 3").num, 3.0);
    CHECK_EQ(ev("-2 * 3").num, -6.0);
    CHECK_EQ(ev("7 % 4").num, 3.0);
}

TEST(comparisons_and_logic) {
    CHECK(ev("3 > 2 and 2 >= 2").b);
    CHECK(ev("1 == 2 or not 1 == 2").b);
    CHECK(!ev("\"a\" == \"b\"").b);
    CHECK(ev("\"abc\" < \"abd\"").b);
}

TEST(numeric_strings_compare_with_numbers) {
    Env env;
    env.set("rcvd_rst", Value::string("599"));
    CHECK(ev("rcvd_rst == 599", env).b);
    CHECK(ev("rcvd_rst > 590", env).b);
    Env env2;
    env2.set("x", Value::string("KH6"));
    CHECK(!ev("x == 5", env2).b);
}

TEST(in_operator) {
    Env env;
    env.set("band", Value::string("20m"));
    CHECK(ev("band in [160m, 80m, 40m]", env).b == false);
    CHECK(ev("band in [20m, 15m]", env).b);
    CHECK(ev("band not in [160m, 80m]", env).b);
    CHECK(ev("\"W\" in \"W1AW\"").b);
}

TEST(builtin_functions) {
    CHECK_EQ(ev("upper(\"w1aw\")").str, std::string("W1AW"));
    CHECK_EQ(ev("len(\"W1AW\")").num, 4.0);
    CHECK_EQ(ev("max(1, 5, 3)").num, 5.0);
    CHECK_EQ(ev("min(4, 2)").num, 2.0);
    CHECK_EQ(ev("substr(\"KH6ABC\", 0, 3)").str, std::string("KH6"));
    CHECK_EQ(ev("substr(\"KH6ABC\", 3)").str, std::string("ABC"));
    CHECK(ev("startswith(\"KH6ABC\", \"KH\")").b);
    CHECK_EQ(ev("int(\"12\") + 1").num, 13.0);
    CHECK_EQ(ev("abs(-3)").num, 3.0);
}

TEST(callsign_functions) {
    CHECK_EQ(ev("prefix(\"dl1abc\")").str, std::string("DL1"));
    CHECK_EQ(ev("dxcc(\"JA1XYZ\")").str, std::string("Japan"));
    CHECK_EQ(ev("continent(\"VK2AA\")").str, std::string("OC"));
}

TEST(choose_function) {
    CHECK_EQ(ev("choose(1 < 2, \"a\", \"b\")").str, std::string("a"));
    CHECK_EQ(ev("choose(0, 1, 2)").num, 2.0);
}

TEST(string_concat) {
    CHECK_EQ(ev("\"a\" + \"b\"").str, std::string("ab"));
}

TEST(eval_errors) {
    CHECK_THROWS(ev("nope + 1"));
    CHECK_THROWS(ev("1 / 0"));
    CHECK_THROWS(ev("foo(1)"));
    CHECK_THROWS(ev("\"x\" - 1"));
    CHECK_THROWS(ev("(1 + 2"));
}

TEST(trailing_junk_is_an_error) {
    CHECK_THROWS(parseExpression("1 2"));
    CHECK_THROWS(parseExpression("1 + 2 )"));
    CHECK_EQ(parseExpression("1 + 2\n")->kind, Expr::Binary);
}

TEST(not_in_string_and_negative_mod) {
    CHECK(ev("\"Z\" not in \"W1AW\"").b);
    CHECK_EQ(ev("-7 % 4").num, -3.0);
}

TEST(int_of_garbage_is_zero) {
    CHECK_EQ(ev("int(\"abc\")").num, 0.0);
}

TEST(parse_errors_have_line_numbers) {
    try {
        parseExpression("1 +\n");
        CHECK(false);
    } catch (const Error& e) {
        CHECK(e.line >= 1);
    }
}
