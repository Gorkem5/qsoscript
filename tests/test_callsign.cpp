#include <fstream>
#include <sstream>

#include "callsign.hpp"
#include "check.hpp"
#include "engine.hpp"

using namespace qs;

TEST(prefix_plain_calls) {
    CHECK_EQ(callPrefix("W1AW"), std::string("W1"));
    CHECK_EQ(callPrefix("DL1ABC"), std::string("DL1"));
    CHECK_EQ(callPrefix("KH6XYZ"), std::string("KH6"));
    CHECK_EQ(callPrefix("3DA0RS"), std::string("3DA0"));
}

TEST(lookup_longest_prefix_wins) {
    CHECK_EQ(lookupCall("EA3XYZ").dxcc, std::string("Spain"));
    CHECK_EQ(lookupCall("EA8XYZ").dxcc, std::string("Canary Islands"));
    CHECK_EQ(lookupCall("EA8XYZ").continent, std::string("AF"));
    CHECK_EQ(lookupCall("KH6AB").dxcc, std::string("Hawaii"));
    CHECK_EQ(lookupCall("K1ABC").dxcc, std::string("United States"));
    CHECK_EQ(lookupCall("GM3ABC").dxcc, std::string("Scotland"));
    CHECK_EQ(lookupCall("G3ABC").dxcc, std::string("England"));
}

TEST(lookup_unknown) {
    CHECK_EQ(lookupCall("ZZ9ZZ").dxcc, std::string(""));
    CHECK_EQ(lookupCall("").dxcc, std::string(""));
}

static Result runExample(const char* rules, const char* log) {
    std::ifstream rf(std::string(EXAMPLES_DIR) + "/" + rules);
    std::stringstream ss;
    ss << rf.rdbuf();
    Program p = parseProgram(ss.str());
    std::ifstream lf(std::string(EXAMPLES_DIR) + "/" + log);
    static CabrilloLog keep;
    keep = readCabrillo(lf, p.exchange.size());
    return runContest(p, keep);
}

TEST(winter_dx_example) {
    Result r = runExample("winter-dx.rules", "winter-dx.cbr");
    CHECK_EQ(r.valid, 12);
    CHECK_EQ(r.dupes, 1);
    CHECK_EQ(r.qsoPoints, 36.0);
    CHECK_EQ(r.multCounts[0].second, 10);  // dxcc per band
    CHECK_EQ(r.multCounts[1].second, 12);  // prefixes
    CHECK_EQ(r.total, 36.0 * 22);
}
