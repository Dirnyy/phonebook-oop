#pragma once

#include "contact.h"

struct BookData {
    std::vector<Contact> contacts;
    long long nextId = 1;
};

class Storage {
public:
    virtual BookData load() = 0;
    virtual void save(const BookData& data, long long changedId) = 0;
    virtual ~Storage() = default;
};

class FileStorage : public Storage {
public:
    explicit FileStorage(const std::string& path);
    ~FileStorage() override;
    FileStorage(const FileStorage&) = delete;
    FileStorage& operator=(const FileStorage&) = delete;

    BookData load() override;
    void save(const BookData& data, long long) override;

private:
    std::string filename;
    int lockFile;
};
