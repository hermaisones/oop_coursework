#include "PhoneBook.h"

#include <algorithm>
#include <charconv>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <random>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

std::string Validator::trim(const std::string& value) {
    const char* whitespace = " \t\r\n\f\v";
    const auto first = value.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }

    const auto last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

std::string Validator::validateName(const std::string& value, bool required) {
    const std::string name = trim(value);
    if (name.empty()) {
        if (required) {
            throw std::invalid_argument("Имя и фамилия обязательны");
        }
        return "";
    }

    // В UTF-8 русские буквы А–Я, а–я и Ёё занимают по два байта.
    static const std::string letter = R"((?:[A-Za-z]|\xD0[\x81\x90-\xBF]|\xD1[\x80-\x8F\x91]))";
    static const std::regex pattern(letter + "(?:" + letter + "|[0-9 -])*");
    if (name.back() == '-' || !std::regex_match(name, pattern)) {
        throw std::invalid_argument("Некорректное имя, фамилия или отчество");
    }
    return name;
}

std::string Validator::validateEmail(const std::string& value) {
    const std::string email = trim(value);
    static const std::regex pattern(
        R"(([A-Za-z0-9]+)[ \t]*@[ \t]*([A-Za-z0-9]+(?:\.[A-Za-z0-9]+)*))");
    std::smatch parts;
    if (!std::regex_match(email, parts, pattern)) {
        throw std::invalid_argument("Некорректный адрес электронной почты");
    }
    return parts[1].str() + "@" + parts[2].str();
}

