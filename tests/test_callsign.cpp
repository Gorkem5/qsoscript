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
    CHECK_EQ(r.valid, 14);
    CHECK_EQ(r.dupes, 1);
    CHECK_EQ(r.qsoPoints, 39.0);  // K1ABC/4 is still the US (0), EA8/DL1XYZ is the Canaries (3)
    CHECK_EQ(r.multCounts[0].second, 10);  // dxcc per band
    CHECK_EQ(r.multCounts[1].second, 13);  // prefixes: K4 is new, EA8 is not
    CHECK_EQ(r.total, 39.0 * 23);
}

TEST(portable_prefixes) {
    CHECK_EQ(callPrefix("K1ABC/4"), std::string("K4"));
    CHECK_EQ(callPrefix("W1AW/P"), std::string("W1"));
    CHECK_EQ(callPrefix("DL1ABC/QRP"), std::string("DL1"));
    CHECK_EQ(callPrefix("EA8/DL1XYZ"), std::string("EA8"));
    CHECK_EQ(callPrefix("DL1XYZ/EA8"), std::string("EA8"));
    CHECK_EQ(callPrefix("OH/DL1XYZ"), std::string("OH0"));
    CHECK_EQ(callPrefix("VE3XYZ/MM"), std::string("VE3"));
}

TEST(portable_edge_cases) {
    CHECK_EQ(callPrefix("EA8/DL1XYZ/P"), std::string("EA8"));
    CHECK_EQ(callPrefix("M/DL1XYZ"), std::string("M0"));
    CHECK_EQ(lookupCall("M/DL1XYZ").dxcc, std::string("England"));
}

TEST(portable_lookup) {
    CHECK_EQ(lookupCall("DL1XYZ/EA8").dxcc, std::string("Canary Islands"));
    CHECK_EQ(lookupCall("EA8/DL1XYZ").dxcc, std::string("Canary Islands"));
    CHECK_EQ(lookupCall("K1ABC/4").dxcc, std::string("United States"));
    CHECK_EQ(lookupCall("DL1ABC/P").dxcc, std::string("Germany"));
    CHECK_EQ(lookupCall("W1AW/KH6").dxcc, std::string("Hawaii"));
}
