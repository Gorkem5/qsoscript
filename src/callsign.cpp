#include "callsign.hpp"

#include <cctype>
#include <map>
#include <sstream>
#include <vector>

namespace qs {

namespace {

struct Row {
    const char* prefixes;  // space separated
    const char* dxcc;
    const char* continent;
};

// Not a real cty.dat! Just enough entities to make DX-style rules testable.
// TODO: more entities, and special cases like KG4 (Guantanamo vs. plain US)
const Row kRows[] = {
    {"K W N AA AB AC AD AE AF AG AI AJ AK", "United States", "NA"},
    {"KH6 AH6 NH6 WH6", "Hawaii", "OC"},
    {"KL AL7 NL7 WL7", "Alaska", "NA"},
    {"KP4 NP4 WP4", "Puerto Rico", "NA"},
    {"VE VA VO VY CF CG CH CJ CK", "Canada", "NA"},
    {"XE XA XB XC XD XF XG XI", "Mexico", "NA"},
    {"CM CO", "Cuba", "NA"},
    {"HI", "Dominican Republic", "NA"},
    {"DA DB DC DD DF DG DH DJ DK DL DM DN DO DP DQ DR", "Germany", "EU"},
    {"G M 2E", "England", "EU"},
    {"GM MM 2M", "Scotland", "EU"},
    {"GW MW 2W", "Wales", "EU"},
    {"GI MI 2I", "Northern Ireland", "EU"},
    {"EI EJ", "Ireland", "EU"},
    {"F", "France", "EU"},
    {"I", "Italy", "EU"},
    {"EA", "Spain", "EU"},
    {"EA8", "Canary Islands", "AF"},
    {"EA6", "Balearic Islands", "EU"},
    {"CT", "Portugal", "EU"},
    {"ON OO OP OQ OR OS OT", "Belgium", "EU"},
    {"PA PB PC PD PE PF PG PH PI", "Netherlands", "EU"},
    {"HB", "Switzerland", "EU"},
    {"OE", "Austria", "EU"},
    {"OK OL", "Czech Republic", "EU"},
    {"HA HG", "Hungary", "EU"},
    {"SP SN SO SQ SR 3Z", "Poland", "EU"},
    {"SM SA SB SC SD SE SF SG SH SI SJ SK SL", "Sweden", "EU"},
    {"LA LB LC LD LE LF LG LH LI LJ LK LL LM LN", "Norway", "EU"},
    {"OZ OU OV OW", "Denmark", "EU"},
    {"OH OF OG OI", "Finland", "EU"},
    {"TF", "Iceland", "EU"},
    {"LY", "Lithuania", "EU"},
    {"YL", "Latvia", "EU"},
    {"ES", "Estonia", "EU"},
    {"UR US UT UU UV UW UX UY UZ EM EN EO", "Ukraine", "EU"},
    {"R UA UB UC UD UE UF UG UH UI", "Russia", "EU"},  // treats all of Russia as Europe
    {"YU YT YZ", "Serbia", "EU"},
    {"TA TB TC", "Turkey", "AS"},
    {"4X 4Z", "Israel", "AS"},
    {"JA JE JF JG JH JI JJ JK JL JM JN JO JP JQ JR JS 7J 7K 7L 7M 7N 8J 8K 8L 8M 8N", "Japan", "AS"},
    {"HL DS", "South Korea", "AS"},
    {"BY BA BD BG BH BI", "China", "AS"},
    {"BV", "Taiwan", "AS"},
    {"VU", "India", "AS"},
    {"HS", "Thailand", "AS"},
    {"YB YC YD", "Indonesia", "OC"},
    {"DU", "Philippines", "OC"},
    {"VK AX", "Australia", "OC"},
    {"ZL", "New Zealand", "OC"},
    {"PY PP PQ PR PS PT PU PV PW PX", "Brazil", "SA"},
    {"LU LO LW", "Argentina", "SA"},
    {"CE CA CB CC CD XQ", "Chile", "SA"},
    {"YV", "Venezuela", "SA"},
    {"HK", "Colombia", "SA"},
    {"ZS ZR ZT ZU", "South Africa", "AF"},
    {"SU", "Egypt", "AF"},
    {"CN", "Morocco", "AF"},
    {"5Z", "Kenya", "AF"},
    {"5N", "Nigeria", "AF"},
};

const std::map<std::string, CallInfo>& table() {
    static std::map<std::string, CallInfo> t;
    if (t.empty()) {
        for (const Row& r : kRows) {
            std::istringstream ss(r.prefixes);
            std::string p;
            while (ss >> p) t[p] = CallInfo{r.dxcc, r.continent};
        }
    }
    return t;
}

}  // namespace

std::string callPrefix(const std::string& call) {
    size_t last = std::string::npos;
    for (size_t i = 0; i < call.size(); ++i)
        if (std::isdigit(static_cast<unsigned char>(call[i]))) last = i;
    if (last == std::string::npos) return call;  // no digit at all, take what we have
    return call.substr(0, last + 1);
}

CallInfo lookupCall(const std::string& call) {
    const auto& t = table();
    size_t maxLen = call.size() < 4 ? call.size() : 4;
    for (size_t n = maxLen; n >= 1; --n) {
        auto it = t.find(call.substr(0, n));
        if (it != t.end()) return it->second;
    }
    return CallInfo();
}

}  // namespace qs
