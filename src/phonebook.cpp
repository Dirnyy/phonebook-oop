#include "phonebook.h"
#include <algorithm>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

PhoneBook::PhoneBook(Storage& storage) : storage(storage), data(storage.load())
{
}

const std::vector<Contact>& PhoneBook::list() const
{
    return data.contacts;
}

void PhoneBook::reload()
{
    data = storage.load();
}

size_t PhoneBook::findIndex(long long id) const
{
    for (size_t i = 0; i < data.contacts.size(); ++i) {
        if (data.contacts[i].id == id)
            return i;
    }
    throw std::invalid_argument("Контакт с таким ID не найден.");
}

Contact PhoneBook::get(long long id) const
{
    return data.contacts[findIndex(id)];
}

void PhoneBook::save(BookData& changes, long long changedId)
{
    // Если запись не удалась, в памяти останется прежний список.
    storage.save(changes, changedId);
    std::swap(data, changes);
}

long long PhoneBook::add(Contact contact)
{
    checkContact(contact);
    if (data.nextId == std::numeric_limits<long long>::max())
        throw std::overflow_error("Закончились свободные ID.");

    BookData changes = data;
    contact.id = changes.nextId++;
    contact.version = 1;
    changes.contacts.push_back(contact);
    save(changes, contact.id);
    return contact.id;
}

void PhoneBook::edit(Contact contact)
{
    size_t index = findIndex(contact.id);
    checkContact(contact);
    if (contact.version != data.contacts[index].version)
        throw std::invalid_argument("Контакт уже изменён. Откройте его заново.");
    if (contact.version == std::numeric_limits<long long>::max())
        throw std::overflow_error("Достигнут предел версий.");

    BookData changes = data;
    ++contact.version;
    changes.contacts[index] = contact;
    save(changes, contact.id);
}

void PhoneBook::remove(long long id)
{
    size_t index = findIndex(id);
    BookData changes = data;
    changes.contacts.erase(changes.contacts.begin() + index);
    save(changes, id);
}

std::vector<Contact> PhoneBook::search(const std::string& query, Field field, bool descending) const
{
    std::istringstream input(query);
    std::vector<std::wstring> words;
    std::string word;
    while (input >> word)
        words.push_back(lower(word));

    std::vector<Contact> result;
    for (const Contact& contact : data.contacts) {
        std::wstring text;
        for (size_t i = 0; i < fieldNames.size(); ++i) {
            text += lower(fieldValue(contact, static_cast<Field>(i)));
            text += L' ';
        }

        // Каждое слово должно встретиться хотя бы в одном поле.
        bool found = true;
        for (const auto& part : words) {
            if (text.find(part) == std::wstring::npos) {
                found = false;
                break;
            }
        }
        if (found)
            result.push_back(contact);
    }

    std::sort(result.begin(), result.end(), [field, descending](const Contact& a, const Contact& b) {
        if (field == Field::Id)
            return descending ? a.id > b.id : a.id < b.id;
        if (field == Field::BirthDate && a.birthDate != b.birthDate)
            return descending ? a.birthDate > b.birthDate : a.birthDate < b.birthDate;
        auto left = lower(fieldValue(a, field));
        auto right = lower(fieldValue(b, field));
        if (left == right)
            return a.id < b.id;
        return descending ? left > right : left < right;
    });
    return result;
}
