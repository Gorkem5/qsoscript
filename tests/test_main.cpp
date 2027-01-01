#include "check.hpp"
#include "version.hpp"

TEST(version_is_set) {
    CHECK(std::string(qs::version()).size() > 0);
}

int main() { return qstest::runAll(); }
