#pragma once
#include <cstring>
#include <string>
#include <vector>

struct Account {
    char id[31];
    char pwd[31];
    char name[31];
    int privilege;
};

struct AccountCmp {
    static bool Less(const Account& a, const Account& b){
        return std::memcmp(a.id, b.id, sizeof(a.id)) < 0;
    }
    static bool KeyLess(const Account& a, const Account& b){
        return std::memcmp(a.id, b.id, sizeof(a.id)) < 0;
    }
};

inline Account MakeAccount(const char* id, const char* pwd, const char* name, int privilege){
    Account a{};
    std::strcpy(a.id, id);
    std::strcpy(a.pwd, pwd);
    std::strcpy(a.name, name);
    a.privilege = privilege;
    return a;
}

inline Account AccountKey(const char* id) { return MakeAccount(id, "", "", 0); }

struct Book {
    char isbn[21];
    char name[61];
    char author[61];
    char keyword[61];
    long long price;
    long long stock;
};

struct BookCmp {
    static bool Less(const Book& a, const Book& b) {
        return std::memcmp(a.isbn, b.isbn, sizeof(a.isbn)) < 0;
    }
    static bool KeyLess(const Book& a, const Book& b) {
        return std::memcmp(a.isbn, b.isbn, sizeof(a.isbn)) < 0;
    }
};

inline Book MakeBook(const char* isbn, const char* name, const char* author, const char* keyword, long long price, int stock) {
    Book b{};
    std::strcpy(b.isbn, isbn);
    std::strcpy(b.name, name);
    std::strcpy(b.author, author);
    std::strcpy(b.keyword, keyword);
    b.price = price;
    b.stock = stock;
    return b;
}

inline Book BookKey(const char* isbn) { return MakeBook(isbn, "", "", "", 0, 0); }

struct IdxEntry {
    char key[61];
    char isbn[21];
};

struct IdxCmp {
    static bool Less(const IdxEntry& a, const IdxEntry& b) {
        int c = std::memcmp(a.key, b.key, sizeof(a.key));
        if (c != 0) return c < 0;
        return std::memcmp(a.isbn, b.isbn, sizeof(a.isbn)) < 0;
    }
    static bool KeyLess(const IdxEntry& a, const IdxEntry& b) {
        return std::memcmp(a.key, b.key, sizeof(a.key)) < 0;
    }
};

inline IdxEntry MakeIdx(const char* key, const char* isbn) {
    IdxEntry e{};
    std::strcpy(e.key, key);
    std::strcpy(e.isbn, isbn);
    return e;
}

inline IdxEntry IdxKey(const char* key) { return MakeIdx(key, ""); }

struct Trade {
    long long income;
    long long expense;
    char isbn[21];
    int quantity;
    long long amount;
    char type;
};

inline bool ParseMoney(const char* s, long long& res) {
    if(std::strlen(s) > 13) return false;
    long long yuan = 0;
    long long cent = 0;
    int i = 0;
    int digit = 0;
    while (s[i] >= '0' && s[i] <= '9') {
        yuan = yuan * 10 + (s[i] - '0');
        ++i;
        ++digit;
    }
    if(digit == 0) return false;

    if (s[i] == '.') {
        ++i;
        digit = 0;
        while (s[i] >= '0' && s[i] <= '9') {
            cent = cent * 10 + (s[i] - '0');
            ++i;
            ++digit;
        }
        if(digit == 0 or digit > 2) return false;
        if(digit == 1) cent *= 10;
    }

    if(s[i] != '\0') return false;
    res = yuan * 100 + cent;
    return true;
}

inline std::string MoneyStr(long long cents) {
    std::string s;
    if (cents < 0) {
        s.push_back('-');
        cents = -cents;
    }
    s += std::to_string(cents / 100);
    s.push_back('.');
    int c = static_cast<int>(cents % 100);
    s.push_back(static_cast<char>('0' + c / 10));
    s.push_back(static_cast<char>('0' + c % 10));
    return s;
}

inline std::vector<std::string> SplitKeyword(const char* keyword) {
    std::vector<std::string> out;
    std::string cur;
    for (int i = 0; keyword[i] != '\0'; ++i) {
        if (keyword[i] == '|') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(keyword[i]);
        }
    }
    out.push_back(cur);
    return out;
}