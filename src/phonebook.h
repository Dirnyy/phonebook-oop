#pragma once

#include "storage.h"

class PhoneBook {
public:
    explicit PhoneBook(Storage& storage);

    const std::vector<Contact>& list() const;
    void reload();
    Contact get(long long id) const;
    long long add(Contact contact);
    void edit(Contact contact);
    void remove(long long id);
    std::vector<Contact> search(const std::string& query, Field field, bool descending) const;

private:
    Storage& storage;
    BookData data;
    size_t findIndex(long long id) const;
    void save(BookData& changes, long long changedId);
};
