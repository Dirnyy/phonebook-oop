#include "postgresstorage.h"
#include <QSqlError>
#include <stdexcept>

PostgresStorage::PostgresStorage(const QString& connectionName)
{
    if (!QSqlDatabase::isDriverAvailable("QPSQL"))
        throw std::runtime_error("Установите драйвер PostgreSQL для Qt 5 (libqt5sql5-psql).");

    db = QSqlDatabase::addDatabase("QPSQL", connectionName);
    db.setDatabaseName(qEnvironmentVariable("PGDATABASE", "phonebook"));
    if (!db.open())
        throw std::runtime_error(db.lastError().text().toStdString());

    execute(R"(CREATE TABLE IF NOT EXISTS oop_book (
        id integer PRIMARY KEY CHECK (id = 1),
        next_id bigint NOT NULL, revision bigint NOT NULL
    ))");
    execute("INSERT INTO oop_book VALUES (1, 1, 0) ON CONFLICT (id) DO NOTHING");

    execute(R"(CREATE TABLE IF NOT EXISTS oop_contacts (
        id bigint PRIMARY KEY, version bigint NOT NULL,
        surname text NOT NULL, name text NOT NULL, patronymic text NOT NULL,
        address text NOT NULL, birth_date date, email text NOT NULL
    ))");
    execute(R"(CREATE TABLE IF NOT EXISTS oop_phones (
        contact_id bigint REFERENCES oop_contacts(id) ON DELETE CASCADE,
        position integer, type text NOT NULL, number text NOT NULL,
        PRIMARY KEY (contact_id, position)
    ))");
}

PostgresStorage::~PostgresStorage()
{
    QString name = db.connectionName();
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(name);
}

QSqlQuery PostgresStorage::execute(const QString& sql, const QVariantList& values)
{
    QSqlQuery query(db);
    if (values.empty()) {
        if (!query.exec(sql))
            throw std::runtime_error(query.lastError().text().toStdString());
    } else {
        if (!query.prepare(sql))
            throw std::runtime_error(query.lastError().text().toStdString());
        for (const auto& value : values)
            query.addBindValue(value);
        if (!query.exec())
            throw std::runtime_error(query.lastError().text().toStdString());
    }
    return query;
}

BookData PostgresStorage::load()
{
    // LEFT JOIN возвращает счётчик ID даже для пустого справочника.
    QSqlQuery rows = execute(R"(
        SELECT b.next_id, b.revision, c.id, c.version, c.surname, c.name,
               c.patronymic, c.address, to_char(c.birth_date, 'YYYY-MM-DD'),
               c.email, p.type, p.number
        FROM oop_book b
        LEFT JOIN oop_contacts c ON true
        LEFT JOIN oop_phones p ON c.id = p.contact_id
        WHERE b.id = 1
        ORDER BY c.id, p.position
    )");
    if (!rows.next())
        throw std::runtime_error("Не удалось прочитать данные справочника.");

    BookData data;
    data.nextId = rows.value(0).toLongLong();
    long long currentRevision = rows.value(1).toLongLong();
    do {
        if (rows.isNull(2))
            break;
        long long id = rows.value(2).toLongLong();
        if (data.contacts.empty() || data.contacts.back().id != id) {
            Contact contact;
            contact.id = id;
            contact.version = rows.value(3).toLongLong();
            contact.surname = rows.value(4).toString().toStdString();
            contact.name = rows.value(5).toString().toStdString();
            contact.patronymic = rows.value(6).toString().toStdString();
            contact.address = rows.value(7).toString().toStdString();
            contact.birthDate = rows.value(8).toString().toStdString();
            contact.email = rows.value(9).toString().toStdString();
            data.contacts.push_back(contact);
        }
        if (!rows.isNull(10)) {
            Phone phone;
            phone.type = rows.value(10).toString().toStdString();
            phone.number = rows.value(11).toString().toStdString();
            data.contacts.back().phones.push_back(phone);
        }
    } while (rows.next());

    if (rows.lastError().isValid())
        throw std::runtime_error(rows.lastError().text().toStdString());
    for (auto& contact : data.contacts)
        checkContact(contact);

    revision = currentRevision;
    return data;
}

void PostgresStorage::writeContact(const Contact& contact)
{
    execute(R"(
        INSERT INTO oop_contacts (id, version, surname, name, patronymic, address, birth_date, email)
        VALUES (?, ?, ?, ?, ?, ?, NULLIF(?, '')::date, ?)
        ON CONFLICT (id) DO UPDATE SET
            version = excluded.version, surname = excluded.surname, name = excluded.name,
            patronymic = excluded.patronymic, address = excluded.address,
            birth_date = excluded.birth_date, email = excluded.email
    )", {contact.id, contact.version, QString::fromStdString(contact.surname),
         QString::fromStdString(contact.name), QString::fromStdString(contact.patronymic),
         QString::fromStdString(contact.address), QString::fromStdString(contact.birthDate),
         QString::fromStdString(contact.email)});

    execute("DELETE FROM oop_phones WHERE contact_id = ?", {contact.id});
    int position = 0;
    for (const Phone& phone : contact.phones) {
        execute("INSERT INTO oop_phones (contact_id, position, type, number) VALUES (?, ?, ?, ?)",
                {contact.id, position, QString::fromStdString(phone.type), QString::fromStdString(phone.number)});
        ++position;
    }
}

void PostgresStorage::save(const BookData& data, long long changedId)
{
    if (!db.transaction())
        throw std::runtime_error(db.lastError().text().toStdString());
    try {
        // Если из другого окна уже внесли изменения, сначала нужно перечитать список.
        auto result = execute("UPDATE oop_book SET next_id = ?, revision = revision + 1 "
                              "WHERE id = 1 AND revision = ?", {data.nextId, revision});
        if (result.numRowsAffected() != 1)
            throw std::runtime_error("Справочник изменился. Закройте форму и нажмите «Обновить».");

        bool found = false;
        for (const Contact& contact : data.contacts) {
            if (contact.id == changedId) {
                writeContact(contact);
                found = true;
                break;
            }
        }
        if (!found)
            execute("DELETE FROM oop_contacts WHERE id = ?", {changedId});

        if (!db.commit())
            throw std::runtime_error(db.lastError().text().toStdString());
        ++revision;
    } catch (...) {
        db.rollback();
        throw;
    }
}
