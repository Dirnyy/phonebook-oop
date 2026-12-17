#include "window.h"
#include <QApplication>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <utility>

namespace {
QString countText(size_t n)
{
    return QString::number(static_cast<qulonglong>(n));
}

QPushButton* button(const QString& caption, QBoxLayout* row)
{
    auto b = new QPushButton(caption);
    row->addWidget(b);
    return b;
}

void title(QVBoxLayout* box, const QString& text)
{
    auto label = new QLabel(text);
    auto font = label->font();
    font.setPointSize(19);
    font.setBold(true);
    label->setFont(font);
    box->addWidget(label);
}
} // namespace

ContactDialog::ContactDialog(Contact c, PhoneBook& book, QWidget* parent)
    : QDialog(parent), contact_(std::move(c)), book_(book)
{
    setWindowTitle(contact_.id ? "Редактирование контакта" : "Новый контакт");
    resize(530, 600);
    auto box = new QVBoxLayout(this);
    box->setContentsMargins(22, 18, 22, 18);
    title(box, windowTitle());
    auto form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    box->addLayout(form);
    const QStringList labels = {"Фамилия *", "Имя *", "Отчество", "Адрес", "Дата рождения", "Email *"};
    for (size_t i = 0; i < fields_.size(); ++i) {
        auto edit = new QLineEdit(QString::fromStdString(fieldValue(contact_, static_cast<Field>(i + 1))));
        fields_[i] = edit;
        edit->setObjectName("field" + QString::number(static_cast<int>(i)));
        form->addRow(labels.at(static_cast<int>(i)), edit);
    }
    auto date = fields_[4];
    date->setInputMask("00-00-0000;_");
    date->setToolTip("ДД-ММ-ГГГГ. Введите 8 цифр без дефисов.");
    // При щелчке в пустом поле начинаем ввод с дня.
    connect(date, &QLineEdit::cursorPositionChanged, this, [date](int, int pos) {
        if (pos > 0 && date->text() == "--")
            date->setCursorPosition(0);
    });
    fields_[5]->setPlaceholderText("ivan1@example.ru");
    box->addWidget(new QLabel("Телефоны *"));
    phones_ = new QTableWidget(0, 2);
    phones_->setObjectName("phones");
    phones_->setHorizontalHeaderLabels({"Тип", "Номер"});
    phones_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    phones_->verticalHeader()->hide();
    phones_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    phones_->setSelectionMode(QAbstractItemView::SingleSelection);
    phones_->setSelectionBehavior(QAbstractItemView::SelectRows);
    box->addWidget(phones_);
    // При переходе между полями клавишей Tab удалять нужно номер из активной строки.
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* current) {
        if (current && current->parentWidget() == phones_->viewport()) {
            auto index = phones_->indexAt(current->geometry().center());
            if (index.isValid())
                phones_->setCurrentIndex(index);
        }
    });
    for (const auto& p : contact_.phones)
        addPhone(p);
    if (contact_.phones.empty())
        addPhone({phoneTypes.front(), ""});
    auto controls = new QHBoxLayout;
    box->addLayout(controls);
    auto plus = button("Добавить номер", controls);
    auto minus = button("Убрать номер", controls);
    controls->addStretch();
    connect(plus, &QPushButton::clicked, this, [this] { addPhone({phoneTypes.front(), ""}); });
    connect(minus, &QPushButton::clicked, this, [this] { phones_->removeRow(phones_->currentRow()); });
    error_ = new QLabel;
    error_->setObjectName("error");
    error_->setTextFormat(Qt::PlainText);
    error_->setWordWrap(true);
    error_->setStyleSheet("color:#a12722");
    box->addWidget(error_);
    auto actions = new QDialogButtonBox;
    auto save = actions->addButton("Сохранить", QDialogButtonBox::AcceptRole);
    save->setObjectName("save");
    save->setDefault(true);
    actions->addButton("Отмена", QDialogButtonBox::RejectRole);
    box->addWidget(actions);
    connect(actions, &QDialogButtonBox::accepted, this, [this] { submit(); });
    connect(actions, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ContactDialog::addPhone(const Phone& p)
{
    int r = phones_->rowCount();
    phones_->insertRow(r);
    auto kind = new QComboBox;
    for (const auto& type : phoneTypes)
        kind->addItem(QString::fromStdString(type));
    kind->setCurrentText(QString::fromStdString(p.type));
    auto number = new QLineEdit(QString::fromStdString(p.number));
    number->setPlaceholderText("+7(812)123-45-67");
    phones_->setCellWidget(r, 0, kind);
    phones_->setCellWidget(r, 1, number);
    phones_->setCurrentCell(r, 1);
    phones_->scrollToBottom();
}

void ContactDialog::submit()
{
    try {
        Contact c;
        c.id = contact_.id;
        c.version = contact_.version;
        c.surname = fields_[0]->text().toStdString();
        c.name = fields_[1]->text().toStdString();
        c.patronymic = fields_[2]->text().toStdString();
        c.address = fields_[3]->text().toStdString();
        // Если дата не указана, Qt оставляет в поле только дефисы маски.
        QString date = fields_[4]->text();
        if (date != "--")
            c.birthDate = parseBirthDate(date.toStdString());
        c.email = fields_[5]->text().toStdString();
        for (int i = 0; i < phones_->rowCount(); ++i) {
            auto type = qobject_cast<QComboBox*>(phones_->cellWidget(i, 0));
            auto number = qobject_cast<QLineEdit*>(phones_->cellWidget(i, 1));
            c.phones.push_back({type->currentText().toStdString(), number->text().toStdString()});
        }
        if (c.id == 0)
            book_.add(c);
        else
            book_.edit(c);
        accept();
    } catch (const std::exception& e) {
        error_->setText(QString::fromUtf8(e.what()));
    }
}

MainWindow::MainWindow(PhoneBook& book, const QString& storage) : book_(book)
{
    setWindowTitle("Телефонный справочник");
    resize(1180, 520);
    auto box = new QVBoxLayout(this);
    box->setContentsMargins(22, 18, 22, 16);
    box->setSpacing(10);
    title(box, windowTitle());
    auto toolbar = new QHBoxLayout;
    box->addLayout(toolbar);
    search_ = new QLineEdit;
    search_->setObjectName("search");
    search_->setClearButtonEnabled(true);
    search_->setPlaceholderText("Поиск по имени, адресу, телефону и другим полям");
    toolbar->addWidget(search_, 1);
    auto add = button("Добавить", toolbar);
    add->setStyleSheet("QPushButton {background:#20594f;color:white;border:1px solid "
                       "#20594f;border-radius:4px;padding:5px 12px;}");
    edit_ = button("Изменить", toolbar);
    remove_ = button("Удалить", toolbar);
    auto refresh = button("Обновить", toolbar);
    table_ = new QTableWidget(0, static_cast<int>(fieldNames.size()));
    table_->setObjectName("contacts");
    QStringList headers;
    for (auto& name : fieldNames)
        headers << QString::fromStdString(name);
    table_->setHorizontalHeaderLabels(headers);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->verticalHeader()->hide();
    auto header = table_->horizontalHeader();
    header->setSectionsClickable(true);
    header->setSortIndicatorShown(true);
    header->setSortIndicator(1, Qt::AscendingOrder);
    header->setStretchLastSection(true);
    table_->setColumnWidth(0, 45);
    table_->setColumnWidth(5, header->fontMetrics().horizontalAdvance(headers.at(5)) + 28);
    table_->setColumnWidth(4, 185);
    table_->setColumnWidth(6, 170);
    box->addWidget(table_, 1);
    auto status = new QHBoxLayout;
    box->addLayout(status);
    count_ = new QLabel;
    status->addWidget(count_);
    status->addStretch();
    auto storageLabel = new QLabel(storage);
    storageLabel->setTextFormat(Qt::PlainText);
    status->addWidget(storageLabel);
    connect(header, &QHeaderView::sectionClicked, this, [this, header](int section) {
        auto next = static_cast<Field>(section);
        descending_ = next == field_ && !descending_;
        field_ = next;
        header->setSortIndicator(section, descending_ ? Qt::DescendingOrder : Qt::AscendingOrder);
        render();
    });
    connect(search_, &QLineEdit::textChanged, this, [this] { render(); });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        bool selected = !table_->selectedItems().isEmpty();
        edit_->setEnabled(selected);
        remove_->setEnabled(selected);
    });
    connect(add, &QPushButton::clicked, this, [this] { editContact(false); });
    connect(edit_, &QPushButton::clicked, this, [this] { editContact(true); });
    connect(remove_, &QPushButton::clicked, this, [this] { removeContact(); });
    connect(refresh, &QPushButton::clicked, this, [this] { reload(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { editContact(true); });
    render();
}

void MainWindow::reload()
{
    try {
        book_.reload();
        render();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка чтения", QString::fromUtf8(e.what()));
    }
}

void MainWindow::render()
{
    visible_ = book_.search(search_->text().toStdString(), field_, descending_);
    table_->clearSelection();
    edit_->setEnabled(false);
    remove_->setEnabled(false);
    table_->setRowCount(static_cast<int>(visible_.size()));
    for (int r = 0; r < table_->rowCount(); ++r) {
        for (int i = 0; i < table_->columnCount(); ++i) {
            auto value = QString::fromStdString(fieldValue(visible_[r], static_cast<Field>(i)));
            auto item = new QTableWidgetItem(value);
            item->setToolTip(value);
            table_->setItem(r, i, item);
        }
    }
    count_->setText("Показано " + countText(visible_.size()) + " из " + countText(book_.list().size()));
}

void MainWindow::editContact(bool existing)
{
    int row = table_->currentRow();
    if (existing && row < 0)
        return;
    ContactDialog dialog(existing ? visible_.at(row) : Contact{}, book_, this);
    if (dialog.exec() == QDialog::Accepted)
        render();
}

void MainWindow::removeContact()
{
    int row = table_->currentRow();
    if (row < 0)
        return;
    const Contact& c = visible_.at(row);
    QMessageBox confirm(QMessageBox::Question, "Удаление контакта",
                        "Удалить контакт «" + QString::fromStdString(c.surname + " " + c.name) + "»?", QMessageBox::NoButton,
                        this);
    confirm.setTextFormat(Qt::PlainText);
    auto yes = confirm.addButton("Удалить", QMessageBox::DestructiveRole);
    confirm.setDefaultButton(confirm.addButton("Отмена", QMessageBox::RejectRole));
    confirm.exec();
    if (confirm.clickedButton() != yes)
        return;
    try {
        book_.remove(c.id);
        render();
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Ошибка удаления", QString::fromUtf8(e.what()));
    }
}
