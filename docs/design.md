# Классы телефонного справочника

- `Phone` хранит номер и его тип (домашний, рабочий или служебный).
- `Contact` хранит ID, ФИО, адрес, дату рождения, email и список номеров. У человека может быть несколько телефонов, поэтому для них подойдёт `std::vector<Phone>`.
- `PhoneBook` хранит контакты в `std::vector<Contact>`. В нём будут методы для добавления, изменения, удаления, поиска и сортировки контактов.

Для изменения и удаления контакта будем искать его по ID обычным циклом. Фамилии могут совпадать, а номер строки меняется при сортировке.

## Как сохранять контакты

В базовом классе `Storage` будут два виртуальных метода — `load()` и `save()`. От него наследуются `FileStorage` для работы с файлом и `PostgresStorage` для работы с PostgreSQL.

## Окна Qt

В `MainWindow` будет таблица контактов и строка поиска. В `ContactDialog` можно будет добавить контакт или изменить его данные.

```mermaid
classDiagram
    PhoneBook "1" *-- "0..*" Contact
    Contact "1" *-- "1..*" Phone
    PhoneBook --> Storage
    Storage <|-- FileStorage
    Storage <|-- PostgresStorage
    MainWindow --> PhoneBook
    MainWindow --> ContactDialog
    ContactDialog --> Contact
```
