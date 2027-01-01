#include <iostream>
#include "version.hpp"

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    std::cout << "qsoscript " << qs::version() << "\n";
    std::cout << "usage: qsoscript <command> ...   (nothing implemented yet)\n";
    return 0;
}
