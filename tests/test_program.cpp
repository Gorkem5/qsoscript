#include "check.hpp"
#include "program.hpp"

using namespace qs;

static const char* kSample = R"(
# tiny sprint
contest "Winter Sprint"
exchange rst, section
dupe call band mode
let home = "CT"

points {
  let p = 1
  if rcvd_section == home {
    p = 0
  } elif band in [160m, 80m] {
    p += 2
  } else {
    p += 1
  }
  reject "no serial" when rcvd_rst == 0
  points = p
}

multiplier section per band = rcvd_section
multiplier dxcc = dxcc
bonus "all bands" = 500 when bands >= 5
total qso_points * mults + bonus_points
)";

TEST(parse_sample_program) {
    Program p = parseProgram(kSample);
    CHECK_EQ(p.contest, std::string("Winter Sprint"));
    CHECK_EQ(p.exchange.size(), size_t(2));
    CHECK_EQ(p.exchange[1], std::string("section"));
    CHECK_EQ(p.dupeFields.size(), size_t(3));
    CHECK_EQ(p.consts.size(), size_t(1));
    CHECK(p.hasPoints);
    CHECK_EQ(p.points.size(), size_t(4));
    CHECK(p.points[1]->kind == Stmt::If);
    CHECK_EQ(p.multipliers.size(), size_t(2));
    CHECK_EQ(p.multipliers[0].scope, std::string("band"));
    CHECK_EQ(p.multipliers[1].scope, std::string("all"));
    CHECK_EQ(p.bonuses.size(), size_t(1));
    CHECK(p.total != nullptr);
}

TEST(elif_is_nested_in_else) {
    Program p = parseProgram(kSample);
    const Stmt& s = *p.points[1];
    CHECK_EQ(s.elseBody.size(), size_t(1));
    CHECK(s.elseBody[0]->kind == Stmt::If);
    CHECK_EQ(s.elseBody[0]->elseBody.size(), size_t(1));
}

TEST(empty_program_is_fine) {
    Program p = parseProgram("\n# nothing here\n\n");
    CHECK(!p.hasPoints);
    CHECK(p.multipliers.empty());
}

TEST(program_errors) {
    CHECK_THROWS(parseProgram("contest 5"));
    CHECK_THROWS(parseProgram("contest \"a\"\ncontest \"b\""));
    CHECK_THROWS(parseProgram("points {\n points = 1\n"));
    CHECK_THROWS(parseProgram("multiplier x per week = 1"));
    CHECK_THROWS(parseProgram("frobnicate 1"));
    CHECK_THROWS(parseProgram("points {\n 5\n}"));
    CHECK_THROWS(parseProgram("points { points = 1 } junk"));
}

TEST(error_line_number) {
    try {
        parseProgram("contest \"x\"\n\nfrobnicate 1\n");
        CHECK(false);
    } catch (const Error& e) {
        CHECK_EQ(e.line, 3);
    }
}

TEST(duplicate_names_rejected) {
    CHECK_THROWS(parseProgram("exchange rst rst"));
    CHECK_THROWS(parseProgram("let a = 1\nlet a = 2"));
}

TEST(else_on_new_line_has_clear_error) {
    try {
        parseProgram("points {\n if 1 == 1 {\n points = 1\n }\n else {\n points = 2\n }\n}");
        CHECK(false);
    } catch (const Error& e) {
        CHECK(std::string(e.what()).find("same line") != std::string::npos);
        CHECK_EQ(e.line, 5);
    }
}

TEST(bonus_without_when) {
    Program p = parseProgram("bonus \"participation\" = 50");
    CHECK_EQ(p.bonuses.size(), size_t(1));
    CHECK(p.bonuses[0].cond == nullptr);
}

TEST(semicolons_separate_statements) {
    Program p = parseProgram("points { let a = 1; points = a }");
    CHECK_EQ(p.points.size(), size_t(2));
}
