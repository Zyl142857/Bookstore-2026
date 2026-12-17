#ifndef BLOCK_LIST_HPP
#define BLOCK_LIST_HPP

#include <fstream>
#include <iostream>
#include <cstring>
#include <string>
#include <vector>
#include "MemoryRiver.hpp"

using std::string;
using std::fstream;
using std::ifstream;
using std::ofstream;

template <class T, class Cmp>

class BlockList{
public:
    static constexpr int BlockBytes = 4096;
    static constexpr int EntryMax = BlockBytes / static_cast<int>(sizeof(T));
    static constexpr int Cap = EntryMax - 1; 

    struct Block {
        T item[EntryMax];
        char rem[BlockBytes - EntryMax * static_cast<int>(sizeof(T))];
    };

    struct Node {
        int id;
        int next;
        int body;
        int count;
        T first;
        T last;
    };

    BlockList(const char* head, const char* body)
        : head_name(head), body_name(body), head_file(head), body_file(body) {}

    void Open(){
        if(Missing(head_name.c_str())) {
            head_file.initialise(head_name);
            head_file.write_info(-1, 1);
        }
        if(Missing(body_name.c_str())) body_file.initialise(body_name);

        head_first = -1;
        head_file.get_info(head_first, 1);

        nodes.clear();
        int off = head_first;
        while(off != -1 and off >= 8){
            Node n;
            head_file.read(n, off);
            n.id = off;
            nodes.push_back(n);
            off = n.next;
        }
    }

    void Close(){
        head_file.write_info(head_first, 1);
    }

    void Insert(const T& it){
        if(nodes.empty()){
            Block b{};
            b.item[0] = it;
            int body_off = body_file.write(b);

            Node n{};
            n.next = -1;
            n.body = body_off;
            n.count = 1;
            n.first = it;
            n.last = it;

            int off = head_file.write(n);
            n.id = off;
            head_file.update(n, off);
            head_first = off;
            nodes.push_back(n);
            return;
        }

        int pos = FindBlock(it);
        Node cur = nodes[pos];

        Block b;
        body_file.read(b, cur.body);
        int k = 0;
        while(k < cur.count and Cmp::Less(b.item[k], it)) k++;
        std::memmove(&b.item[k+1], &b.item[k], (cur.count - k) * sizeof(T));
        b.item[k] = it;
        cur.count ++;
        body_file.update(b, cur.body);

        if(k == 0) cur.first = it;
        if(k == cur.count - 1) cur.last = it;
        nodes[pos] = cur;
        head_file.update(cur, cur.id);

        if(cur.count > Cap) Split(pos);
    }

    bool Delete(const T& it){
        if(nodes.empty()) return false;

        int pos = FindBlock(it);
        Node cur = nodes[pos];

        Block b;
        body_file.read(b, cur.body);
        int k = 0;
        while(k < cur.count and Cmp::Less(b.item[k], it)) k++;
        if(k >= cur.count or Cmp::Less(it, b.item[k])) return false;

        std::memmove(&b.item[k], &b.item[k+1], (cur.count - k - 1) * sizeof(T));
        cur.count--;

        if(cur.count == 0){
            if(pos == 0){
                head_first =  cur.next;
            }
            else{
                nodes[pos - 1].next = cur.next;
                head_file.update(nodes[pos - 1], nodes[pos - 1].id);
            }
            nodes.erase(nodes.begin() + pos);
            return true;
        }

        body_file.update(b, cur.body);
        cur.first = b.item[0];
        cur.last = b.item[cur.count - 1];
        nodes[pos] = cur;
        head_file.update(nodes[pos], nodes[pos].id);

        if(pos + 1 < nodes.size() and cur.count + nodes[pos + 1].count <= Cap){
            Merge(pos);
        }
        return true;
    }

    std::vector<T> Find(const T& probe){
        std::vector<T> res;
        if(nodes.empty()) return res;

        int lo = 0, hi = nodes.size();
        while(lo < hi){
            int mid = (hi + lo) / 2;
            if(Cmp::KeyLess(nodes[mid].last, probe)){
                lo = mid + 1;
            }
            else{
                hi = mid;
            }
        }

        for(int i = lo; i < nodes.size(); i++){
            if(Cmp::KeyLess(probe, nodes[i].first)) break;
            Block b;
            body_file.read(b, nodes[i].body);
            for(int j = 0; j < nodes[i].count; j++){
                if(Cmp::KeyLess(b.item[j], probe)) continue;
                if(Cmp::KeyLess(probe, b.item[j])) return res;
                res.push_back(b.item[j]);
            }
        }
        return res;
    }

    std::vector<T> All() {
        std::vector<T> res;
        for (int i = 0; i < nodes.size(); i++) {
            Block b;
            body_file.read(b, nodes[i].body);
            for (int j = 0; j < nodes[i].count; j++) {
                res.push_back(b.item[j]);
            }
        }
        return res;
    }

private:
    std::string head_name;
    std::string body_name;
    MemoryRiver<Node> head_file;
    MemoryRiver<Block> body_file;
    std::vector<Node> nodes;
    int head_first = -1;

    bool Missing(const char* path) {
        std::ifstream f(path, std::ios::binary | std::ios::ate);
        if (!f.is_open()) return true;
        return f.tellg() <= 0;           
    }

    int FindBlock(const T& it){
        int lo = 0, hi = nodes.size();
        while(lo < hi){
            int mid = (lo + hi) / 2;
            if(Cmp::Less(nodes[mid].last, it)){
                lo = mid + 1;
            }
            else{
                hi = mid;
            }
        }
        if(lo == nodes.size()) lo = nodes.size() - 1;
        return lo;
    }

    void Merge(int pos){
        Node na = nodes[pos];
        Node nb = nodes[pos + 1];

        Block ba, bb;
        body_file.read(ba, na.body);
        body_file.read(bb, nb.body);
        for(int i = 0; i < nb.count; i++){
            ba.item[na.count + i] = bb.item[i];
        }

        na.count += nb.count;
        na.last = nb.last;
        na.next = nb.next;
        body_file.update(ba, na.body);
        nodes[pos] = na;
        head_file.update(na, na.id);

        nodes.erase(nodes.begin() + pos + 1);
    }

    void Split(int pos){
        Node cur = nodes[pos];
        Block b;
        body_file.read(b, cur.body);

        int mid = cur.count / 2;
        int right = cur.count - mid;
        Block rb{};
        for(int i = 0; i < right; i++){
            rb.item[i] = b.item[i + mid];
        }
        int body_off = body_file.write(rb);

        cur.count = mid;
        cur.last = b.item[mid - 1];
        body_file.update(b, cur.body);

        Node n{};
        n.next = cur.next;
        n.body = body_off;
        n.count = right;
        n.first = rb.item[0];
        n.last = rb.item[right - 1];
        int off = head_file.write(n);
        n.id = off;

        cur.next = off;
        nodes[pos] = cur;
        head_file.update(cur,cur.id);
        nodes.insert(nodes.begin() + pos + 1, n);
    }
};

#endif