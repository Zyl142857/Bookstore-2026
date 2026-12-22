#pragma once

#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "Account_store.hpp"
#include "Book_store.hpp"
#include "Trade_log.hpp"
#include "Records.hpp"

using std::string;
using std::vector;

struct Session {
    char account_id[31];
    int privilege;
    char selected_isbn[21];
};

class Interpreter {
private:
    AccountStore accounts;
    BookStore books;
    TradeLog trades;
    std::vector<Session> stack;

    static vector<string> Tokenize(const string& line){
        vector<string> res;
        string cur;
        bool in_quote = false;
        bool new_token = false;
        for(size_t i = 0; i < line.size(); i++){
            char c = line[i];
            if(c == '"'){
                in_quote = !in_quote;
                new_token = true;
                continue;
            }
            if(c == ' ' and !in_quote){
                if(new_token){
                    res.push_back(cur);
                    cur.clear();
                    new_token = false;
                }
                continue;
            }
            cur.push_back(c);
            new_token = true;
        }
        if(new_token) res.push_back(cur);
        return res;
    }

    static bool SplitKey(const string& s, string& key, string& value) {
        if (s.empty() || s[0] != '-') return false;
        size_t p = s.find('=');
        if (p == string::npos) return false;
        key = s.substr(1, p - 1);
        value = s.substr(p + 1);
        return true;
    }

    static bool ValidID(const string& s){
        if(s.size() > 30) return false;
        for(int i = 0; i < s.size(); i++){
            if(!(s[i] >= '0' and s[i] <= '9') and !(s[i] >= 'a' and s[i] <= 'z') and !(s[i] >= 'A' and s[i] <= 'Z') and s[i] != '_'){
                return false;
            }
        }
        return true;
    }

    static bool ValidKeyword(const string& kw, bool single) {
        if (!ValidPrintable(kw, 60, false)) return false;
        if (single) {
            return kw.find('|') == string::npos;
        }
        vector<string> parts = SplitKeyword(kw.c_str());
        for (size_t i = 0; i < parts.size(); i++) {
            if (parts[i].empty()) return false;
            for (size_t j = i + 1; j < parts.size(); j++) {
                if (parts[i] == parts[j]) return false;
            }
        }
        return true;
    }

