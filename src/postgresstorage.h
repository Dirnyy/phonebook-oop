#pragma once

#include "storage.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

class PostgresStorage : public Storage {
public:
    explicit PostgresStorage(const QString& connectionName = "phonebook");
    ~PostgresStorage() override;
    PostgresStorage(const PostgresStorage&) = delete;
    PostgresStorage& operator=(const PostgresStorage&) = delete;

    BookData load() override;
    void save(const BookData& data, long long changedId) override;

private:
    QSqlDatabase db;
    long long revision = 0;
    QSqlQuery execute(const QString& sql, const QVariantList& values = {});
    void writeContact(const Contact& contact);
};
