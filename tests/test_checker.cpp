#include <fstream>
#include <sstream>

#include "check.hpp"
#include "checker.hpp"

using namespace qs;

static std::vector<Diagnostic> chk(const std::string& src) { return checkProgram(parseProgram(src)); }

static int errorCount(const std::vector<Diagnostic>& d) {
    int n = 0;
    for (auto& x : d)
        if (x.isError) ++n;
    return n;
}

static bool mentions(const std::vector<Diagnostic>& d, const char* text) {
    for (auto& x : d)
        if (x.message.find(text) != std::string::npos) return true;
    return false;
}

static std::string slurp(const std::string& path) {
    std::ifstream f(path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

TEST(examples_are_clean) {
    for (const char* name : {"frostbite.rules", "winter-dx.rules"}) {
        auto d = chk(slurp(std::string(EXAMPLES_DIR) + "/" + name));
        CHECK_EQ(d.size(), size_t(0));
    }
}

TEST(typo_in_variable_gets_suggestion) {
    auto d = chk("exchange rst section\npoints {\n if rcvd_sectoin == \"CT\" { points = 1 }\n}\n");
    CHECK_EQ(errorCount(d), 1);
    CHECK(mentions(d, "rcvd_sectoin"));
    CHECK(mentions(d, "did you mean 'rcvd_section'"));
    CHECK_EQ(d[0].line, 3);
}

TEST(unknown_function) {
    auto d = chk("multiplier x = frobnicate(call)\n");
    CHECK(mentions(d, "unknown function 'frobnicate'"));
}

TEST(assignment_targets) {
    auto d = chk("points {\n let a = 1\n a = 2\n call = \"x\"\n poitns = 3\n points = a\n}\n");
    CHECK_EQ(errorCount(d), 2);  // call and poitns
}

TEST(let_inside_branch_is_not_visible_after) {
    auto d = chk("points {\n if 1 == 1 {\n let a = 5\n }\n points = a\n}\n");
    CHECK(mentions(d, "unknown variable 'a'"));
}

TEST(aggregate_names_only_in_bonus_and_total) {
    auto d = chk("exchange rst\nmultiplier c = call\nbonus \"b\" = 5 when bands > 1 and mult_c > 2\n"
                 "total qso_points * mults\n");
    CHECK_EQ(d.size(), size_t(0));
    auto d2 = chk("points {\n points = qso_points\n}\n");
    CHECK(mentions(d2, "unknown variable 'qso_points'"));
}

TEST(duplicate_multiplier_and_bad_dupe_field) {
    auto d = chk("dupe call banned\nmultiplier a = call\nmultiplier a = prefix\n");
    CHECK(mentions(d, "declared twice"));
    CHECK(mentions(d, "dupe field 'banned'"));
}

TEST(const_cannot_use_qso_variables) {
    auto d = chk("let x = call\n");
    CHECK(mentions(d, "unknown variable 'call'"));
}

TEST(warns_when_points_never_assigned) {
    auto d = chk("points {\n let a = 1\n}\n");
    CHECK_EQ(errorCount(d), 0);
    CHECK(mentions(d, "never assigns"));
}
