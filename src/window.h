#pragma once

#include "phonebook.h"
#include <QDialog>
#include <QWidget>
#include <array>

class QLineEdit;
class QTableWidget;
class QLabel;
class QPushButton;

class ContactDialog final : public QDialog {
public:
    ContactDialog(Contact contact, PhoneBook& book, QWidget* parent = nullptr);

private:
    Contact contact_;
    PhoneBook& book_;
    std::array<QLineEdit*, 6> fields_{};
    QTableWidget* phones_;
    QLabel* error_;
    void addPhone(const Phone& phone);
    void submit();
};

class MainWindow final : public QWidget {
public:
    MainWindow(PhoneBook& book, const QString& storage);

private:
    PhoneBook& book_;
    QLineEdit* search_;
    QTableWidget* table_;
    QLabel* count_;
    QPushButton* edit_;
    QPushButton* remove_;
    std::vector<Contact> visible_;
    Field field_ = Field::Surname;
    bool descending_ = false;
    void reload();
    void render();
    void editContact(bool existing);
    void removeContact();
};
