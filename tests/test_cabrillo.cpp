#include <sstream>

#include "cabrillo.hpp"
#include "check.hpp"

using namespace qs;

static const char* kLog = R"(START-OF-LOG: 3.0
CALLSIGN: w1aw
CONTEST: FROSTBITE
CATEGORY-OPERATOR: SINGLE-OP
CREATED-BY: handwritten
QSO: 14025 CW 2027-01-01 1200 W1AW 599 CT K1ABC 599 MA
QSO:  7030 CW 2027-01-01 1203 W1AW 599 CT DL1XYZ 579 DX
QSO: 3780 PH 2027-01-01 1215 W1AW 59 CT W9ZZ 59 IL
QSO: 14025 CW 2027-01-01 1216 W1AW 599 CT
X-QSO: 14025 CW 2027-01-01 1217 W1AW 599 CT K2AAA 599 NY
QSO: 14025 CW 2027-01-01 2561 W1AW 599 CT K2AAA 599 NY
END-OF-LOG:
QSO: 14025 CW 2027-01-01 1300 W1AW 599 CT AFTER 599 XX
)";

static CabrilloLog load(const char* text, size_t nx) {
    std::istringstream in(text);
    return readCabrillo(in, nx);
}

TEST(cabrillo_header_and_count) {
    CabrilloLog log = load(kLog, 2);
    CHECK_EQ(log.callsign, std::string("W1AW"));
    CHECK_EQ(log.header["CONTEST"], std::string("FROSTBITE"));
    CHECK_EQ(log.qsos.size(), size_t(5));  // stops at END-OF-LOG, skips X-QSO
}

TEST(cabrillo_qso_fields) {
    CabrilloLog log = load(kLog, 2);
    const Qso& q = log.qsos[0];
    CHECK(!q.malformed);
    CHECK_EQ(q.number, 1);
    CHECK_EQ(q.band, std::string("20m"));
    CHECK_EQ(q.mode, std::string("cw"));
    CHECK_EQ(q.time, 1200);
    CHECK_EQ(q.call, std::string("K1ABC"));
    CHECK_EQ(q.sent[1], std::string("CT"));
    CHECK_EQ(q.rcvd[1], std::string("MA"));
    CHECK_EQ(log.qsos[1].band, std::string("40m"));
    CHECK_EQ(log.qsos[2].mode, std::string("phone"));
    CHECK_EQ(log.qsos[1].stamp - q.stamp, 3LL);
}

TEST(cabrillo_malformed_lines_are_kept) {
    CabrilloLog log = load(kLog, 2);
    CHECK(log.qsos[3].malformed);
    CHECK(log.qsos[4].malformed);  // minute 61
    CHECK(log.qsos[4].problem.find("time") != std::string::npos);
    CHECK_EQ(log.qsos[3].number, 4);
}

TEST(cabrillo_transmitter_id_allowed) {
    CabrilloLog log = load("QSO: 14025 CW 2027-01-01 1200 W1AW 599 K1ABC 599 1\n", 1);
    CHECK(!log.qsos[0].malformed);
    CHECK_EQ(log.qsos[0].call, std::string("K1ABC"));
}

TEST(band_table) {
    CHECK_EQ(bandForFreq(1830), std::string("160m"));
    CHECK_EQ(bandForFreq(28500), std::string("10m"));
    CHECK_EQ(bandForFreq(144), std::string("2m"));
    CHECK_EQ(bandForFreq(14350.5), std::string("?"));
    CHECK_EQ(bandForFreq(9999), std::string("?"));
}

TEST(mode_names) {
    CHECK_EQ(normalizeMode("PH"), std::string("phone"));
    CHECK_EQ(normalizeMode("ry"), std::string("rtty"));
    CHECK_EQ(normalizeMode("DG"), std::string("digital"));
    CHECK_EQ(normalizeMode("C4FM"), std::string("c4fm"));
}

TEST(date_parsing) {
    long long a = 0, b = 0;
    CHECK(parseDate("2027-01-01", a));
    CHECK(parseDate("2027-01-02", b));
    CHECK_EQ(b - a, 1LL);
    CHECK(parseDate("1970-01-01", a));
    CHECK_EQ(a, 0LL);
    CHECK(!parseDate("2027-13-01", a));
    CHECK(!parseDate("27-01-01", a));
    CHECK(!parseDate("2027-02-29", a));
    CHECK(parseDate("2028-02-29", a));
    CHECK(!parseDate("2027-04-31", a));
}

TEST(band_edges) {
    CHECK_EQ(bandForFreq(14000), std::string("20m"));
    CHECK_EQ(bandForFreq(14350), std::string("20m"));
    CHECK_EQ(bandForFreq(13999), std::string("?"));
}

TEST(lowercase_keys_work) {
    CabrilloLog log = load("callsign: k1a\nqso: 14025 cw 2027-01-01 1200 K1A 599 W1AW 599\n", 1);
    CHECK_EQ(log.callsign, std::string("K1A"));
    CHECK_EQ(log.qsos.size(), size_t(1));
    CHECK(!log.qsos[0].malformed);
    CHECK_EQ(log.qsos[0].mode, std::string("cw"));
}

TEST(lines_without_key_warn) {
    CabrilloLog log = load("hello there\nCALLSIGN: K1A\n", 1);
    CHECK_EQ(log.warnings.size(), size_t(1));
    CHECK_EQ(log.callsign, std::string("K1A"));
}