std::string Validator::validatePhone(const std::string& value) {
    const std::string phone = trim(value);
    static const std::regex pattern(
        R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");
    if (!std::regex_match(phone, pattern)) {
        throw std::invalid_argument("Некорректный номер телефона");
    }
    return phone;
}

std::string Validator::validateAddress(const std::string& value) {
    const std::string address = trim(value);
    static const std::regex controlChars(R"([\x00-\x1F\x7F])");
    if (std::regex_search(address, controlChars)) {
        throw std::invalid_argument("Адрес должен занимать одну строку");
    }
    return address;
}

std::string Validator::validateBirthDate(const std::string& value) {
    const std::string date = trim(value);
    if (date.empty()) {
        return "";
    }

    static const std::regex pattern(R"(([0-9]{2})\.([0-9]{2})\.([0-9]{4}))");
    std::smatch parts;
    if (!std::regex_match(date, parts, pattern)) {
        throw std::invalid_argument("Укажите дату в формате ДД.ММ.ГГГГ");
    }

    const int day = std::stoi(parts[1].str());
    const int month = std::stoi(parts[2].str());
    const int year = std::stoi(parts[3].str());
    const bool leapYear = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    const int daysInMonth[] = {31, leapYear ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year == 0 || month < 1 || month > 12 || day < 1 || day > daysInMonth[month - 1]) {
        throw std::invalid_argument("Такой даты не существует");
    }

    const std::time_t now = std::time(nullptr);
    const std::tm* today = std::localtime(&now);
    if (!today) {
        throw std::runtime_error("Не удалось определить текущую дату");
    }
    const int todayKey = (today->tm_year + 1900) * 10000 + (today->tm_mon + 1) * 100 + today->tm_mday;
    if (year * 10000 + month * 100 + day >= todayKey) {
        throw std::invalid_argument("Дата рождения должна быть раньше сегодняшнего дня");
    }
    return date;
}

PhoneNumber::PhoneNumber(PhoneType type, const std::string& number)
    : type_(type), number_(Validator::validatePhone(number)) {}

PhoneType PhoneNumber::getType() const {
    return type_;
}

const std::string& PhoneNumber::getNumber() const {
    return number_;
}

Contact::Contact(const std::string& firstName, const std::string& lastName,
                 const std::string& email, const PhoneNumber& firstPhone)
    : firstName_(Validator::validateName(firstName)),
      lastName_(Validator::validateName(lastName)),
      email_(Validator::validateEmail(email)),
      phones_{firstPhone} {}

const std::string& Contact::getFirstName() const {
    return firstName_;
}

const std::string& Contact::getLastName() const {
    return lastName_;
}

const std::string& Contact::getPatronymic() const {
    return patronymic_;
}

const std::string& Contact::getAddress() const {
    return address_;
}

const std::string& Contact::getBirthDate() const {
    return birthDate_;
}

const std::string& Contact::getEmail() const {
    return email_;
}

const std::vector<PhoneNumber>& Contact::getPhones() const {
    return phones_;
}

void Contact::setFirstName(const std::string& firstName) {
    firstName_ = Validator::validateName(firstName);
}

void Contact::setLastName(const std::string& lastName) {
    lastName_ = Validator::validateName(lastName);
}

void Contact::setPatronymic(const std::string& patronymic) {
    patronymic_ = Validator::validateName(patronymic, false);
}

void Contact::setAddress(const std::string& address) {
    address_ = Validator::validateAddress(address);
}

void Contact::setBirthDate(const std::string& birthDate) {
    birthDate_ = Validator::validateBirthDate(birthDate);
}

void Contact::setEmail(const std::string& email) {
    email_ = Validator::validateEmail(email);
}

void Contact::addPhone(const PhoneNumber& phone) {
    phones_.push_back(phone);
}

void Contact::editPhone(std::size_t index, const PhoneNumber& phone) {
    phones_.at(index) = phone;
}

void Contact::removePhone(std::size_t index) {
    if (index >= phones_.size()) {
        throw std::out_of_range("Номер телефона не найден");
    }
    if (phones_.size() == 1) {
        throw std::invalid_argument("У контакта должен остаться хотя бы один номер");
    }
    phones_.erase(phones_.begin() + index);
}

PhoneBook::Id PhoneBook::addContact(const Contact& contact) {
    if (data_.nextId == std::numeric_limits<Id>::max()) {
        throw std::overflow_error("Свободные ID закончились");
    }
    data_.contacts.emplace(data_.nextId, contact);
    return data_.nextId++;
}

const Contact& PhoneBook::getContact(Id id) const {
    return data_.contacts.at(id);
}

void PhoneBook::editContact(Id id, const Contact& contact) {
    data_.contacts.at(id) = contact;
}

void PhoneBook::removeContact(Id id) {
    if (data_.contacts.erase(id) == 0) {
        throw std::out_of_range("Контакт не найден");
    }
}

void PhoneBook::save(const IContactStorage& storage) const {
    storage.save(data_);
}

bool PhoneBook::load(const IContactStorage& storage) {
    auto loaded = storage.load();
    if (!loaded) {
        return false;
    }
    data_ = std::move(*loaded);
    return true;
}

namespace {

bool isPhoneField(ContactField field) {
    return field == ContactField::Phone || field == ContactField::WorkPhone ||
           field == ContactField::HomePhone || field == ContactField::ServicePhone;
}

std::vector<std::string_view> fieldValues(const Contact& contact, ContactField field) {
    switch (field) {
        case ContactField::FirstName: return {contact.getFirstName()};
        case ContactField::LastName: return {contact.getLastName()};
        case ContactField::Patronymic: return {contact.getPatronymic()};
        case ContactField::Address: return {contact.getAddress()};
        case ContactField::BirthDate: return {contact.getBirthDate()};
        case ContactField::Email: return {contact.getEmail()};
        default: break;
    }

    std::vector<std::string_view> numbers;
    for (const auto& phone : contact.getPhones()) {
        if (field == ContactField::Phone ||
            (field == ContactField::WorkPhone && phone.getType() == PhoneType::Work) ||
            (field == ContactField::HomePhone && phone.getType() == PhoneType::Home) ||
            (field == ContactField::ServicePhone && phone.getType() == PhoneType::Service)) {
            numbers.push_back(phone.getNumber());
        }
    }
    return numbers;
}

// Ключ сравнения не зависит от системной локали. Исходный текст остаётся в UTF-8.
std::wstring textKey(std::string_view text) {
    constexpr std::string_view alphabet = "АаБбВвГгДдЕеЁёЖжЗзИиЙйКкЛлМмНнОоПпРрСсТтУуФфХхЦцЧчШшЩщЪъЫыЬьЭэЮюЯя";
    std::wstring key;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char ch = text[i];
        if ((ch == 0xD0 || ch == 0xD1) && i + 1 < text.size()) {
            const auto pos = alphabet.find(text.substr(i, 2));
            if (pos != std::string_view::npos) {
                // Пара «Аа» занимает 4 байта. Номера букв начинаются после всех значений байта.
                key.push_back(static_cast<wchar_t>(256 + pos / 4));
                ++i;
                continue;
            }
        }
        key.push_back(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch);
    }
    return key;
}

std::wstring fieldKey(ContactField field, std::string_view value) {
    if (!isPhoneField(field)) {
        return textKey(value);
    }

    std::wstring key;
    if (value.substr(0, 2) == "+7") {
        key += L'8';
        value.remove_prefix(2);
    }
    for (char ch : value) {
        if (ch != '(' && ch != ')' && ch != '-' && ch != ' ') {
            key += ch;
        }
    }
    return key;
}

bool matchesFilter(const Contact& contact, ContactField field, const std::wstring& query) {
    for (const auto value : fieldValues(contact, field)) {
        if (fieldKey(field, value).find(query) != std::wstring::npos) {
            return true;
        }
    }
    return false;
}

std::wstring sortKey(const Contact& contact, ContactField field) {
    const auto values = fieldValues(contact, field);
    if (values.empty() || values.front().empty()) {
        return {};
    }
    // Если номеров несколько, сортируем по первому номеру выбранного типа.
    const auto value = values.front();
    if (field == ContactField::BirthDate) {
        const auto date = textKey(value);
        return date.substr(6, 4) + date.substr(3, 2) + date.substr(0, 2);
    }
    return fieldKey(field, value);
}

} // namespace

