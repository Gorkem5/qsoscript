#include "report.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace qs {

static std::string num(double d) { return Value::number(d).toString(); }

static const char* statusName(QsoResult::Status s) {
    switch (s) {
        case QsoResult::Valid: return "ok";
        case QsoResult::Dupe: return "dupe";
        case QsoResult::Rejected: return "rejected";
        case QsoResult::Malformed: return "malformed";
    }
    return "?";
}

static std::string csvField(const std::string& s) {
    if (s.find_first_of(",\"\n") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

void writeCsv(std::ostream& out, const Result& r) {
    out << "number,date,time,band,mode,call,status,points,new_mults,reason\n";
    for (auto& q : r.qsos) {
        const Qso& x = *q.qso;
        if (q.status == QsoResult::Malformed) {
            out << x.number << ",,,,,,malformed,0,," << csvField(q.reason) << "\n";
            continue;
        }
        std::string mults;
        for (auto& m : q.newMults) mults += (mults.empty() ? "" : ";") + m;
        out << x.number << "," << x.date << "," << (x.time < 1000 ? "0" : "") << x.time << "," << x.band << ","
            << x.mode << "," << x.call << "," << statusName(q.status) << "," << num(q.points) << ","
            << csvField(mults) << "," << csvField(q.reason) << "\n";
    }
}

void printExplain(std::ostream& out, const QsoResult& q) {
    out << "QSO #" << q.qso->number << " (log line " << q.qso->fileLine << ")\n";
    out << "  " << q.qso->raw << "\n\n";
    if (q.status == QsoResult::Malformed) {
        out << "Malformed, not scored: " << q.reason << "\n";
        return;
    }
    out << "Variables\n";
    for (auto& kv : q.vars) out << "  " << std::left << std::setw(16) << kv.first << kv.second << "\n";
    out << "\nWhat the rules did\n";
    if (q.trace.empty()) out << "  (nothing)\n";
    for (auto& t : q.trace) out << "  " << t << "\n";
    out << "\nResult: " << statusName(q.status);
    if (!q.reason.empty()) out << " - " << q.reason;
    if (q.status == QsoResult::Valid) out << ", " << num(q.points) << " point(s)";
    out << "\n";
    for (auto& m : q.newMults) out << "  new multiplier: " << m << "\n";
}

void printReport(std::ostream& out, const Result& r, bool verbose) {
    out << "Contest:    " << r.contest << "\n";
    out << "Callsign:   " << (r.callsign.empty() ? "(none in log header)" : r.callsign) << "\n";
    out << "QSO lines:  " << r.qsos.size() << "  (valid " << r.valid << ", dupes " << r.dupes << ", rejected "
        << r.rejected << ", malformed " << r.malformed << ")\n\n";

    out << std::left << std::setw(8) << "Band" << std::right << std::setw(6) << "QSOs" << std::setw(9) << "Points"
        << std::setw(7) << "Mults" << "\n";
    int tq = 0, tm = 0;
    double tp = 0;
    std::vector<std::pair<std::string, BandStats>> bands(r.perBand.begin(), r.perBand.end());
    std::sort(bands.begin(), bands.end(),
              [](const auto& a, const auto& b) { return bandRank(a.first) < bandRank(b.first); });
    for (auto& kv : bands) {
        out << std::left << std::setw(8) << kv.first << std::right << std::setw(6) << kv.second.qsos << std::setw(9)
            << num(kv.second.points) << std::setw(7) << kv.second.mults << "\n";
        tq += kv.second.qsos;
        tp += kv.second.points;
        tm += kv.second.mults;
    }
    out << std::left << std::setw(8) << "total" << std::right << std::setw(6) << tq << std::setw(9) << num(tp)
        << std::setw(7) << tm << "\n\n";

    if (!r.multCounts.empty()) {
        out << "Multipliers\n";
        for (auto& mc : r.multCounts) out << "  " << std::left << std::setw(14) << mc.first << mc.second << "\n";
        out << "\n";
    }
    if (!r.bonuses.empty()) {
        out << "Bonuses\n";
        for (auto& b : r.bonuses) out << "  " << std::left << std::setw(20) << b.first << "+" << num(b.second) << "\n";
        out << "\n";
    }

    // anything that did not count
    int shown = 0;
    bool any = false;
    for (auto& q : r.qsos) {
        if (q.status == QsoResult::Valid) continue;
        if (!any) {
            out << "Not counted\n";
            any = true;
        }
        if (!verbose && shown >= 15) continue;
        out << "  #" << std::left << std::setw(5) << q.qso->number << std::setw(10) << statusName(q.status) << q.reason
            << "\n";
        ++shown;
    }
    int notCounted = r.dupes + r.rejected + r.malformed;
    if (any && !verbose && notCounted > shown) out << "  ... " << notCounted - shown << " more (use -v)\n";
    if (any) out << "\n";

    out << "QSO points:   " << num(r.qsoPoints) << "\n";
    out << "Multipliers:  " << r.mults << "\n";
    out << "Bonus points: " << num(r.bonusPoints) << "\n";
    out << "FINAL SCORE:  " << num(r.total) << "\n";
}

}  // namespace qs
