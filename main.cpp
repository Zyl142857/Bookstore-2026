#include <iostream>
#include <string>

#include "Interpreter.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Interpreter it;
    it.Open();

    std::string line;
    while (std::getline(std::cin, line)) {
        if (!it.Handle(line)) break;
    }

    it.Close();
    return 0;
}