    static bool ValidPrintable(const string& s, int max_len, bool allow_quote) {
        if (s.size() > max_len) return false;
        for (size_t i = 0; i < s.size(); i++) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c < 32 || c > 126) return false;
            if (!allow_quote && c == '"') return false;
        }
        return true;
    }

    static bool TransCount(const string& s, int& out) {
        if (s.empty() || s.size() > 10) return false;
        long long v = 0;
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] < '0' || s[i] > '9') return false;
            v = v * 10 + (s[i] - '0');
        }
        if (v > 2147483647LL) return false;
        out = static_cast<int>(v);
        return true;
    }

    int CurrentPrivilege() {
        if (stack.empty()) return 0;
        return stack.back().privilege;
    }

    void PushSession(const char* id, int privilege) {
        Session s{};
        std::strcpy(s.account_id, id);
        s.privilege = privilege;
        s.selected_isbn[0] = '\0';
        stack.push_back(s);
    }

    static void Invalid() {
        std::cout << "Invalid\n";
    }

    void CmdRegister(const vector<string>& s) {
        if(s.size() != 4) {Invalid(); return;}
        if(!ValidID(s[1]) or !ValidID(s[2]) or !ValidPrintable(s[3], 30, true)) {Invalid(); return;}
        if(!accounts.Register(s[1].c_str(), s[2].c_str(), s[3].c_str())) {Invalid(); return;}
    }

    void CmdSu(const vector<string>& s) {
        if (s.size() != 2 and s.size() != 3) {Invalid(); return;}
        if(!ValidID(s[1])) {Invalid(); return;}
        vector<Account> a = accounts.Find(s[1].c_str());
        if(a.empty()) {Invalid(); return;}
        if(s.size() == 3){
            if(!ValidID(s[2])) {Invalid(); return;}
            if(std::strcmp(a[0].pwd, s[2].c_str()) != 0) {Invalid(); return;}
        } else {
            if(CurrentPrivilege() <= a[0].privilege) {Invalid(); return;}
        }
        PushSession(s[1].c_str(), a[0].privilege);
    }

    void CmdLogout(const vector<string>& s) {
        if(s.size() != 1) {Invalid(); return;}
        if(stack.empty()) {Invalid(); return;}
        stack.pop_back();
    }

    void CmdPasswd(const vector<string>& s) {
        if (CurrentPrivilege() < 1) {Invalid(); return;}
        if(s.size() != 3 and s.size() != 4) {Invalid(); return;}
        if(!ValidID(s[1])) {Invalid(); return;}
        const char* oldpwd = nullptr;
        const char* newpwd = nullptr;
        if(s.size() == 4){
            if(!ValidID(s[2]) or !ValidID(s[3])) {Invalid(); return;}
            oldpwd = s[2].c_str();
            newpwd = s[3].c_str();
        } else {
            if(!ValidID(s[2])) {Invalid(); return;}
            newpwd = s[2].c_str();
        }
        if(!accounts.ChangePassword(s[1].c_str(), oldpwd, newpwd, CurrentPrivilege())) {Invalid(); return;}
    }

    void CmdUseradd(const vector<string>& s) {
        if(CurrentPrivilege() < 3) {Invalid(); return;}
        if(s.size() != 5) {Invalid(); return;}
        if(!ValidID(s[1]) or !ValidID(s[2]) or !ValidPrintable(s[4], 30, true)) {Invalid(); return;}
        if(s[3] != "1" and s[3] != "3") {Invalid(); return;}
        int privilege = s[3][0] - '0';
        if (!accounts.AddUser(s[1].c_str(), s[2].c_str(), privilege, s[4].c_str(),CurrentPrivilege())) {
            Invalid();
        }
    }

    void CmdDelete(const vector<string>& s){
        if(CurrentPrivilege() < 7) {Invalid(); return;}
        if(s.size() != 2) {Invalid(); return;}
        if(!ValidID(s[1])) {Invalid(); return;}
        for (size_t i = 0; i < stack.size(); i++) {
            if (std::strcmp(stack[i].account_id, s[1].c_str()) == 0) {
                Invalid();
                return;
            }
        }
        if(!accounts.RemoveUser(s[1].c_str())) {Invalid();}
    }

    void CmdShowFinance(const vector<string>& s){
        if(CurrentPrivilege() < 7) {Invalid(); return;}
        if(s.size() > 3) {Invalid(); return;}
        if(s.size() == 2) {
            std::cout << "+ " << MoneyStr(trades.TotalIncome())
                      << " - " << MoneyStr(trades.TotalExpense()) << '\n';
            return;
        }
        int count = 0;
        if(!TransCount(s[2], count)) {Invalid(); return;}
        if(count == 0) {std::cout << '\n'; return;}
        if(count > trades.Count()) {Invalid(); return;}
        long long in = 0;
        long long out = 0;
        trades.LastN(count, in, out);
        std::cout << "+ " << MoneyStr(in) << " - " << MoneyStr(out) << '\n';
        return;
    }

    void CmdShow(const vector<string>& s){
        if(s.size() >= 2 and s[1] == "finance"){
            CmdShowFinance(s);
            return;
        }
        if(CurrentPrivilege() < 1) {Invalid(); return;}
        if(s.size() > 2) {Invalid(); return;}
        vector<Book> res;
        if(s.size() == 1) res = books.All();
        else{
            string key;
            string value;
            if(!SplitKey(s[1], key, value)) {Invalid(); return;}
            if(value.empty()) {Invalid(); return;}
            if(key == "ISBN"){
                if (!ValidPrintable(value, 20, true)) { Invalid(); return; }
                res = books.GetByIsbn(value.c_str());
            } else if (key == "name") {
                if (!ValidPrintable(value, 60, false)) { Invalid(); return; }
                res = books.QueryByName(value.c_str());
            } else if (key == "author") {
                if (!ValidPrintable(value, 60, false)) { Invalid(); return; }
                res = books.QueryByAuthor(value.c_str());
            } else if (key == "keyword") {
                if (!ValidKeyword(value, true)) { Invalid(); return; }
                res = books.QueryByKeyword(value.c_str());
            } else {
                Invalid();
                return;
            }
        }
        if (res.empty()) {
            std::cout << '\n';
            return;
        }
        for (size_t i = 0; i < res.size(); i++) {
            const Book& b = res[i];
            std::cout << b.isbn << '\t' << b.name << '\t' << b.author << '\t'
                      << b.keyword << '\t' << MoneyStr(b.price) << '\t' << b.stock << '\n';
        }
    }

    void CmdBuy(const vector<string>& s){
        if(CurrentPrivilege() < 1) {Invalid(); return;}
        if(s.size() != 3) {Invalid(); return;}
        if(!ValidPrintable(s[1], 20, true)) {Invalid(); return;}
        int qty = 0;
        if(!TransCount(s[2], qty)) {Invalid(); return;}
        long long amount = 0;
        if(!books.Buy(s[1].c_str(), qty, amount)) {Invalid(); return;}
        trades.AppendSale(s[1].c_str(), qty, amount);
        std::cout << MoneyStr(amount) << '\n';
    }

    void CmdSelect(const vector<string>& s) {
        if(CurrentPrivilege() < 3) {Invalid(); return;}
        if(s.size() != 2) {Invalid(); return;}
        if(!ValidPrintable(s[1], 20, true)) {Invalid(); return;}
        books.EnsureBook(s[1].c_str());
        std::strcpy(stack.back().selected_isbn, s[1].c_str());
    }

    void CmdModify(const vector<string> s){
        if(CurrentPrivilege() < 3) {Invalid(); return;}
        if(s.size() < 2) {Invalid(); return;}
        if (stack.back().selected_isbn[0] == '\0') {Invalid(); return;}

        const char* isbn = stack.back().selected_isbn;
        vector<Book> r = books.GetByIsbn(isbn);
        if (r.empty()) {Invalid(); return;}

        Book oldBook = r[0];
        Book newBook = oldBook;

        bool seen_isbn = false;
        bool seen_name = false;
        bool seen_author = false;
        bool seen_keyword = false;
        bool seen_price = false;

        for (size_t i = 1; i < s.size(); i++) {
            string key;
            string value;
            if (!SplitKey(s[i], key, value)) { Invalid(); return; }
            if (value.empty()) { Invalid(); return; }

            if (key == "ISBN") {
                if (seen_isbn) { Invalid(); return; }
                seen_isbn = true;
                if (!ValidPrintable(value, 20, true)) { Invalid(); return; }
                if (!books.GetByIsbn(value.c_str()).empty()) { Invalid(); return; }
                std::memset(newBook.isbn, 0, sizeof(newBook.isbn));
                std::strcpy(newBook.isbn, value.c_str());
            } else if (key == "name") {
                if (seen_name) { Invalid(); return; }
                seen_name = true;
                if (!ValidPrintable(value, 60, false)) { Invalid(); return; }
                std::memset(newBook.name, 0, sizeof(newBook.name));
                std::strcpy(newBook.name, value.c_str());
            } else if (key == "author") {
                if (seen_author) { Invalid(); return; }
                seen_author = true;
                if (!ValidPrintable(value, 60, false)) { Invalid(); return; }
                std::memset(newBook.author, 0, sizeof(newBook.author));
                std::strcpy(newBook.author, value.c_str());
            } else if (key == "keyword") {
                if (seen_keyword) { Invalid(); return; }
                seen_keyword = true;
                if (!ValidKeyword(value, false)) { Invalid(); return; }
                std::memset(newBook.keyword, 0, sizeof(newBook.keyword));
                std::strcpy(newBook.keyword, value.c_str());
            } else if (key == "price") {
                if (seen_price) { Invalid(); return; }
                seen_price = true;
                long long price = 0;
                if (!ParseMoney(value.c_str(), price)) { Invalid(); return; }
                newBook.price = price;
            } else {
                Invalid();
                return;
            }
        }

        if (!books.UpdateBook(oldBook, newBook)) { Invalid(); return; }
        if (std::strcmp(oldBook.isbn, newBook.isbn) != 0) {
            for (size_t i = 0; i < stack.size(); i++) {
                if (std::strcmp(stack[i].selected_isbn, oldBook.isbn) == 0) {
                    std::memset(stack[i].selected_isbn, 0, sizeof(stack[i].selected_isbn));
                    std::strcpy(stack[i].selected_isbn, newBook.isbn);
                }
            }
        }
    }

    void CmdImport(const vector<string>& s) {
        if(CurrentPrivilege() < 3) {Invalid(); return;}
        if(s.size() != 3) {Invalid(); return;}
        if(stack.back().selected_isbn[0] == '\0') {Invalid(); return;}
        int qty = 0;
        long long total = 0;
        if(!TransCount(s[1], qty)) {Invalid(); return;}
        if(!ParseMoney(s[2].c_str(), total)) {Invalid(); return;}
        const char* isbn = stack.back().selected_isbn;
        if(!books.Import(isbn, qty, total)) {Invalid(); return;}
        trades.AppendPurchase(isbn, qty, total);
    }

    void CmdLog(const vector<string>& t) {
        if (CurrentPrivilege() < 7) {Invalid(); return;}
        if (t.size() != 1) {Invalid(); return;}
    }

    void CmdReport(const vector<string>& t) {
        if (CurrentPrivilege() < 7) {Invalid(); return;}
        if (t.size() != 2) {Invalid(); return;}

        if (t[1] == "finance") {
        } else if(t[1] == "employee") {
        } else {Invalid();}
    }

