#include <fstream>
#include <sstream>

#include "check.hpp"
#include "engine.hpp"
#include "report.hpp"

using namespace qs;

static std::string slurp(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open " + path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

static Result runText(const std::string& rules, const std::string& logText) {
    Program p = parseProgram(rules);
    std::istringstream in(logText);
    CabrilloLog log = readCabrillo(in, p.exchange.size());
    // the log lives only for this call, so keep QSO pointers out of the result we return
    Result r = runContest(p, log);
    for (auto& q : r.qsos) q.qso = nullptr;
    return r;
}

TEST(example_frostbite_score) {
    Program p = parseProgram(slurp(std::string(EXAMPLES_DIR) + "/frostbite.rules"));
    std::ifstream in(std::string(EXAMPLES_DIR) + "/frostbite.cbr");
    CabrilloLog log = readCabrillo(in, p.exchange.size());
    Result r = runContest(p, log);
    CHECK_EQ(r.qsos.size(), size_t(15));
    CHECK_EQ(r.valid, 11);
    CHECK_EQ(r.dupes, 2);
    CHECK_EQ(r.rejected, 1);
    CHECK_EQ(r.malformed, 1);
    CHECK_EQ(r.qsoPoints, 21.0);
    CHECK_EQ(r.mults, 10);
    CHECK_EQ(r.bonusPoints, 100.0);
    CHECK_EQ(r.total, 310.0);
}

TEST(example_report_mentions_problems) {
    Program p = parseProgram(slurp(std::string(EXAMPLES_DIR) + "/frostbite.rules"));
    std::ifstream in(std::string(EXAMPLES_DIR) + "/frostbite.cbr");
    CabrilloLog log = readCabrillo(in, p.exchange.size());
    Result r = runContest(p, log);
    std::ostringstream os;
    printReport(os, r, false);
    std::string s = os.str();
    CHECK(s.find("FINAL SCORE:  310") != std::string::npos);
    CHECK(s.find("dupe") != std::string::npos);
    CHECK(s.find("phone RST must be two digits") != std::string::npos);
    CHECK(s.find("malformed") != std::string::npos);
}

static const char* kTwoQso =
    "CALLSIGN: K1A\n"
    "QSO: 14025 CW 2027-01-01 1200 K1A 599 W1AW 599\n"
    "QSO: 14030 CW 2027-01-01 1201 K1A 599 W1AW 599\n"
    "QSO:  7030 CW 2027-01-01 1202 K1A 599 W1AW 599\n";

TEST(default_points_is_one_per_qso_and_dupe_by_call_band) {
    Result r = runText("exchange rst\n", kTwoQso);
    CHECK_EQ(r.valid, 2);
    CHECK_EQ(r.dupes, 1);
    CHECK_EQ(r.total, 2.0);
}

TEST(custom_dupe_fields) {
    Result r = runText("exchange rst\ndupe call\n", kTwoQso);
    CHECK_EQ(r.valid, 1);
    CHECK_EQ(r.dupes, 2);
}

TEST(multiplier_scopes) {
    std::string base = "exchange rst\ndupe call band\n";
    Result all = runText(base + "multiplier c = call\n", kTwoQso);
    CHECK_EQ(all.mults, 1);
    Result perBand = runText(base + "multiplier c per band = call\n", kTwoQso);
    CHECK_EQ(perBand.mults, 2);
}

TEST(total_expression_and_bonus) {
    Result r = runText(
        "exchange rst\nmultiplier c per band = call\nbonus \"two bands\" = 10 when bands >= 2\n"
        "total qso_points * 100 + bonus_points\n",
        kTwoQso);
    CHECK_EQ(r.total, 210.0);
    CHECK_EQ(r.bonuses.size(), size_t(1));
}

TEST(points_block_variables) {
    Result r = runText(
        "exchange rst\npoints {\n let base = 3\n if rcvd_rst == 599 { base *= 2 }\n points = base\n}\n", kTwoQso);
    CHECK_EQ(r.qsoPoints, 12.0);
}

TEST(assigning_undeclared_variable_is_an_error) {
    CHECK_THROWS(runText("exchange rst\npoints {\n oops = 1\n}\n", kTwoQso));
}

TEST(minute_is_relative_to_first_qso) {
    Result r = runText("exchange rst\npoints {\n if minute >= 2 { points = 5 } else { points = 1 }\n}\n", kTwoQso);
    // qso 1 @0 -> 1, qso 2 is a dupe of it, qso 3 @2 -> 5
    CHECK_EQ(r.qsoPoints, 6.0);
}

TEST(reject_without_condition) {
    Result r = runText("exchange rst\npoints {\n reject \"nope\"\n}\n", kTwoQso);
    CHECK_EQ(r.rejected, 3);
    CHECK_EQ(r.valid, 0);
}

TEST(rejected_qso_does_not_make_a_dupe) {
    const char* log =
        "QSO: 14025 CW 2027-01-01 1200 K1A 5 W1AW 5\n"
        "QSO: 14025 CW 2027-01-01 1201 K1A 5 W1AW 599\n";
    Result r = runText("exchange rst\npoints {\n reject \"short rst\" when len(rcvd_rst) < 3\n}\n", log);
    CHECK_EQ(r.rejected, 1);
    CHECK_EQ(r.dupes, 0);
    CHECK_EQ(r.valid, 1);
}

TEST(explain_trace_has_the_steps) {
    Program p = parseProgram(slurp(std::string(EXAMPLES_DIR) + "/frostbite.rules"));
    std::ifstream in(std::string(EXAMPLES_DIR) + "/frostbite.cbr");
    CabrilloLog log = readCabrillo(in, p.exchange.size());
    RunOptions opt;
    opt.trace = true;
    opt.onlyQso = 5;  // VE3AAA on 80m, cw
    Result r = runContest(p, log, opt);
    const QsoResult& q = r.qsos[4];
    CHECK(!q.trace.empty());
    CHECK(!q.vars.empty());
    std::ostringstream os;
    printExplain(os, q);
    std::string s = os.str();
    CHECK(s.find("points += 1") != std::string::npos);
    CHECK(s.find("new multiplier: qth=ON") != std::string::npos);
    // other QSOs are not traced
    CHECK(r.qsos[0].trace.empty());
}

TEST(explain_dupe_names_the_earlier_qso) {
    Program p = parseProgram("exchange rst\n");
    std::istringstream in(kTwoQso);
    CabrilloLog log = readCabrillo(in, 1);
    RunOptions opt;
    opt.trace = true;
    Result r = runContest(p, log, opt);
    CHECK(r.qsos[1].status == QsoResult::Dupe);
    CHECK_EQ(r.qsos[1].trace[0], std::string("dupe of QSO #1"));
}

TEST(csv_has_one_row_per_qso) {
    Program p = parseProgram(slurp(std::string(EXAMPLES_DIR) + "/frostbite.rules"));
    std::ifstream in(std::string(EXAMPLES_DIR) + "/frostbite.cbr");
    CabrilloLog log = readCabrillo(in, p.exchange.size());
    Result r = runContest(p, log);
    std::ostringstream os;
    writeCsv(os, r);
    std::string s = os.str();
    int lines = 0;
    for (char c : s)
        if (c == '\n') ++lines;
    CHECK_EQ(lines, 16);  // header + 15
    CHECK(s.find("1,2027-01-01,1200,20m,cw,K1ABC,ok,2,qth=MA,\n") != std::string::npos);
    // the reason contains no comma here, but dupes have parentheses, make sure nothing is mangled
    CHECK(s.find("7,2027-01-01,1235,20m,cw,K1ABC,dupe,0,,already worked (K1ABC on 20m)") != std::string::npos);
}

TEST(bonus_must_be_numeric) {
    CHECK_THROWS(runText("exchange rst\nbonus \"x\" = \"abc\"\n", kTwoQso));
}

TEST(band_order_in_report) {
    Program p = parseProgram("exchange rst\n");
    std::istringstream in(kTwoQso);
    CabrilloLog log = readCabrillo(in, 1);
    Result r = runContest(p, log);
    std::ostringstream os;
    printReport(os, r, false);
    std::string s = os.str();
    CHECK(s.find("40m") < s.find("20m"));
}
