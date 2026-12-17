#pragma once

#include <string>
#include <vector>

struct Phone {
    std::string type;
    std::string number;
};

struct Contact {
    long long id = 0;
    long long version = 1;
    std::string surname;
    std::string name;
    std::string patronymic;
    std::string address;
    std::string birthDate; // Внутри программы и в файле хранится ГГГГ-ММ-ДД.
    std::string email;
    std::vector<Phone> phones;
};

enum class Field { Id, Surname, Name, Patronymic, Address, BirthDate, Email, Phones };

extern const std::vector<std::string> phoneTypes;
extern const std::vector<std::string> fieldNames;

std::string trim(const std::string& value);
std::wstring lower(const std::string& value);
std::string parseBirthDate(const std::string& input);
void checkContact(Contact& contact);
std::string fieldValue(const Contact& contact, Field field);
