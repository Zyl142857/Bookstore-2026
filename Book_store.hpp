#pragma once

#include <cstring>
#include <string>
#include <vector>

#include "BlockList.hpp"
#include "Records.hpp"

class BookStore {
public:
    BookStore(const char* book_head, const char* book_body,
              const char* name_head, const char* name_body,
              const char* author_head, const char* author_body,
              const char* kw_head, const char* kw_body)
            : books(book_head, book_body),
              name_index(name_head, name_body),
              author_index(author_head, author_body),
              kw_index(kw_head, kw_body) {}

    void Open() {
        books.Open();
        name_index.Open();
        author_index.Open();
        kw_index.Open();
    }

    void Close() {
        books.Close();
        name_index.Close();
        author_index.Close();
        kw_index.Close();
    }

    std::vector<Book> GetByIsbn(const char* isbn) { return books.Find(BookKey(isbn)); }
    std::vector<Book> All() { return books.All(); }
    std::vector<Book> QueryByName(const char* name) { return QueryIndex(name_index, name); }
    std::vector<Book> QueryByAuthor(const char* author) { return QueryIndex(author_index, author); }
    std::vector<Book> QueryByKeyword(const char* kw) { return QueryIndex(kw_index, kw); }

    bool EnsureBook(const char* isbn) {
        if (!GetByIsbn(isbn).empty()) return true;
        books.Insert(BookKey(isbn));
        return true;
    }

    bool UpdateBook(const Book& oldBook, const Book& newBook) {
        if (std::strcmp(oldBook.isbn, newBook.isbn) != 0 && !GetByIsbn(newBook.isbn).empty()) {
            return false; 
        }
        RemoveIndexes(oldBook);
        books.Delete(oldBook);
        books.Insert(newBook);
        AddIndexes(newBook);
        return true;
    }

    bool Buy(const char* isbn, int qty, long long& amount) {
        if (qty <= 0) return false;
        std::vector<Book> r = GetByIsbn(isbn);
        if (r.empty()) return false;

        Book b = r[0];
        if(b.stock < qty) return false;
        b.stock -= qty;
        books.Delete(BookKey(isbn));
        books.Insert(b);

        amount = static_cast<long long>(qty) * b.price;
        return true;
    }

    bool Import(const char* isbn, int qty, long long total) {
        if (qty <= 0 || total <= 0) return false;
        std::vector<Book> r = GetByIsbn(isbn);
        if (r.empty()) return false;

        Book b = r[0];
        b.stock += qty;
        books.Delete(BookKey(isbn));
        books.Insert(b);
        return true;
    }

private:
    BlockList<Book, BookCmp> books;
    BlockList<IdxEntry, IdxCmp> name_index;
    BlockList<IdxEntry, IdxCmp> author_index;
    BlockList<IdxEntry, IdxCmp> kw_index;

    std::vector<Book> QueryIndex(BlockList<IdxEntry, IdxCmp>& index, const char* key) {
        std::vector<Book> res;
        std::vector<IdxEntry> v = index.Find(IdxKey(key));
        for (size_t i = 0; i < v.size(); i++) {
            std::vector<Book> r = GetByIsbn(v[i].isbn);
            for (size_t j = 0; j < r.size(); j++) res.push_back(r[j]);
        }
        return res;
    }

    void RemoveIndexes(const Book& b){
        if (b.name[0] != '\0') name_index.Delete(MakeIdx(b.name, b.isbn));
        if (b.author[0] != '\0') author_index.Delete(MakeIdx(b.author, b.isbn));
        if (b.keyword[0] != '\0') {
            std::vector<std::string> kws = SplitKeyword(b.keyword);
            for (size_t i = 0; i < kws.size(); i++) {
                kw_index.Delete(MakeIdx(kws[i].c_str(), b.isbn));
            }
        }
    }

    void AddIndexes(const Book& b){
        if (b.name[0] != '\0') name_index.Insert(MakeIdx(b.name, b.isbn));
        if (b.author[0] != '\0') author_index.Insert(MakeIdx(b.author, b.isbn));
        if (b.keyword[0] != '\0') {
            std::vector<std::string> kws = SplitKeyword(b.keyword);
            for (size_t i = 0; i < kws.size(); i++) {
                kw_index.Insert(MakeIdx(kws[i].c_str(), b.isbn));
            }
        }
    }
};