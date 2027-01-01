#pragma once

#include <ostream>

#include "engine.hpp"

namespace qs {

void printReport(std::ostream& out, const Result& r, bool verbose);

// one row per QSO line: number,date,time,band,mode,call,status,points,new_mults,reason
void writeCsv(std::ostream& out, const Result& r);

// one QSO with its variables and the trace of what the rules did (needs RunOptions::trace)
void printExplain(std::ostream& out, const QsoResult& q);

}  // namespace qs
