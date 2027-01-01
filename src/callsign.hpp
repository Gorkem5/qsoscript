#pragma once

#include <string>

namespace qs {

struct CallInfo {
    std::string dxcc;       // "" when the prefix is not in the built-in table
    std::string continent;  // NA SA EU AF AS OC, "" when unknown
};

// WPX-style prefix: everything up to and including the last digit (W1AW -> W1)
std::string callPrefix(const std::string& call);

// longest-prefix lookup in the small built-in table (see callsign.cpp)
CallInfo lookupCall(const std::string& call);

}  // namespace qs