std::vector<PhoneBook::Id> PhoneBook::search(const std::vector<SearchFilter>& filters) const {
    std::vector<std::pair<ContactField, std::wstring>> queries;
    for (const auto& filter : filters) {
        const auto value = Validator::trim(filter.value);
        if (value.empty()) {
            continue;
        }
        auto key = fieldKey(filter.field, value);
        if (key.empty()) {
            return {};
        }
        queries.emplace_back(filter.field, std::move(key));
    }

    std::vector<Id> result;
    for (const auto& [id, contact] : data_.contacts) {
        bool matches = true;
        for (const auto& [field, query] : queries) {
            if (!matchesFilter(contact, field, query)) {
                matches = false;
                break;
            }
        }
        if (matches) {
            result.push_back(id);
        }
    }
    return result;
}

void PhoneBook::sortContacts(std::vector<Id>& ids, ContactField field, bool ascending) const {
    std::vector<std::pair<Id, std::wstring>> rows;
    rows.reserve(ids.size());
    for (Id id : ids) {
        rows.emplace_back(id, sortKey(getContact(id), field));
    }

    std::stable_sort(rows.begin(), rows.end(), [ascending](const auto& a, const auto& b) {
        if (a.second.empty() != b.second.empty()) {
            return !a.second.empty();
        }
        return ascending ? a.second < b.second : a.second > b.second;
    });
    for (std::size_t i = 0; i < ids.size(); ++i) {
        ids[i] = rows[i].first;
    }
}

