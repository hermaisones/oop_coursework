#include "PhoneBook.h"

#include <ctime>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Action>
void expectInvalidArgument(Action action) {
    try {
        action();
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("Invalid input was accepted");
}

void testContact() {
    const PhoneNumber home(PhoneType::Home, "+78121234567");
    Contact contact("Иван", "Петров", "ivan@example.ru", home);

    check(contact.getFirstName() == "Иван", "First name");
    check(contact.getLastName() == "Петров", "Last name");
    check(contact.getEmail() == "ivan@example.ru", "Email");
    check(contact.getPhones().size() == 1, "Initial phone count");
    check(contact.getPatronymic().empty() && contact.getAddress().empty()
          && contact.getBirthDate().empty(), "Optional fields");

    contact.setPatronymic("Иванович");
    contact.setAddress("Москва");
    contact.setBirthDate("29.02.2000");
    check(contact.getPatronymic() == "Иванович", "Patronymic");
    check(contact.getAddress() == "Москва", "Address");
    check(contact.getBirthDate() == "29.02.2000", "Birth date");

    contact.addPhone({PhoneType::Work, "88121234568"});
    contact.addPhone({PhoneType::Work, "+7(812)123-45-69"});
    contact.addPhone({PhoneType::Service, "8(812)1234570"});
    const auto& phones = contact.getPhones();
    check(phones.size() == 4, "Phone count");
    check(phones[0].getType() == PhoneType::Home, "Home phone");
    check(phones[1].getType() == PhoneType::Work && phones[2].getType() == PhoneType::Work,
          "Multiple work phones");
    check(phones[1].getNumber() != phones[2].getNumber(), "Distinct numbers");
    check(phones[3].getType() == PhoneType::Service, "Service phone");

    expectInvalidArgument([&] { Contact("", "Петров", "ivan@example.ru", home); });
    expectInvalidArgument([&] { Contact("Иван", "  ", "ivan@example.ru", home); });
    expectInvalidArgument([&] { Contact("Иван", "Петров", "", home); });
    expectInvalidArgument([] { PhoneNumber(PhoneType::Home, " "); });
}

void testNamesAndAddress() {
    const PhoneNumber phone(PhoneType::Home, "88121234567");
    Contact contact("  Анна-Мария ", " Ёлкина 2 ", "anna@example.ru", phone);
    check(contact.getFirstName() == "Анна-Мария", "Trim first name");
    check(contact.getLastName() == "Ёлкина 2", "Trim last name");
    check(Validator::validateName("Я") == "Я", "Single letter");
    check(Validator::validateName("Jo Smith2") == "Jo Smith2", "Latin name");
    for (const char* name : {"1Иван", "-Иван", "Иван-  ", "Петр!", "Ив@н", "Ив\tан"}) {
        expectInvalidArgument([&] { Contact(name, "Петров", "ivan@example.ru", phone); });
    }

    contact.setPatronymic("  Пётровна ");
    check(contact.getPatronymic() == "Пётровна", "Trim patronymic");
    expectInvalidArgument([&] { contact.setPatronymic("123"); });
    contact.setPatronymic(" ");
    check(contact.getPatronymic().empty(), "Clear patronymic");

    contact.setAddress("  Москва, ул. Мира, д. 5  ");
    check(contact.getAddress() == "Москва, ул. Мира, д. 5", "Trim address");
    expectInvalidArgument([&] { contact.setAddress("Москва\nдом 1"); });
}

void testEmails() {
    Contact contact("Иван", "Петров", "  user2 \t@  mail3.example.ru  ",
                    {PhoneType::Work, "88121234567"});
    check(contact.getEmail() == "user2@mail3.example.ru", "Trim email");
    check(Validator::validateEmail("a1@b2") == "a1@b2", "Single domain label");
    for (const char* email : {"@example.ru", "a@", "a@@b", "я@b", "a@почта", "a_b@c",
                              "a b@c", "a@b c", "a@.b", "a@b.", "a@b..ru"}) {
        expectInvalidArgument([&] { Validator::validateEmail(email); });
    }
}

void testPhones() {
    for (const std::string number : {"+78121234567", "88121234567",
                                     "+7(812)1234567", "8(812)1234567",
                                     "+7(812)123-45-67", "8(812)123-45-67"}) {
        PhoneNumber phone(PhoneType::Home, " " + number + " ");
        check(phone.getNumber() == number, "Valid phone format");
    }
    for (const char* number : {"78121234567", "+88121234567", "8812123456", "881212345678",
                               "8(8121234567", "+7(812)123-4567", "8812123-45-67", "8(812)123456a"}) {
        expectInvalidArgument([&] { PhoneNumber(PhoneType::Home, number); });
    }
}

void testBirthDates() {
    Contact contact("Иван", "Петров", "ivan@example.ru", {PhoneType::Home, "88121234567"});
    contact.setBirthDate("  29.02.2000  ");
    check(contact.getBirthDate() == "29.02.2000", "Leap century");
    for (const char* date : {"29.02.1900", "29.02.2001", "31.04.2000", "32.01.2000",
                             "00.01.2000", "01.00.2000", "01.13.2000", "01.01.0000",
                             "1.1.2000", "01/01/2000", "01.01.9999"}) {
        expectInvalidArgument([&] { contact.setBirthDate(date); });
    }
    const std::time_t now = std::time(nullptr);
    const std::tm* today = std::localtime(&now);
    char buffer[11];
    check(today && std::strftime(buffer, sizeof(buffer), "%d.%m.%Y", today), "Current date");
    expectInvalidArgument([&] { contact.setBirthDate(buffer); });
    check(contact.getBirthDate() == "29.02.2000", "Keep previous birth date on error");
    contact.setBirthDate("29.02.2004");
    check(contact.getBirthDate() == "29.02.2004", "Leap year");
    contact.setBirthDate("  ");
    check(contact.getBirthDate().empty(), "Clear birth date");
}

template <typename Action>
void expectOutOfRange(Action action) {
    try {
        action();
    } catch (const std::out_of_range&) {
        return;
    }
    throw std::runtime_error("Invalid ID or index was accepted");
}

void testPhoneBook() {
    PhoneBook book;
    check(book.search().empty(), "Empty phone book");
    const auto first = book.addContact({"Иван", "Петров", "z@mail.ru", {PhoneType::Home, "88121234567"}});
    const auto second = book.addContact({"Иван", "Петров", "a@mail.ru", {PhoneType::Work, "88121234568"}});
    const auto third = book.addContact({"Анна", "Смирнова", "b@mail.ru", {PhoneType::Work, "88121234569"}});
    auto ids = book.search({{ContactField::LastName, "Петров"}});
    book.sortContacts(ids, ContactField::Email);
    check(ids == std::vector<PhoneBook::Id>{second, first}, "Sort filtered namesakes");

    Contact edited = book.getContact(ids.front());
    edited.setFirstName(" Пётр ");
    edited.setLastName("Иванов");
    edited.setPatronymic("Иванович");
    edited.setAddress("Омск");
    edited.setBirthDate("10.08.1999");
    edited.setEmail("petr @ mail.ru");
    edited.addPhone({PhoneType::Home, "88121234570"});
    edited.editPhone(1, {PhoneType::Service, "88121234571"});
    edited.removePhone(0);
    expectInvalidArgument([&] { edited.removePhone(0); });
    expectInvalidArgument([&] { edited.setFirstName("1"); });
    expectInvalidArgument([&] { edited.setLastName("-"); });
    expectInvalidArgument([&] { edited.setEmail("@"); });
    expectOutOfRange([&] { edited.removePhone(1); });
    expectOutOfRange([&] { edited.editPhone(1, {PhoneType::Home, "88121234570"}); });

    book.editContact(ids.front(), edited);
    const auto& saved = book.getContact(second);
    check(saved.getFirstName() == "Пётр" && saved.getLastName() == "Иванов", "Edit name");
    check(saved.getEmail() == "petr@mail.ru" && saved.getPatronymic() == "Иванович", "Edit email and patronymic");
    check(saved.getAddress() == "Омск" && saved.getBirthDate() == "10.08.1999", "Edit address and date");
    check(saved.getPhones().size() == 1 && saved.getPhones()[0].getType() == PhoneType::Service &&
          saved.getPhones()[0].getNumber() == "88121234571", "Replace and remove phones");
    check(book.getContact(first).getFirstName() == "Иван", "Namesake unchanged");

    book.removeContact(ids.back());
    check(book.search() == std::vector<PhoneBook::Id>{second, third}, "Remaining IDs");
    expectOutOfRange([&] { book.getContact(first); });
    expectOutOfRange([&] { book.editContact(first, edited); });
    expectOutOfRange([&] { book.removeContact(first); });
    check(book.addContact(edited) != first, "Deleted ID is not reused");
}

void testSearch() {
    PhoneBook book;
    Contact contact("Алёна", "Смирнова", "Alena@example.ru", {PhoneType::Home, "88129876543"});
    contact.setPatronymic("Петровна");
    contact.setAddress("Москва, ул. Садовая");
    contact.setBirthDate("31.12.1999");
    contact.addPhone({PhoneType::Work, "88121111111"});
    contact.addPhone({PhoneType::Work, "+7(812)123-45-67"});
    const auto id = book.addContact(contact);
    contact.setAddress("Омск");
    book.addContact(contact);
    book.addContact({"Анна", "Петрова", "anna@mail.ru", {PhoneType::Service, "88127777777"}});

    const auto found = book.search({{ContactField::FirstName, " ЛЁН "},
                                    {ContactField::LastName, "сми"},
                                    {ContactField::Patronymic, "ПЕТР"},
                                    {ContactField::Email, "ALENA@"},
                                    {ContactField::Address, "моск"},
                                    {ContactField::BirthDate, "1999"},
                                    {ContactField::WorkPhone, "88121234567"}});
    check(found == std::vector<PhoneBook::Id>{id}, "All filters must match the same contact");
    check(book.search({{ContactField::Phone, "1234567"}}).size() == 2, "Match a secondary number");
    check(book.search({{ContactField::HomePhone, "+7(812)987-65-43"}}).size() == 2, "Equivalent phone formats");
    check(book.search({{ContactField::HomePhone, "1234567"}}).empty(), "Match selected phone type only");
    check(book.search({{ContactField::ServicePhone, "7777"}}).size() == 1, "Service numbers");
    check(book.search({{ContactField::Email, "  "}}).size() == 3, "Ignore blank filters");
    check(book.search({{ContactField::Phone, "---"}}).empty(), "Ignore punctuation-only phone queries");
    check(book.search({{ContactField::FirstName, "Анна"}, {ContactField::Address, "Москва"}}).empty(),
          "Different contacts match different filters");
}

void testSorting() {
    PhoneBook book;
    Contact a("Жанна", "Андреева", "a@b", {PhoneType::Home, "8(812)123-45-67"});
    Contact b("ёлка", "Борисова", "b@b", {PhoneType::Work, "88121111111"});
    Contact c("Елена", "Васильева", "c@b", {PhoneType::Home, "+78129876543"});
    a.setBirthDate("31.12.1999");
    c.setBirthDate("01.01.2000");
    const auto first = book.addContact(a);
    const auto second = book.addContact(b);
    const auto third = book.addContact(c);

    using Ids = std::vector<PhoneBook::Id>;
    auto ids = book.search();
    book.sortContacts(ids, ContactField::FirstName);
    check(ids == Ids{third, second, first}, "Russian alphabet order including yo");
    book.sortContacts(ids, ContactField::BirthDate);
    check(ids == Ids{first, third, second}, "Chronological order, missing dates last");
    book.sortContacts(ids, ContactField::BirthDate, false);
    check(ids == Ids{third, first, second}, "Descending dates, missing dates last");
    book.sortContacts(ids, ContactField::HomePhone);
    check(ids == Ids{first, third, second}, "Sort by phone digits, missing phones last");
    book.sortContacts(ids, ContactField::Address);
    check(ids == Ids{first, third, second}, "Preserve order of equal keys");
    check(book.search() == Ids{first, second, third}, "Original order unchanged");
}

int main() {
    testContact();
    testNamesAndAddress();
    testEmails();
    testPhones();
    testBirthDates();
    testPhoneBook();
    testSearch();
    testSorting();
}
