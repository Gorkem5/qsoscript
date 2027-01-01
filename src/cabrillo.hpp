#pragma once

#include <istream>
#include <map>
#include <string>
#include <vector>

namespace qs {

struct Qso {
    int number = 0;   // 1-based, counting QSO: lines only
    int fileLine = 0;
    std::string raw;
    bool malformed = false;
    std::string problem;

    double freq = 0;  // kHz (or the VHF band code, see bandForFreq)
    std::string band;
    std::string mode;  // cw, phone, fm, rtty, digital
    std::string date;  // yyyy-mm-dd as written
    int time = 0;      // hhmm
    long long stamp = 0;  // minutes since 1970-01-01, for elapsed-time rules
    std::string mycall;
    std::string call;
    std::vector<std::string> sent;
    std::vector<std::string> rcvd;
};

struct CabrilloLog {
    std::map<std::string, std::string> header;
    std::string callsign;
    std::vector<Qso> qsos;
    std::vector<std::string> warnings;
};

// kHz -> "20m" etc, "?" when it is not in a known band
std::string bandForFreq(double freq);
// sort key for printing bands in a sensible order (160m first, unknown last)
int bandRank(const std::string& band);
std::string normalizeMode(const std::string& m);
// days since 1970-01-01 for a civil date, false if it does not look like a date
bool parseDate(const std::string& s, long long& days);

// exchangeFields = how many fields each side sends after the RST-or-whatever
// (taken from the 'exchange' line of the rules file)
CabrilloLog readCabrillo(std::istream& in, size_t exchangeFields);

}  // namespace qs
