#pragma once

#include <cstring>
#include <fstream>
#include <string>

#include "MemoryRiver.hpp"
#include "Records.hpp"

class TradeLog {
private:
    std::string file_name;
    MemoryRiver<Trade> file;
    long long total_expense = 0;
    long long total_income = 0;
    int count = 0;
    void Append(const char* isbn, int quantity, long long amount, char type) {
        if (type == 'S') total_income += amount;
        else total_expense += amount;

        Trade t{};
        std::strcpy(t.isbn, isbn);
        t.quantity = quantity;
        t.amount = amount;
        t.type = type;
        t.income = total_income;
        t.expense = total_expense;
        file.write(t);
        ++count;
    }

public:
    explicit TradeLog(const string& fn) : file_name(fn), file(fn) {}
    void Open(){
        std::ifstream f(file_name, std::ios::ate | std::ios::binary);
        long long size = 0;
        if(f.is_open()) size = f.tellg();

        if(size < 8){
            file.initialise();
            count = 0;
            total_income = 0;
            total_expense = 0;
            return;
        }

        count = static_cast<int>((size - 8) / sizeof(Trade));
        if (count > 0) {
            Trade t{};
            file.read(t, 8 + (count - 1) * static_cast<int>(sizeof(Trade)));
            total_income = t.income;
            total_expense = t.expense;
        }
        else {
            total_income = 0;
            total_expense = 0;
        }
    }

    void Close() {}

    void AppendSale(const char* isbn, int quantity, long long amount) {
        Append(isbn, quantity, amount, 'S');
    }

    void AppendPurchase(const char* isbn, int quantity, long long amount) {
        Append(isbn, quantity, amount, 'I');
    }

    int Count() const { return count; }

    long long TotalIncome() const { return total_income; }

    long long TotalExpense() const { return total_expense; }

    std::vector<Trade> All() {
        std::vector<Trade> res;
        for (int i = 0; i < count; i++) {
            Trade t{};
            file.read(t, 8 + i * static_cast<int>(sizeof(Trade)));
            res.push_back(t);
        }
        return res;
    }

    bool LastN(int n, long long& in, long long& out) {
        if (n < 0 || n > count) return false;
        if (n == 0) {
            in = 0;
            out = 0;
            return true;
        }

        long long prev_income = 0;
        long long prev_expense = 0;
        if (count - n > 0) {
            Trade t{};
            int idx = count - n - 1;
            file.read(t, 8 + idx * static_cast<int>(sizeof(Trade)));
            prev_income = t.income;
            prev_expense = t.expense;
        }
        in = total_income - prev_income;
        out = total_expense - prev_expense;
        return true;
    }
};