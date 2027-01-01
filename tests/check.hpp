// tiny test harness, no external deps
#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace qstest {

struct Case {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> r;
    return r;
}

inline int& failures() {
    static int f = 0;
    return f;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, fn}); }
};

inline void fail(const char* file, int line, const std::string& msg) {
    ++failures();
    std::cerr << "  FAIL " << file << ":" << line << ": " << msg << "\n";
}

template <class A, class B>
void checkEq(const A& a, const B& b, const char* ea, const char* eb, const char* file, int line) {
    if (!(a == b)) {
        std::ostringstream os;
        os << ea << " == " << eb << "  (got [" << a << "] vs [" << b << "])";
        fail(file, line, os.str());
    }
}

inline int runAll() {
    int bad = 0;
    for (auto& c : registry()) {
        int before = failures();
        try {
            c.fn();
        } catch (const std::exception& e) {
            fail("?", 0, std::string("unexpected exception: ") + e.what());
        }
        if (failures() != before) {
            ++bad;
            std::cerr << "[FAILED] " << c.name << "\n";
        } else {
            std::cout << "[ok] " << c.name << "\n";
        }
    }
    std::cout << registry().size() - bad << "/" << registry().size() << " passed\n";
    return bad == 0 ? 0 : 1;
}

}  // namespace qstest

#define TEST(name)                                                   \
    static void test_##name();                                       \
    static qstest::Registrar reg_##name(#name, test_##name);         \
    static void test_##name()

#define CHECK(cond) \
    do { if (!(cond)) qstest::fail(__FILE__, __LINE__, "CHECK(" #cond ")"); } while (0)
#define CHECK_EQ(a, b) qstest::checkEq((a), (b), #a, #b, __FILE__, __LINE__)
#define CHECK_THROWS(expr)                                                        \
    do {                                                                          \
        bool threw_ = false;                                                      \
        try { expr; } catch (const std::exception&) { threw_ = true; }            \
        if (!threw_) qstest::fail(__FILE__, __LINE__, "expected throw: " #expr);  \
    } while (0)
