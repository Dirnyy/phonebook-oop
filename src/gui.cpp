#include "postgresstorage.h"
#include "window.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QMessageBox>
#include <memory>
#include <stdexcept>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCommandLineParser parser;
    parser.setApplicationDescription("Телефонный справочник");
    parser.addHelpOption();
    parser.addOption({"storage", "Хранилище: file или postgres", "режим", "file"});
    parser.addOption({"file", "Путь к файлу", "путь", "contacts.tsv"});
    parser.process(app);

    try {
        std::unique_ptr<Storage> storage;
        QString label;
        if (parser.value("storage") == "file") {
            QString path = parser.value("file");
            storage = std::make_unique<FileStorage>(path.toStdString());
            label = "Файл · " + path;
        } else if (parser.value("storage") == "postgres") {
            storage = std::make_unique<PostgresStorage>();
            label = "PostgreSQL";
        } else {
            throw std::invalid_argument("Выберите file или postgres.");
        }

        PhoneBook book(*storage);
        MainWindow window(book, label);
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Ошибка запуска", QString::fromUtf8(error.what()));
        return 1;
    }
}
