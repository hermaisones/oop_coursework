#include "PhoneBook.h"

#include <QCoreApplication>
#include <iostream>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    try {
        check(qEnvironmentVariable("PGDATABASE").startsWith("phonebook_test_"),
              "Use a new phonebook_test_* database for this test");
        DatabaseStorage first, second;
        PhoneBook book, other;
        check(book.load(first) && book.search().empty(), "Test database must be empty");
        other.load(second);
        Contact a("Пётр", "Соловьёв", "test@a.ru", {PhoneType::Home, "88121234567"});
        a.setPatronymic("Иванович");
        a.setAddress("Москва, дом 'А'");
        a.setBirthDate("29.02.2000");
        a.addPhone({PhoneType::Service, "+7(812)123-45-68"});
        a.addPhone({PhoneType::Service, "88121234569"});
        const auto id = book.addContact(a);
        const auto deleted = book.addContact({"Иван", "Петров", "b@c", {PhoneType::Work, "88121234577"}});
        book.save(first);
        try {
            other.save(second);
            throw std::logic_error("A stale writer overwrote changes");
        } catch (const std::runtime_error&) {}
        check(other.load(second) && other.search().size() == 2, "Lost contacts");
        const auto& restored = other.getContact(id);
        check(restored.getLastName() == a.getLastName() && restored.getAddress() == a.getAddress()
              && restored.getPatronymic() == a.getPatronymic() && restored.getBirthDate() == a.getBirthDate(),
              "Lost contact fields");
        check(restored.getPhones().size() == 3 && restored.getPhones()[1].getType() == PhoneType::Service
              && restored.getPhones()[1].getNumber() == "+7(812)123-45-68", "Lost phone data");
        check(other.getContact(deleted).getBirthDate().empty(), "Empty date changed");
        a.setLastName("Иванов");
        a.removePhone(0);
        other.editContact(id, a);
        other.removeContact(deleted);
        other.save(second);

        PhoneBook broken = other;
        broken.addContact({"Анна", "Ли", "a@b", {static_cast<PhoneType>(99), "88121234560"}});
        try {
            broken.save(second);
            throw std::logic_error("Invalid type accepted");
        } catch (const std::runtime_error&) {}
        DatabaseStorage reopened;
        PhoneBook result;
        result.load(reopened);
        check(result.search() == std::vector<PhoneBook::Id>{id}, "Delete or rollback failed");
        check(result.getContact(id).getPhones().size() == 2 && result.getContact(id).getLastName() == "Иванов",
              "Edit failed");
        check(result.addContact(a) == deleted + 1, "Next ID was lost");
        result.save(reopened);
        std::cout << "PostgreSQL test passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
