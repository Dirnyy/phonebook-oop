#include "phonebook.h"
#include <iostream>
#include <stdexcept>

namespace {
struct EndOfInput {};

std::string ask(const std::string& prompt)
{
    std::cout << prompt << "> " << std::flush;
    std::string answer;
    if (!std::getline(std::cin, answer))
        throw EndOfInput{};
    return trim(answer);
}

int choice(const std::string& prompt, int last)
{
    while (true) {
        auto text = ask(prompt);
        if (text.size() == 1 && text[0] >= '0' && text[0] <= '0' + last)
            return text[0] - '0';
        std::cout << "Введите номер пункта от 0 до " << last << ".\n";
    }
}

Contact chooseContact(const PhoneBook& book)
{
    auto id = ask("ID контакта");
    if (id.empty() || id.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("ID должен быть целым числом.");
    try {
        return book.get(std::stoll(id));
    } catch (const std::out_of_range&) {
        throw std::invalid_argument("Слишком большой ID.");
    }
}

void readField(const std::string& label, std::string& value)
{
    std::string prompt = label;
    if (!value.empty())
        prompt += " [" + value + "]";
    auto answer = ask(prompt);
    if (answer == "-")
        value.clear();
    else if (!answer.empty())
        value = answer;
}

void readContact(Contact& contact)
{
    if (contact.id != 0)
        std::cout << "Enter оставляет старое значение, минус очищает поле.\n";

    readField("Фамилия", contact.surname);
    readField("Имя", contact.name);
    readField("Отчество", contact.patronymic);
    readField("Адрес", contact.address);
    auto date = fieldValue(contact, Field::BirthDate);
    readField("Дата рождения (ДД-ММ-ГГГГ)", date);
    contact.birthDate = parseBirthDate(date);
    readField("Email", contact.email);

    if (!contact.phones.empty()) {
        std::cout << "Телефоны: " << fieldValue(contact, Field::Phones) << '\n';
        if (ask("Заменить телефоны? [да/Enter]") != "да")
            return;
        contact.phones.clear();
    }

    while (true) {
        int type = choice("1 рабочий, 2 домашний, 3 служебный, 0 закончить", 3);
        if (type == 0)
            break;
        contact.phones.push_back({phoneTypes[type - 1], ask("Номер")});
    }
}

void print(const std::vector<Contact>& contacts)
{
    for (const Contact& contact : contacts) {
        std::cout << '\n';
        for (size_t i = 0; i < fieldNames.size(); ++i) {
            auto value = fieldValue(contact, static_cast<Field>(i));
            if (!value.empty())
                std::cout << fieldNames[i] << ": " << value << '\n';
        }
    }
    std::cout << "Всего контактов: " << contacts.size() << '\n';
}

void search(const PhoneBook& book)
{
    auto query = ask("Слова для поиска (Enter — все контакты)");
    for (size_t i = 0; i < fieldNames.size(); ++i)
        std::cout << i << ". " << fieldNames[i] << '\n';
    auto field = choice("Поле сортировки", static_cast<int>(fieldNames.size()) - 1);
    bool descending = choice("0 по возрастанию, 1 по убыванию", 1) == 1;
    print(book.search(query, static_cast<Field>(field), descending));
}

void menu(PhoneBook& book)
{
    while (true) {
        std::cout << "\n1. Список контактов\n2. Добавить\n3. Изменить\n"
                     "4. Удалить\n5. Поиск и сортировка\n0. Выход\n";
        try {
            switch (choice("Выбор", 5)) {
            case 0:
                return;
            case 1:
                print(book.list());
                break;
            case 2: {
                Contact contact;
                readContact(contact);
                auto id = book.add(contact);
                std::cout << "Добавлен контакт с ID " << id << '\n';
                break;
            }
            case 3: {
                Contact contact = chooseContact(book);
                readContact(contact);
                book.edit(contact);
                std::cout << "Контакт изменён.\n";
                break;
            }
            case 4: {
                Contact contact = chooseContact(book);
                if (ask("Удалить " + contact.surname + " " + contact.name + "? [да/Enter]") == "да") {
                    book.remove(contact.id);
                    std::cout << "Контакт удалён.\n";
                }
                break;
            }
            case 5:
                search(book);
                break;
            }
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
        }
    }
}
}

int main(int argc, char* argv[])
{
    if (argc > 2) {
        std::cerr << "Запуск: phonebook-cli [файл]\n";
        return 1;
    }

    try {
        FileStorage storage(argc == 2 ? argv[1] : "contacts.tsv");
        PhoneBook book(storage);
        menu(book);
    } catch (const EndOfInput&) {
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
