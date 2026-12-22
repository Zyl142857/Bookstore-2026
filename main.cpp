#include <iostream>
#include <string>

#include "Interpreter.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    Interpreter it;
    it.Open();

    std::string line;
    char c;
    bool stop = false;
    while (!stop and std::cin.get(c)) {
        if(c == '\n' or c == '\r') {
            if (!it.Handle(line)) stop = true;
            line.clear();
        } else {
            line.push_back(c);
        }
    }
    if(!stop and !line.empty()) it.Handle(line);
    it.Close();
    return 0;
}