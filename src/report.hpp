#pragma once

#include <ostream>

#include "engine.hpp"

namespace qs {

void printReport(std::ostream& out, const Result& r, bool verbose);

// one QSO with its variables and the trace of what the rules did (needs RunOptions::trace)
void printExplain(std::ostream& out, const QsoResult& q);

}  // namespace qs
