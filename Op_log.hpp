#pragma once

#include <cstring>
#include <fstream>
#include <string>
#include <vector>

#include "MemoryRiver.hpp"

struct OpRecord {
    char account[31];    
    int privilege;
    char command[11];    
    char detail[101];    
};

class OpLog {
private:
    std::string file_name;
    MemoryRiver<OpRecord> file;
    int count = 0;

public:
    explicit OpLog(const std::string& fn) : file_name(fn), file(fn) {}

    void Open() {
        std::ifstream f(file_name, std::ios::binary | std::ios::ate);
        long long size = 0;
        if (f.is_open()) size = f.tellg();

        if (size < 8) {
            file.initialise();
            count = 0;
            return;
        }
        count = static_cast<int>((size - 8) / sizeof(OpRecord));
    }

    void Close() {}

    int Count() const { return count; }

    void Append(const char* account, int privilege,
                const char* command, const char* detail) {
        OpRecord r{};
        std::strncpy(r.account, account, 30);
        r.privilege = privilege;
        std::strncpy(r.command, command, 10);
        std::strncpy(r.detail, detail, 100);
        file.write(r);
        ++count;
    }

    std::vector<OpRecord> All() {
        std::vector<OpRecord> res;
        for (int i = 0; i < count; i++) {
            OpRecord r{};
            file.read(r, 8 + i * static_cast<int>(sizeof(OpRecord)));
            res.push_back(r);
        }
        return res;
    }
};