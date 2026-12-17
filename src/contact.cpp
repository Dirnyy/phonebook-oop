#include "contact.h"
#include <algorithm>
#include <codecvt>
#include <ctime>
#include <locale>
#include <regex>
#include <stdexcept>

const std::vector<std::string> phoneTypes = {"рабочий", "домашний", "служебный"};
const std::vector<std::string> fieldNames = {
    "ID", "Фамилия", "Имя", "Отчество", "Адрес", "Дата рождения", "Email", "Телефоны"
};

namespace {
const std::locale utf8("C.UTF-8");

// В UTF-8 русская буква занимает несколько байтов.
std::wstring toWide(const std::string& text)
{
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    auto result = converter.from_bytes(text);
    if (converter.converted() != text.size())
        throw std::invalid_argument("Неверная кодировка. Нужен UTF-8.");
    return result;
}

std::wregex namePattern()
{
    std::wregex pattern;
    pattern.imbue(utf8);
    pattern.assign(L"[[:alpha:]]([[:alpha:]0-9 -]*[[:alpha:]0-9])?");
    return pattern;
}

void checkName(std::string& text, const std::string& field, bool optional = false)
{
    text = trim(text);
    if (optional && text.empty())
        return;

    static const std::wregex pattern = namePattern();
    if (!std::regex_match(toWide(text), pattern))
        throw std::invalid_argument("Проверьте поле «" + field + "». Начните с буквы, дефис допустим только внутри.");
}

void checkDate(const std::string& date)
{
    if (date.empty())
        return;

    static const std::regex pattern("[0-9]{4}-[0-9]{2}-[0-9]{2}");
    if (!std::regex_match(date, pattern))
        throw std::invalid_argument("Неверный формат даты рождения в сохранённых данных.");

    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
        days[1] = 29;

    if (year == 0 || month < 1 || month > 12 || day < 1 || day > days[month - 1])
        throw std::invalid_argument("Такой даты нет в календаре.");

    std::time_t now = std::time(nullptr);
    char today[11];
    std::strftime(today, sizeof(today), "%Y-%m-%d", std::localtime(&now));
    if (date >= today)
        throw std::invalid_argument("Дата рождения должна быть раньше сегодняшней.");
}

void checkPhone(Phone& phone)
{
    static const std::regex pattern(
        R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");

    phone.type = trim(phone.type);
    phone.number = trim(phone.number);
    if (std::find(phoneTypes.begin(), phoneTypes.end(), phone.type) == phoneTypes.end())
        throw std::invalid_argument("Неизвестный тип телефона.");
    if (!std::regex_match(phone.number, pattern))
        throw std::invalid_argument("Проверьте номер. Пример: +7(812)123-45-67.");

    std::string digits;
    for (char ch : phone.number) {
        if (ch >= '0' && ch <= '9')
            digits += ch;
    }
    phone.number = "+7" + digits.substr(1);
}
}

std::string trim(const std::string& value)
{
    auto text = toWide(value);
    size_t start = 0;
    size_t end = text.size();
    while (start < end && std::isspace(text[start], utf8))
        ++start;
    while (end > start && std::isspace(text[end - 1], utf8))
        --end;

    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    return converter.to_bytes(text.substr(start, end - start));
}

std::wstring lower(const std::string& value)
{
    auto text = toWide(value);
    for (auto& ch : text)
        ch = std::tolower(ch, utf8);
    return text;
}

std::string parseBirthDate(const std::string& input)
{
    std::string date = trim(input);
    if (date.empty())
        return {};

    if (date.size() == 8) {
        date.insert(4, "-");
        date.insert(2, "-");
    }
    static const std::regex pattern("[0-9]{2}-[0-9]{2}-[0-9]{4}");
    if (!std::regex_match(date, pattern))
        throw std::invalid_argument("Введите дату в формате ДД-ММ-ГГГГ. Пример: 29-02-2000.");

    return date.substr(6, 4) + "-" + date.substr(3, 2) + "-" + date.substr(0, 2);
}

void checkContact(Contact& contact)
{
    checkName(contact.surname, "Фамилия");
    checkName(contact.name, "Имя");
    checkName(contact.patronymic, "Отчество", true);

    contact.address = trim(contact.address);
    static const std::regex controlChars("[[:cntrl:]]");
    if (std::regex_search(contact.address, controlChars))
        throw std::invalid_argument("Введите адрес одной строкой.");

    contact.birthDate = trim(contact.birthDate);
    checkDate(contact.birthDate);

    static const std::regex emailPattern(R"(([A-Za-z0-9]+)[ \t]*@[ \t]*([A-Za-z0-9]+(\.[A-Za-z0-9]+)*))");
    contact.email = trim(contact.email);
    std::smatch parts;
    if (!std::regex_match(contact.email, parts, emailPattern))
        throw std::invalid_argument("Проверьте email. Пример: ivan1@example.ru.");
    contact.email = parts[1].str() + "@" + parts[2].str();

    if (contact.phones.empty())
        throw std::invalid_argument("Нужен хотя бы один телефон.");
    for (auto& phone : contact.phones)
        checkPhone(phone);
}

std::string fieldValue(const Contact& contact, Field field)
{
    switch (field) {
    case Field::Id: return std::to_string(contact.id);
    case Field::Surname: return contact.surname;
    case Field::Name: return contact.name;
    case Field::Patronymic: return contact.patronymic;
    case Field::Address: return contact.address;
    case Field::BirthDate: {
        const auto& date = contact.birthDate;
        if (date.empty())
            return {};
        return date.substr(8, 2) + "-" + date.substr(5, 2) + "-" + date.substr(0, 4);
    }
    case Field::Email: return contact.email;
    case Field::Phones: {
        std::string result;
        for (const Phone& phone : contact.phones) {
            if (!result.empty())
                result += ", ";
            result += phone.type + " " + phone.number;
        }
        return result;
    }
    }
    throw std::invalid_argument("Неизвестное поле.");
}