namespace {

const char* phoneTypeName(PhoneType type) {
    switch (type) {
        case PhoneType::Work:    return "work";
        case PhoneType::Home:    return "home";
        case PhoneType::Service: return "service";
    }
    throw std::invalid_argument("Неизвестный тип телефона");
}

void writeContacts(std::ostream& out, const PhoneBookData& data) {
    out << "PHONEBOOK 1 " << data.nextId << ' ' << data.contacts.size() << '\n';
    for (const auto& [id, contact] : data.contacts) {
        out << id << ' ' << std::quoted(contact.getFirstName()) << ' '
            << std::quoted(contact.getLastName()) << ' ' << std::quoted(contact.getPatronymic()) << ' '
            << std::quoted(contact.getAddress()) << ' ' << std::quoted(contact.getBirthDate()) << ' '
            << std::quoted(contact.getEmail()) << ' ' << contact.getPhones().size();
        for (const auto& phone : contact.getPhones()) {
            out << ' ' << phoneTypeName(phone.getType()) << ' ' << phone.getNumber();
        }
        out << '\n';
    }
}

std::size_t readUnsigned(std::istream& row) {
    std::string token;
    row >> token;
    std::size_t number = 0;
    const auto end = token.data() + token.size();
    const auto result = std::from_chars(token.data(), end, number);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument("Ожидалось целое неотрицательное число");
    }
    return number;
}

PhoneNumber readPhone(std::istream& row) {
    std::string type, number;
    if (!(row >> type >> number)) {
        throw std::invalid_argument("Не хватает данных телефона");
    }
    if (type == "home") return {PhoneType::Home, number};
    if (type == "work") return {PhoneType::Work, number};
    if (type == "service") return {PhoneType::Service, number};
    throw std::invalid_argument("Неизвестный тип телефона");
}

Contact readContact(std::istream& row) {
    std::string firstName, lastName, patronymic, address, birthDate, email;
    if (!(row >> std::quoted(firstName) >> std::quoted(lastName) >> std::quoted(patronymic)
              >> std::quoted(address) >> std::quoted(birthDate) >> std::quoted(email))) {
        throw std::invalid_argument("Не хватает полей контакта");
    }

    const auto phoneCount = readUnsigned(row);
    if (phoneCount == 0) {
        throw std::invalid_argument("У контакта нет телефонов");
    }
    Contact contact(firstName, lastName, email, readPhone(row));
    contact.setPatronymic(patronymic);
    contact.setAddress(address);
    contact.setBirthDate(birthDate);
    for (std::size_t i = 1; i < phoneCount; ++i) {
        contact.addPhone(readPhone(row));
    }
    std::string extra;
    if (row >> extra) {
        throw std::invalid_argument("Лишние данные после телефонов");
    }
    return contact;
}

} // namespace

FileStorage::FileStorage(std::filesystem::path path) : path_(std::move(path)) {
    if (path_.filename().empty()) {
        throw std::invalid_argument("Укажите имя файла справочника");
    }
}

void FileStorage::save(const PhoneBookData& data) const {
    // Заменяем старый файл только после успешной записи и закрытия нового.
    auto temporary = path_;
    temporary += ".tmp-" + std::to_string(std::random_device{}());
    if (std::filesystem::exists(temporary)) {
        throw std::runtime_error("Временный файл уже существует");
    }
    try {
        std::ofstream out(temporary, std::ios::binary);
        if (!out) {
            throw std::runtime_error("Не удалось открыть файл для записи");
        }
        writeContacts(out, data);
        out.close();
        if (!out) {
            throw std::runtime_error("Не удалось записать справочник");
        }
        std::filesystem::rename(temporary, path_);
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}

std::optional<PhoneBookData> FileStorage::load() const {
    if (!std::filesystem::exists(path_)) {
        return std::nullopt;
    }
    std::ifstream in(path_, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Не удалось открыть справочник для чтения");
    }

    PhoneBookData data;
    std::size_t lineNumber = 1;
    try {
        std::string line, signature, version, extra;
        std::getline(in, line);
        std::istringstream header(line);
        if (!(header >> signature >> version) || signature != "PHONEBOOK" || version != "1") {
            throw std::invalid_argument("Неизвестный формат справочника");
        }
        data.nextId = readUnsigned(header);
        const auto count = readUnsigned(header);
        if (data.nextId == 0 || count >= data.nextId || (header >> extra)) {
            throw std::invalid_argument("Некорректный заголовок");
        }

        for (std::size_t i = 0; i < count; ++i) {
            ++lineNumber;
            if (!std::getline(in, line)) {
                throw std::invalid_argument("Файл оборван");
            }
            std::istringstream row(line);
            const auto id = readUnsigned(row);
            if (id == 0 || id >= data.nextId || data.contacts.count(id) != 0) {
                throw std::invalid_argument("Некорректный или повторяющийся ID");
            }
            data.contacts.emplace(id, readContact(row));
        }
        ++lineNumber;
        if (std::getline(in, line)) {
            throw std::invalid_argument("Лишняя строка после последнего контакта");
        }
        if (in.bad() || !in.eof()) {
            throw std::runtime_error("Ошибка чтения справочника");
        }
    } catch (const std::invalid_argument& error) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) + ". " + error.what());
    }
    return data;
}

