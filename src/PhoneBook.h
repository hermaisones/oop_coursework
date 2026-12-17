#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

enum class PhoneType {
    Work,     
    Home,     
    Service
};

class Validator {
public:
    static std::string validateName(const std::string& value, bool required = true);
    static std::string validateEmail(const std::string& value);
    static std::string validatePhone(const std::string& value);
    static std::string validateAddress(const std::string& value);
    static std::string validateBirthDate(const std::string& value);
    static std::string trim(const std::string& value);
};

class PhoneNumber {
public:
    PhoneNumber(PhoneType type, const std::string& number);

    PhoneType getType() const;
    const std::string& getNumber() const;

private:
    PhoneType type_;
    std::string number_;
};

class Contact {
public:
    Contact(const std::string& firstName, const std::string& lastName,
            const std::string& email, const PhoneNumber& firstPhone);

    const std::string& getFirstName() const;
    const std::string& getLastName() const;
    const std::string& getPatronymic() const;
    const std::string& getAddress() const;
    const std::string& getBirthDate() const;
    const std::string& getEmail() const;
    const std::vector<PhoneNumber>& getPhones() const;

    void setFirstName(const std::string& firstName);
    void setLastName(const std::string& lastName);
    void setPatronymic(const std::string& patronymic);
    void setAddress(const std::string& address);
    void setBirthDate(const std::string& birthDate);
    void setEmail(const std::string& email);
    void addPhone(const PhoneNumber& phone);
    void editPhone(std::size_t index, const PhoneNumber& phone);
    void removePhone(std::size_t index);

private:
    std::string firstName_;
    std::string lastName_;
    std::string patronymic_;
    std::string address_;
    std::string birthDate_;
    std::string email_;
    std::vector<PhoneNumber> phones_;
};

enum class ContactField {
    FirstName, LastName, Patronymic, Address, BirthDate, Email,
    Phone, WorkPhone, HomePhone, ServicePhone
};

struct SearchFilter {
    ContactField field;
    std::string value;
};

struct PhoneBookData {
    std::map<std::size_t, Contact> contacts;
    std::size_t nextId = 1;
};

class IContactStorage {
public:
    virtual ~IContactStorage() = default;
    virtual void save(const PhoneBookData& data) const = 0;
    virtual std::optional<PhoneBookData> load() const = 0;
};

class FileStorage final : public IContactStorage {
public:
    explicit FileStorage(std::filesystem::path path);
    void save(const PhoneBookData& data) const override;
    std::optional<PhoneBookData> load() const override;

private:
    std::filesystem::path path_;
};

class PhoneBook {
public:
    using Id = std::size_t;

    Id addContact(const Contact& contact);
    const Contact& getContact(Id id) const;
    void editContact(Id id, const Contact& contact);
    void removeContact(Id id);

    // Без условий поиск возвращает ID всех контактов в порядке добавления.
    std::vector<Id> search(const std::vector<SearchFilter>& filters = {}) const;
    void sortContacts(std::vector<Id>& ids, ContactField field, bool ascending = true) const;

    void save(const IContactStorage& storage) const;
    // Возвращает false, если справочник ещё не сохранён. При ошибке бросает исключение.
    bool load(const IContactStorage& storage);

private:
    PhoneBookData data_;
};

class ConsoleUI {
public:
    explicit ConsoleUI(const IContactStorage& storage);
    void run();

private:
    PhoneBook book_;
    const IContactStorage& storage_;
    std::optional<ContactField> sortField_;
    bool ascending_ = true;

    void showContacts(const std::vector<SearchFilter>& filters = {}) const;
    void searchContacts() const;
    void chooseSort();
    void addContact();
    void editContact(PhoneBook::Id id);
    void removeContact(PhoneBook::Id id);
    PhoneBook::Id selectContact() const;
    void saveChanges(PhoneBook& updated);
};

#ifdef PHONEBOOK_WITH_QT

#include <QDialog>
#include <QMainWindow>
#include <array>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QVBoxLayout;

class DatabaseStorage final : public IContactStorage {
public:
    DatabaseStorage();
    ~DatabaseStorage() override;
    DatabaseStorage(const DatabaseStorage&) = delete;
    DatabaseStorage& operator=(const DatabaseStorage&) = delete;
    void save(const PhoneBookData& data) const override;
    std::optional<PhoneBookData> load() const override;

private:
    QString connection_;
    mutable qint64 revision_ = -1;
};

class ContactDialog final : public QDialog {
public:
    ContactDialog(const Contact* existing, QWidget* parent);
    const Contact& contact() const;

private:
    std::array<QLineEdit*, 6> fields_{};
    QVBoxLayout* phoneRows_;
    QLabel* error_;
    std::optional<Contact> contact_;

    void addPhoneRow(const PhoneNumber* phone = nullptr);
    void validateForm();
};

class MainWindow final : public QMainWindow {
public:
    MainWindow(const IContactStorage& storage, const QString& source);

private:
    const IContactStorage& storage_;
    PhoneBook book_;
    QTableWidget* table_;
    QLineEdit* search_;
    std::array<QLineEdit*, 7> filters_{};
    QComboBox* phoneType_;
    QPushButton* filterButton_;
    QPushButton* editButton_;
    QPushButton* deleteButton_;
    QLabel* count_;
    QLabel* empty_;

    void refresh();
    void clearSearch();
    std::optional<PhoneBook::Id> selectedId() const;
    void openEditor(std::optional<PhoneBook::Id> id);
    void removeSelected();
};

#endif
