#pragma once
#include <cstring>
#include <vector>

#include "BlockList.hpp"
#include "records.hpp"

class Accountstore {
private:
    BlockList<Account, AccountCmp> accounts;
public:
    Accountstore(const char* head, const char* body) : accounts(head, body) {}

    void Open(){
        accounts.Open();
        EnsureRoot();
    }

    void EnsureRoot(){
        if(!Find("root").empty()) return;
        accounts.Insert(MakeAccount("root", "sjtu", "root", 7));
    }
    
    std::vector<Account> Find(const char* id) { return accounts.Find(AccountKey(id)); }

    void Close(){
        accounts.Close();
    }

    bool Register(const char* id, const char* pwd, const char* name) {
        if (!Find(id).empty()) return false;
        accounts.Insert(MakeAccount(id, pwd, name, 1));
        return true;
    }

    bool ChangePassword(const char* id, const char* oldPwd, const char* newPwd, int p) {
        std::vector<Account> a = Find(id);
        if(a.empty()) return false;
        if(oldPwd != nullptr){
            if((std::strcmp(a[0].pwd, oldPwd)) != 0) return false;
        } else {
            if(p != 7) return false;
        }
        Account ac = a[0];
        std::strcpy(ac.pwd, newPwd);
        accounts.Delete(a[0]);
        accounts.Insert(ac);
        return true;
    }

    bool AddUser(const char* id, const char* pwd, int p, const char* name, int cp) {
        if (p != 1 && p != 3 && p != 7) return false;
        if (p >= cp) return false;
        if (!Find(id).empty()) return false;
        accounts.Insert(MakeAccount(id, pwd, name, p));
        return true;
    }

    bool RemoveUser(const char* id) {
        if (Find(id).empty()) return false;
        accounts.Delete(AccountKey(id));
        return true;
    }
};