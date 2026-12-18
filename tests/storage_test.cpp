#include "PhoneBook.h"

#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace fs = std::filesystem;

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testRoundTrip(const IContactStorage& storage) {
    PhoneBook book;
    Contact anna("Анна-Мария", "Соловьёва", "anna@example.ru", {PhoneType::Home, "88121234567"});
    anna.setPatronymic("Ивановна");
    anna.setAddress(R"(Москва, БЦ "Мир"; офис 3\5)");
    anna.setBirthDate("29.02.2000");
    anna.addPhone({PhoneType::Work, "+7(812)123-45-68"});
    anna.addPhone({PhoneType::Work, "8(812)1234569"});
    anna.addPhone({PhoneType::Service, "+78121234570"});
    const auto first = book.addContact(anna);
    check(!book.load(storage) && book.search().size() == 1, "Missing file changed the book");

    const Contact ivan("Иван", "Петров", "i@mail.ru", {PhoneType::Work, "88121234571"});
    book.removeContact(book.addContact(ivan));
    const auto third = book.addContact(ivan);
    const auto deleted = book.addContact(ivan);
    book.removeContact(deleted);
    book.save(storage);

    PhoneBook restored;
    check(restored.load(storage), "File was not loaded");
    check(restored.search() == std::vector<PhoneBook::Id>{first, third}, "IDs changed");
    const auto& saved = restored.getContact(first);
    check(saved.getFirstName() == anna.getFirstName() && saved.getLastName() == anna.getLastName()
          && saved.getPatronymic() == anna.getPatronymic(), "Name changed");
    check(saved.getEmail() == anna.getEmail() && saved.getBirthDate() == anna.getBirthDate()
          && saved.getAddress() == anna.getAddress(), "Contact fields changed");
    check(saved.getPhones().size() == anna.getPhones().size(), "Phone count changed");
    for (std::size_t i = 0; i < anna.getPhones().size(); ++i) {
        check(saved.getPhones()[i].getType() == anna.getPhones()[i].getType()
              && saved.getPhones()[i].getNumber() == anna.getPhones()[i].getNumber(), "Phone changed");
    }
    const auto& minimal = restored.getContact(third);
    check(minimal.getAddress().empty() && minimal.getBirthDate().empty()
          && minimal.getPatronymic().empty(), "Empty fields changed");
    check(restored.addContact(ivan) == deleted + 1, "Next ID was lost");

    anna.setLastName("Смирнова");
    restored.editContact(first, anna);
    restored.removeContact(third);
    restored.save(storage);
    check(book.load(storage) && book.search() == restored.search(), "Overwrite failed");
    check(book.getContact(first).getLastName() == "Смирнова", "Edit was lost");

    PhoneBook empty;
    empty.save(storage);
    check(book.load(storage) && book.search().empty(), "Saved empty book was not restored");
}

void testDamagedFiles(const fs::path& path) {
    const FileStorage storage(path);
    PhoneBook book;
    const auto id = book.addContact({"Иван", "Петров", "ivan@mail.ru", {PhoneType::Work, "88121234567"}});
    const std::string header = "PHONEBOOK 1 3 2\n";
    const std::string record = "1 \"Anna\" \"Fox\" \"\" \"\" \"\" \"a@b\" 1 home 88121234567\n";
    const std::string fields = "2 \"Bob\" \"Fox\" \"\" \"\" \"\" \"b@b\" ";
    const std::vector<std::string> damaged = {
        "", "PHONEBOOK 2 1 0\n", "PHONEBOOK 1 -1 0\n", "PHONEBOOK 1 0 0\n",
        header + record, header + record + record, header + record + fields + "0\n",
        header + record + fields + "1 unknown 88121234567\n",
        header + record + fields + "1 work 123\n",
        header + record + fields + "2 home 88121234567\n",
        "PHONEBOOK 1 3 1\n" + record + "extra\n"
    };
    for (const auto& contents : damaged) {
        std::ofstream out(path, std::ios::binary);
        out << contents;
        out.close();
        check(out.good(), "Failed to write test data");
        try {
            book.load(storage);
            throw std::logic_error("Damaged file was accepted");
        } catch (const std::runtime_error&) {
            check(book.search() == std::vector<PhoneBook::Id>{id}
                  && book.getContact(id).getFirstName() == "Иван", "Partial load changed the book");
        }
    }
}

void testFailedSave(const fs::path& path) {
    const FileStorage storage(path);
    PhoneBook book;
    const auto id = book.addContact({"Иван", "Петров", "ivan@mail.ru", {PhoneType::Work, "88121234567"}});
    book.save(storage);
    // Ошибка сериализации второй записи не должна повредить файл первой.
    book.addContact({"Анна", "Петрова", "a@b", {static_cast<PhoneType>(99), "88121234568"}});
    try {
        book.save(storage);
        throw std::logic_error("Invalid phone type was written");
    } catch (const std::invalid_argument&) {
        check(book.load(storage) && book.search() == std::vector<PhoneBook::Id>{id},
              "Failed save overwrote the previous file");
    }
}

int main() {
    try {
        const auto directory = fs::current_path() / ("storage-test-" + std::to_string(std::random_device{}()));
        check(fs::create_directory(directory), "Cannot create test directory");
        const auto path = directory / fs::u8path(u8"Мои контакты.txt");
        testRoundTrip(FileStorage(path));
        testDamagedFiles(path);
        testFailedSave(path);
        fs::remove(path);
        check(fs::is_empty(directory), "Temporary files were left behind");
        fs::remove(directory);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
