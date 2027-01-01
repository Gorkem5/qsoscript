#pragma once

#include <string>
#include <vector>

#include "program.hpp"

namespace qs {

struct Diagnostic {
    int line = 0;
    bool isError = true;  // false = warning
    std::string message;
};

// static checks on a parsed rules file, no log needed
std::vector<Diagnostic> checkProgram(const Program& prog);

}  // namespace qs
