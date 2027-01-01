#include "cabrillo.hpp"

#include <cctype>
#include <cstdlib>
#include <sstream>

namespace qs {

namespace {

struct BandRange {
    double lo, hi;
    const char* name;
};

const BandRange kBands[] = {
    {1800, 2000, "160m"},     {3500, 4000, "80m"},      {5060, 5450, "60m"},
    {7000, 7300, "40m"},      {10100, 10150, "30m"},    {14000, 14350, "20m"},
    {18068, 18168, "17m"},    {21000, 21450, "15m"},    {24890, 24990, "12m"},
    {28000, 29700, "10m"},    {50000, 54000, "6m"},     {144000, 148000, "2m"},
    {222000, 225000, "1.25m"}, {420000, 450000, "70cm"},
};

std::string upperStr(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Howard Hinnant's days_from_civil
long long daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

}  // namespace

std::string bandForFreq(double f) {
    // VHF logs often just write the band: 50, 144, 222, 432
    if (f == 50) return "6m";
    if (f == 70) return "4m";
    if (f == 144) return "2m";
    if (f == 222) return "1.25m";
    if (f == 432) return "70cm";
    for (const auto& b : kBands)
        if (f >= b.lo && f <= b.hi) return b.name;
    return "?";
}

int bandRank(const std::string& band) {
    int i = 0;
    for (const auto& b : kBands) {
        if (band == b.name) return i;
        ++i;
    }
    return i;  // "?" and anything else goes last
}

std::string normalizeMode(const std::string& m) {
    std::string u = upperStr(m);
    if (u == "CW") return "cw";
    if (u == "PH" || u == "SSB" || u == "USB" || u == "LSB" || u == "AM") return "phone";
    if (u == "FM") return "fm";
    if (u == "RY" || u == "RTTY") return "rtty";
    if (u == "DG" || u == "FT8" || u == "FT4" || u == "PSK") return "digital";
    std::string l = u;
    for (auto& c : l) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return l;
}

bool parseDate(const std::string& s, long long& days) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i : {0, 1, 2, 3, 5, 6, 8, 9})
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    int y = std::atoi(s.substr(0, 4).c_str());
    int m = std::atoi(s.substr(5, 2).c_str());
    int d = std::atoi(s.substr(8, 2).c_str());
    if (m < 1 || m > 12 || d < 1) return false;
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    int maxDay = dim[m - 1] + (m == 2 && leap ? 1 : 0);
    if (d > maxDay) return false;
    days = daysFromCivil(y, m, d);
    return true;
}

static void parseQsoLine(Qso& q, const std::string& rest, size_t nx) {
    std::istringstream ss(rest);
    std::vector<std::string> t;
    std::string w;
    while (ss >> w) t.push_back(w);

    size_t expected = 6 + 2 * nx;
    // some contests append a transmitter id, ignore it
    if (t.size() != expected && t.size() != expected + 1) {
        q.malformed = true;
        q.problem = "expected " + std::to_string(expected) + " fields, found " + std::to_string(t.size());
        return;
    }

    char* end = nullptr;
    q.freq = std::strtod(t[0].c_str(), &end);
    if (end == t[0].c_str() || *end != '\0') {
        q.malformed = true;
        q.problem = "bad frequency '" + t[0] + "'";
        return;
    }
    q.band = bandForFreq(q.freq);
    q.mode = normalizeMode(t[1]);
    q.date = t[2];
    long long days = 0;
    if (!parseDate(t[2], days)) {
        q.malformed = true;
        q.problem = "bad date '" + t[2] + "'";
        return;
    }
    if (t[3].size() != 4 || t[3].find_first_not_of("0123456789") != std::string::npos) {
        q.malformed = true;
        q.problem = "bad time '" + t[3] + "'";
        return;
    }
    q.time = std::atoi(t[3].c_str());
    int hh = q.time / 100, mm = q.time % 100;
    if (hh > 23 || mm > 59) {
        q.malformed = true;
        q.problem = "bad time '" + t[3] + "'";
        return;
    }
    q.stamp = days * 1440 + hh * 60 + mm;
    q.mycall = upperStr(t[4]);
    size_t i = 5;
    for (size_t k = 0; k < nx; ++k) q.sent.push_back(t[i++]);
    q.call = upperStr(t[i++]);
    for (size_t k = 0; k < nx; ++k) q.rcvd.push_back(t[i++]);
}

CabrilloLog readCabrillo(std::istream& in, size_t exchangeFields) {
    CabrilloLog log;
    std::string line;
    int lineNo = 0;
    int qsoCount = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        std::string s = trim(line);
        if (s.empty()) continue;
        size_t colon = s.find(':');
        if (colon == std::string::npos) {
            log.warnings.push_back("line " + std::to_string(lineNo) + ": no 'KEY:' prefix, ignored");
            continue;
        }
        std::string key = upperStr(trim(s.substr(0, colon)));
        std::string rest = trim(s.substr(colon + 1));
        if (key == "END-OF-LOG") break;
        // TODO: warn when the mycall on a QSO line differs from CALLSIGN in the header
        if (key == "QSO") {
            Qso q;
            q.number = ++qsoCount;
            q.fileLine = lineNo;
            q.raw = s;
            parseQsoLine(q, rest, exchangeFields);
            log.qsos.push_back(q);
        } else if (key == "X-QSO") {
            // marked as not for scoring by the logger
            continue;
        } else {
            log.header[key] = rest;
        }
    }
    auto it = log.header.find("CALLSIGN");
    if (it != log.header.end()) log.callsign = upperStr(it->second);
    return log;
}

}  // namespace qs
