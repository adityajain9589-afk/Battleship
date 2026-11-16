#include "API.hpp"
#include <exception>
#include <iostream>
int main() {
    try { battleship::runServer(); }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