namespace {

enum class InputStop { Cancel, End };

constexpr const char* fieldNames[] = {
    "Имя", "Фамилия", "Отчество", "Адрес", "Дата рождения", "Email",
    "Любой телефон", "Рабочий телефон", "Домашний телефон", "Служебный телефон"
};
constexpr const char* phoneTypes[] = {"Рабочий", "Домашний", "Служебный"};

std::string inputLine() {
#ifdef _WIN32
    // В консоли Windows читаем UTF-16 напрямую, независимо от кодовой страницы ввода.
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(input, &mode)) {
        std::wstring line;
        wchar_t buffer[256];
        do {
            DWORD count = 0;
            if (!ReadConsoleW(input, buffer, std::size(buffer), &count, nullptr) || count == 0) {
                throw InputStop::End;
            }
            line.append(buffer, count);
        } while (line.back() != L'\n');
        if (line.front() == 26) {
            throw InputStop::End;
        }
        const int length = static_cast<int>(line.size());
        const int bytes = WideCharToMultiByte(CP_UTF8, 0, line.data(), length, nullptr, 0, nullptr, nullptr);
        std::string result(bytes, '\0');
        WideCharToMultiByte(CP_UTF8, 0, line.data(), length, result.data(), bytes, nullptr, nullptr);
        return result;
    }
#endif
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw InputStop::End;
    }
    return line;
}

std::string prompt(const std::string& label) {
    std::cout << label << " > " << std::flush;
    auto value = Validator::trim(inputLine());
    if (value == "/") {
        throw InputStop::Cancel;
    }
    return value;
}

std::size_t choice(const std::string& label, std::size_t first, std::size_t last) {
    while (true) {
        const auto value = prompt(label);
        std::size_t number = 0;
        const auto end = value.data() + value.size();
        const auto parsed = std::from_chars(value.data(), end, number);
        if (parsed.ec == std::errc{} && parsed.ptr == end && number >= first && number <= last) {
            return number;
        }
        std::cout << "Введите целое число от " << first << " до " << last << ".\n";
    }
}

bool confirm(const std::string& question) {
    return choice(question + " (1 — да, 0 — нет)", 0, 1) == 1;
}

PhoneNumber enterPhone() {
    std::cout << "1. Рабочий    2. Домашний    3. Служебный\n";
    const auto type = static_cast<PhoneType>(choice("Тип телефона", 1, 3) - 1);
    while (true) {
        try {
            return PhoneNumber(type, prompt("Номер, например +7(812)123-45-67"));
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
        }
    }
}

std::string enterField(ContactField field) {
    std::string label = fieldNames[static_cast<std::size_t>(field)];
    if (field == ContactField::BirthDate) {
        label += " (ДД.ММ.ГГГГ)";
    }
    while (true) {
        const auto value = prompt(label);
        try {
            switch (field) {
                case ContactField::FirstName:
                case ContactField::LastName:   return Validator::validateName(value);
                case ContactField::Patronymic: return Validator::validateName(value, false);
                case ContactField::Address:    return Validator::validateAddress(value);
                case ContactField::BirthDate:  return Validator::validateBirthDate(value);
                case ContactField::Email:      return Validator::validateEmail(value);
                default: throw std::logic_error("Для телефона нужен тип номера");
            }
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
        }
    }
}

