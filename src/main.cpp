#include <fstream>
#include <iostream>
#include <sstream>

#include "cabrillo.hpp"
#include "engine.hpp"
#include "program.hpp"
#include "report.hpp"
#include "version.hpp"

using namespace qs;

static void usage(std::ostream& o) {
    o << "qsoscript " << version() << "\n"
      << "usage:\n"
      << "  qsoscript run <rules> <log.cbr> [-v]\n"
      << "  qsoscript --version\n";
}

static bool readFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

static int cmdRun(const std::vector<std::string>& args) {
    std::vector<std::string> files;
    bool verbose = false;
    for (auto& a : args) {
        if (a == "-v" || a == "--verbose") verbose = true;
        else if (!a.empty() && a[0] == '-') {
            std::cerr << "unknown option " << a << "\n";
            return 2;
        } else files.push_back(a);
    }
    if (files.size() != 2) {
        usage(std::cerr);
        return 2;
    }
    std::string rulesSrc;
    if (!readFile(files[0], rulesSrc)) {
        std::cerr << "cannot read " << files[0] << "\n";
        return 1;
    }
    Program prog;
    try {
        prog = parseProgram(rulesSrc);
    } catch (const Error& e) {
        std::cerr << files[0] << ":" << e.line << ": " << e.what() << "\n";
        return 1;
    }
    std::ifstream logf(files[1]);
    if (!logf) {
        std::cerr << "cannot read " << files[1] << "\n";
        return 1;
    }
    CabrilloLog log = readCabrillo(logf, prog.exchange.size());
    for (auto& w : log.warnings) std::cerr << "warning: " << w << "\n";
    try {
        Result res = runContest(prog, log);
        printReport(std::cout, res, verbose);
    } catch (const Error& e) {
        std::cerr << files[0] << ":" << e.line << ": " << e.what() << "\n";
        return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) {
        usage(std::cerr);
        return 2;
    }
    std::string cmd = args[0];
    args.erase(args.begin());
    if (cmd == "--version") {
        std::cout << version() << "\n";
        return 0;
    }
    if (cmd == "run") return cmdRun(args);
    if (cmd == "-h" || cmd == "--help") {
        usage(std::cout);
        return 0;
    }
    std::cerr << "unknown command '" << cmd << "'\n";
    usage(std::cerr);
    return 2;
}
