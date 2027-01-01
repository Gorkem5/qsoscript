#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

#include "cabrillo.hpp"
#include "checker.hpp"
#include "engine.hpp"
#include "program.hpp"
#include "report.hpp"
#include "version.hpp"

using namespace qs;

static void usage(std::ostream& o) {
    o << "qsoscript " << version() << "\n"
      << "usage:\n"
      << "  qsoscript run <rules> <log.cbr> [-v] [--csv out.csv]\n"
      << "  qsoscript explain <rules> <log.cbr> <qso-number>\n"
      << "  qsoscript check <rules>\n"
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

static bool loadRules(const std::string& path, Program& prog) {
    std::string src;
    if (!readFile(path, src)) {
        std::cerr << "cannot read " << path << "\n";
        return false;
    }
    try {
        prog = parseProgram(src);
    } catch (const Error& e) {
        std::cerr << path << ":" << e.line << ": " << e.what() << "\n";
        return false;
    }
    return true;
}

static bool loadLog(const std::string& path, const Program& prog, CabrilloLog& log) {
    std::ifstream f(path);
    if (!f) {
        std::cerr << "cannot read " << path << "\n";
        return false;
    }
    log = readCabrillo(f, prog.exchange.size());
    for (auto& w : log.warnings) std::cerr << "warning: " << w << "\n";
    return true;
}

static int cmdRun(const std::vector<std::string>& args) {
    std::vector<std::string> files;
    bool verbose = false;
    std::string csvPath;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (a == "-v" || a == "--verbose") verbose = true;
        else if (a == "--csv") {
            if (i + 1 >= args.size()) {
                std::cerr << "--csv needs a file name\n";
                return 2;
            }
            csvPath = args[++i];
        } else if (!a.empty() && a[0] == '-') {
            std::cerr << "unknown option " << a << "\n";
            return 2;
        } else files.push_back(a);
    }
    if (files.size() != 2) {
        usage(std::cerr);
        return 2;
    }
    Program prog;
    CabrilloLog log;
    if (!loadRules(files[0], prog) || !loadLog(files[1], prog, log)) return 1;
    try {
        Result res = runContest(prog, log);
        printReport(std::cout, res, verbose);
        if (!csvPath.empty()) {
            std::ofstream cf(csvPath);
            if (!cf) {
                std::cerr << "cannot write " << csvPath << "\n";
                return 1;
            }
            writeCsv(cf, res);
        }
    } catch (const Error& e) {
        std::cerr << files[0] << ":" << e.line << ": " << e.what() << "\n";
        return 1;
    }
    return 0;
}

static int cmdCheck(const std::vector<std::string>& args) {
    if (args.size() != 1) {
        usage(std::cerr);
        return 2;
    }
    Program prog;
    if (!loadRules(args[0], prog)) return 1;
    auto diags = checkProgram(prog);
    int errors = 0;
    for (auto& d : diags) {
        std::cerr << args[0];
        if (d.line > 0) std::cerr << ":" << d.line;
        std::cerr << ": " << (d.isError ? "error" : "warning") << ": " << d.message << "\n";
        if (d.isError) ++errors;
    }
    if (errors) {
        std::cerr << errors << " error(s)\n";
        return 1;
    }
    std::cout << args[0] << ": ok";
    if (!diags.empty()) std::cout << " (" << diags.size() << " warning(s))";
    std::cout << "\n";
    return 0;
}

static int cmdExplain(const std::vector<std::string>& args) {
    if (args.size() != 3) {
        usage(std::cerr);
        return 2;
    }
    char* end = nullptr;
    long n = std::strtol(args[2].c_str(), &end, 10);
    if (end == args[2].c_str() || *end != '\0' || n < 1) {
        std::cerr << "'" << args[2] << "' is not a QSO number (1 or more)\n";
        return 2;
    }
    Program prog;
    CabrilloLog log;
    if (!loadRules(args[0], prog) || !loadLog(args[1], prog, log)) return 1;
    if (static_cast<size_t>(n) > log.qsos.size()) {
        std::cerr << "the log only has " << log.qsos.size() << " QSO lines\n";
        return 1;
    }
    try {
        RunOptions opt;
        opt.trace = true;
        opt.onlyQso = static_cast<int>(n);
        Result res = runContest(prog, log, opt);
        printExplain(std::cout, res.qsos[static_cast<size_t>(n) - 1]);
    } catch (const Error& e) {
        std::cerr << args[0] << ":" << e.line << ": " << e.what() << "\n";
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
    if (cmd == "explain") return cmdExplain(args);
    if (cmd == "check") return cmdCheck(args);
    if (cmd == "-h" || cmd == "--help") {
        usage(std::cout);
        return 0;
    }
    std::cerr << "unknown command '" << cmd << "'\n";
    usage(std::cerr);
    return 2;
}
