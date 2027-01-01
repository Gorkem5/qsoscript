#pragma once

#include <ostream>

#include "engine.hpp"

namespace qs {

void printReport(std::ostream& out, const Result& r, bool verbose);

}  // namespace qs