public:
    Interpreter()
        : accounts("account_head", "account_body"),
          books("book_head", "book_body",
                "name_head", "name_body",
                "author_head", "author_body",
                "kw_head", "kw_body"),
          trades("trade") {}

    void Open() {
        accounts.Open();
        books.Open();
        trades.Open();
        stack.clear();
    }

    void Close() {
        accounts.Close();
        books.Close();
        trades.Close();
    }

    bool Handle(const string& line) {
        vector<string> t = Tokenize(line);
        if (t.empty()) return true;
        const string& cmd = t[0];
        if (cmd == "quit" || cmd == "exit") {
            if (t.size() != 1) { Invalid(); return true; }
            return false;
        }
        if (cmd == "register") { CmdRegister(t); return true; }
        if (cmd == "su") { CmdSu(t); return true; }
        if (cmd == "logout") { CmdLogout(t); return true; }
        if (cmd == "passwd") { CmdPasswd(t); return true; }
        if (cmd == "useradd") { CmdUseradd(t); return true; }
        if (cmd == "delete") { CmdDelete(t); return true; }
        if (cmd == "show") { CmdShow(t); return true; }
        if (cmd == "buy") { CmdBuy(t); return true; }
        if (cmd == "select") { CmdSelect(t); return true; }
        if (cmd == "modify") { CmdModify(t); return true; }
        if (cmd == "import") { CmdImport(t); return true; }
        if (cmd == "report") { CmdReport(t); return true; }
        if (cmd == "log") { CmdLog(t); return true; }
        Invalid();
        return true;
    }
};