void showContact(const Contact& contact) {
    std::cout << contact.getLastName() << ' ' << contact.getFirstName();
    if (!contact.getPatronymic().empty()) {
        std::cout << ' ' << contact.getPatronymic();
    }
    std::cout << "\n  Email           " << contact.getEmail() << '\n';
    if (!contact.getAddress().empty()) {
        std::cout << "  Адрес           " << contact.getAddress() << '\n';
    }
    if (!contact.getBirthDate().empty()) {
        std::cout << "  Дата рождения   " << contact.getBirthDate() << '\n';
    }
    std::size_t index = 1;
    for (const auto& phone : contact.getPhones()) {
        std::cout << "  " << index++ << ". " << phoneTypes[static_cast<std::size_t>(phone.getType())]
                  << "  " << phone.getNumber() << '\n';
    }
}

void showFields(std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        std::cout << i + 1 << ". " << fieldNames[i] << (i % 2 == 0 ? "     " : "\n");
    }
}

} // namespace

ConsoleUI::ConsoleUI(const IContactStorage& storage) : storage_(storage) {}

void ConsoleUI::run() {
    const bool loaded = book_.load(storage_);
    std::cout << "\nТелефонный справочник\n";
    if (loaded) {
        std::cout << "Загружено контактов: " << book_.search().size() << '\n';
    } else {
        std::cout << "Пока нет контактов. Нажмите 2, чтобы добавить первый.\n";
    }

    while (true) {
        std::cout << "\n1. Все контакты     2. Добавить\n"
                     "3. Редактировать    4. Удалить\n"
                     "5. Поиск            6. Сортировка\n"
                     "0. Выход            /  Отмена ввода\n";
        try {
            switch (choice("Выбор", 0, 6)) {
                case 0: return;
                case 1: showContacts(); break;
                case 2: addContact(); break;
                case 3: editContact(selectContact()); break;
                case 4: removeContact(selectContact()); break;
                case 5: searchContacts(); break;
                case 6: chooseSort(); break;
            }
        } catch (InputStop stop) {
            if (stop == InputStop::End) {
                return;
            }
            std::cout << "Действие отменено.\n";
        } catch (const std::exception& error) {
            std::cout << "Действие не выполнено. " << error.what() << '\n';
        }
    }
}

void ConsoleUI::showContacts(const std::vector<SearchFilter>& filters) const {
    auto ids = book_.search(filters);
    if (ids.empty()) {
        std::cout << (filters.empty() ? "Справочник пуст.\n" : "Совпадений нет.\n");
        return;
    }
    if (sortField_) {
        book_.sortContacts(ids, *sortField_, ascending_);
    }
    std::cout << "\nКонтактов: " << ids.size() << '\n';
    for (const auto id : ids) {
        std::cout << "\n[ID " << id << "] ";
        showContact(book_.getContact(id));
    }
}

void ConsoleUI::searchContacts() const {
    std::cout << "\nПоиск по части значения. Контакт должен подходить под все условия.\n";
    showFields(std::size(fieldNames));
    std::cout << "0. Показать результаты\n";
    std::vector<SearchFilter> filters;
    while (true) {
        const auto number = choice("Поле или 0 для поиска", 0, std::size(fieldNames));
        if (number == 0) {
            showContacts(filters);
            return;
        }
        const auto value = prompt(fieldNames[number - 1]);
        if (!value.empty()) {
            filters.push_back({static_cast<ContactField>(number - 1), value});
            std::cout << "Условий: " << filters.size() << '\n';
        }
    }
}

