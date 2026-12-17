#include "storage.h"
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace {
long long readNumber(const std::string& text)
{
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("В файле ожидалось целое число.");
    long long number = std::stoll(text);
    if (number <= 0)
        throw std::runtime_error("Номер в файле должен быть положительным.");
    return number;
}

Contact readContact(const std::string& line)
{
    std::istringstream input(line);
    std::vector<std::string> fields;
    std::string value;
    while (std::getline(input, value, '\t'))
        fields.push_back(value);

    // После первых восьми полей идут пары «тип телефона, номер».
    if (fields.size() < 10 || fields.size() % 2 != 0 || line.back() == '\t')
        throw std::runtime_error("Неполная запись контакта.");

    Contact contact;
    contact.id = readNumber(fields[0]);
    contact.version = readNumber(fields[1]);
    contact.surname = fields[2];
    contact.name = fields[3];
    contact.patronymic = fields[4];
    contact.address = fields[5];
    contact.birthDate = fields[6];
    contact.email = fields[7];
    for (size_t i = 8; i < fields.size(); i += 2)
        contact.phones.push_back({fields[i], fields[i + 1]});

    checkContact(contact);
    return contact;
}
}

FileStorage::FileStorage(const std::string& path) : filename(path)
{
    // Два запущенных справочника не должны перезаписывать изменения друг друга.
    lockFile = open((filename + ".lock").c_str(), O_CREAT | O_RDWR, 0600);
    if (lockFile == -1)
        throw std::runtime_error("Не удалось открыть файл блокировки. Проверьте путь и права.");
    if (flock(lockFile, LOCK_EX | LOCK_NB) == -1) {
        close(lockFile);
        throw std::runtime_error("Справочник уже открыт в другом процессе.");
    }
}

FileStorage::~FileStorage()
{
    close(lockFile);
}

BookData FileStorage::load()
{
    BookData data;
    if (!std::filesystem::exists(filename))
        return data;

    std::ifstream input(filename);
    if (!input)
        throw std::runtime_error("Не удалось открыть файл контактов.");

    std::string line;
    const std::string header = "PHONEBOOK/1\t";
    if (!std::getline(input, line) || line.compare(0, header.size(), header) != 0)
        throw std::runtime_error("Неизвестный формат файла.");
    data.nextId = readNumber(line.substr(header.size()));

    std::set<long long> ids;
    while (std::getline(input, line)) {
        Contact contact = readContact(line);
        if (contact.id >= data.nextId || !ids.insert(contact.id).second)
            throw std::runtime_error("Нарушена нумерация контактов в файле.");
        data.contacts.push_back(contact);
    }
    if (input.bad())
        throw std::runtime_error("Ошибка чтения файла.");
    return data;
}

void FileStorage::save(const BookData& data, long long)
{
    // Заменяем старый файл только после успешной записи всех строк.
    std::string temp = filename + ".tmpXXXXXX";
    int fd = mkstemp(temp.data());
    if (fd == -1)
        throw std::runtime_error("Не удалось создать временный файл.");
    close(fd);

    try {
        std::ofstream output(temp);
        output.exceptions(std::ios::badbit | std::ios::failbit);
        output << "PHONEBOOK/1\t" << data.nextId << '\n';
        for (const Contact& contact : data.contacts) {
            output << contact.id << '\t' << contact.version << '\t'
                   << contact.surname << '\t' << contact.name << '\t' << contact.patronymic << '\t'
                   << contact.address << '\t' << contact.birthDate << '\t' << contact.email;
            for (const Phone& phone : contact.phones)
                output << '\t' << phone.type << '\t' << phone.number;
            output << '\n';
        }
        output.close();
        std::filesystem::rename(temp, filename);
    } catch (const std::exception&) {
        unlink(temp.c_str());
        throw std::runtime_error("Не удалось сохранить контакты.");
    }
}
