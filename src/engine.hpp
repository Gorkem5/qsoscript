#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "cabrillo.hpp"
#include "eval.hpp"
#include "program.hpp"

namespace qs {

struct QsoResult {
    enum Status { Valid, Dupe, Rejected, Malformed };
    const Qso* qso = nullptr;
    Status status = Valid;
    double points = 0;
    std::string reason;                 // why it was not valid
    std::vector<std::string> newMults;  // "section=MA"
    std::vector<std::string> trace;     // only filled when tracing is on
    std::vector<std::pair<std::string, std::string>> vars;  // same, the env the rules saw
};

struct BandStats {
    int qsos = 0;
    double points = 0;
    int mults = 0;
};

struct Result {
    std::string contest;
    std::string callsign;
    std::vector<QsoResult> qsos;
    int valid = 0, dupes = 0, rejected = 0, malformed = 0;
    double qsoPoints = 0;
    std::vector<std::pair<std::string, int>> multCounts;  // in declaration order
    int mults = 0;
    std::map<std::string, BandStats> perBand;
    std::vector<std::pair<std::string, double>> bonuses;  // only the ones awarded
    double bonusPoints = 0;
    double total = 0;
};

struct RunOptions {
    bool trace = false;
    int onlyQso = 0;  // with trace: only trace this QSO number (0 = all)
};

// the variables a rules file can see for one QSO
Env qsoEnv(const Program& prog, const CabrilloLog& log, const Qso& q, const Env& consts, long long firstStamp);
Env constEnv(const Program& prog);

Result runContest(const Program& prog, const CabrilloLog& log, const RunOptions& opt = RunOptions());

}  // namespace qs