void ConsoleUI::chooseSort() {
    std::cout << "\nСортировка списка и результатов поиска\n";
    showFields(std::size(fieldNames));
    std::cout << "0. В порядке добавления\n";
    const auto number = choice("Поле", 0, std::size(fieldNames));
    if (number == 0) {
        sortField_.reset();
    } else {
        ascending_ = choice("1 — по возрастанию, 2 — по убыванию", 1, 2) == 1;
        sortField_ = static_cast<ContactField>(number - 1);
    }
    showContacts();
}

PhoneBook::Id ConsoleUI::selectContact() const {
    const auto ids = book_.search();
    if (ids.empty()) {
        throw std::runtime_error("Справочник пуст.");
    }
    showContacts();
    while (true) {
        const auto id = choice("ID контакта", 1, ids.back());
        if (std::find(ids.begin(), ids.end(), id) != ids.end()) {
            return id;
        }
        std::cout << "Контакта с таким ID нет.\n";
    }
}

void ConsoleUI::saveChanges(PhoneBook& updated) {
    updated.save(storage_);
    book_ = std::move(updated);
}

void ConsoleUI::addContact() {
    std::cout << "\nНовый контакт\n";
    const auto firstName = enterField(ContactField::FirstName);
    const auto lastName = enterField(ContactField::LastName);
    const auto email = enterField(ContactField::Email);
    Contact contact(firstName, lastName, email, enterPhone());
    while (confirm("Добавить ещё номер?")) {
        contact.addPhone(enterPhone());
    }
    std::cout << "Необязательные поля можно пропустить клавишей Enter.\n";
    contact.setPatronymic(enterField(ContactField::Patronymic));
    contact.setAddress(enterField(ContactField::Address));
    contact.setBirthDate(enterField(ContactField::BirthDate));
    showContact(contact);
    if (confirm("Сохранить контакт?")) {
        PhoneBook updated = book_;
        const auto id = updated.addContact(contact);
        saveChanges(updated);
        std::cout << "Контакт сохранён. ID " << id << '\n';
    }
}

void ConsoleUI::editContact(PhoneBook::Id id) {
    Contact contact = book_.getContact(id);
    while (true) {
        std::cout << "\nРедактирование [ID " << id << "] ";
        showContact(contact);
        std::cout << "\nEnter очищает отчество, адрес или дату рождения при вводе.\n";
        showFields(6);
        std::cout << "7. Добавить телефон    8. Изменить телефон    9. Удалить телефон\n"
                     "10. Сохранить          0. Отмена\n";
        const auto count = contact.getPhones().size();
        switch (choice("Выбор", 0, 10)) {
            case 0: return;
            case 1: contact.setFirstName(enterField(ContactField::FirstName)); break;
            case 2: contact.setLastName(enterField(ContactField::LastName)); break;
            case 3: contact.setPatronymic(enterField(ContactField::Patronymic)); break;
            case 4: contact.setAddress(enterField(ContactField::Address)); break;
            case 5: contact.setBirthDate(enterField(ContactField::BirthDate)); break;
            case 6: contact.setEmail(enterField(ContactField::Email)); break;
            case 7: contact.addPhone(enterPhone()); break;
            case 8: {
                const auto index = choice("Позиция телефона в списке", 1, count);
                contact.editPhone(index - 1, enterPhone());
                break;
            }
            case 9:
                if (count == 1) {
                    std::cout << "Последний телефон удалить нельзя.\n";
                } else {
                    contact.removePhone(choice("Позиция телефона в списке", 1, count) - 1);
                }
                break;
            case 10: {
                PhoneBook updated = book_;
                updated.editContact(id, contact);
                saveChanges(updated);
                std::cout << "Изменения сохранены.\n";
                return;
            }
        }
    }
}

void ConsoleUI::removeContact(PhoneBook::Id id) {
    showContact(book_.getContact(id));
    if (confirm("Удалить контакт?")) {
        PhoneBook updated = book_;
        updated.removeContact(id);
        saveChanges(updated);
        std::cout << "Контакт удалён.\n";
    }
}
