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

#ifdef PHONEBOOK_WITH_QT

#include <QDate>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

namespace {

void checkSql(bool ok, const QSqlError& error) {
    if (!ok) {
        throw std::runtime_error(("PostgreSQL: " + error.text()).toStdString());
    }
}

void executeSql(QSqlQuery& query, const QString& sql = {}) {
    const bool ok = sql.isEmpty() ? query.exec() : query.exec(sql);
    checkSql(ok, query.lastError());
}

template<typename Action>
void inTransaction(QSqlDatabase& db, Action action) {
    if (!db.transaction()) {
        throw std::runtime_error(db.lastError().text().toStdString());
    }
    try {
        action();
        if (!db.commit()) {
            throw std::runtime_error(db.lastError().text().toStdString());
        }
    } catch (...) {
        db.rollback();
        throw;
    }
}

void createTables(QSqlDatabase& db) {
    QSqlQuery query(db);
    executeSql(query, "CREATE SCHEMA IF NOT EXISTS phonebook");
    executeSql(query, R"(
        CREATE TABLE IF NOT EXISTS phonebook.state (
            id smallint PRIMARY KEY CHECK (id = 1),
            next_id bigint NOT NULL CHECK (next_id > 0),
            revision bigint NOT NULL DEFAULT 0
        ))");
    executeSql(query, "INSERT INTO phonebook.state (id, next_id) VALUES (1, 1) ON CONFLICT DO NOTHING");
    executeSql(query, R"(
        CREATE TABLE IF NOT EXISTS phonebook.contacts (
            id bigint PRIMARY KEY CHECK (id > 0),
            first_name text NOT NULL, last_name text NOT NULL, patronymic text NOT NULL,
            address text NOT NULL, birth_date date, email text NOT NULL
        ))");
    executeSql(query, R"(
        CREATE TABLE IF NOT EXISTS phonebook.phones (
            contact_id bigint REFERENCES phonebook.contacts(id) ON DELETE CASCADE,
            position integer CHECK (position >= 0),
            kind smallint NOT NULL CHECK (kind BETWEEN 0 AND 2),
            number text NOT NULL,
            PRIMARY KEY (contact_id, position)
        ))");
}

} // namespace

DatabaseStorage::DatabaseStorage() : connection_(QUuid::createUuid().toString()) {
    try {
        auto db = QSqlDatabase::addDatabase("QPSQL", connection_);
        if (!db.isValid()) {
            throw std::runtime_error("Драйвер QPSQL недоступен. Проверьте наличие libpq.dll и плагина Qt.");
        }
        db.setHostName(qEnvironmentVariable("PGHOST", "127.0.0.1"));
        db.setPort(qEnvironmentVariable("PGPORT", "5432").toInt());
        db.setDatabaseName(qEnvironmentVariable("PGDATABASE", "phonebook"));
        db.setConnectOptions("connect_timeout=5");
        const bool opened = db.open(qEnvironmentVariable("PGUSER", "postgres"), qEnvironmentVariable("PGPASSWORD"));
        checkSql(opened, db.lastError());
        inTransaction(db, [&] { createTables(db); });
    } catch (...) {
        QSqlDatabase::removeDatabase(connection_);
        throw;
    }
}

DatabaseStorage::~DatabaseStorage() {
    QSqlDatabase::removeDatabase(connection_);
}

std::optional<PhoneBookData> DatabaseStorage::load() const {
    auto db = QSqlDatabase::database(connection_);
    PhoneBookData data;
    qint64 revision = -1;
    inTransaction(db, [&] {
        QSqlQuery query(db);
        executeSql(query, "SELECT next_id, revision FROM phonebook.state WHERE id = 1 FOR SHARE");
        if (!query.next()) {
            throw std::runtime_error("Не найден счётчик контактов");
        }
        data.nextId = query.value(0).toULongLong();
        revision = query.value(1).toLongLong();
        executeSql(query, R"(
            SELECT c.id, c.first_name, c.last_name, c.patronymic, c.address,
                   to_char(c.birth_date, 'DD.MM.YYYY'), c.email, p.kind, p.number
            FROM phonebook.contacts c LEFT JOIN phonebook.phones p ON p.contact_id = c.id
            ORDER BY c.id, p.position)");
        while (query.next()) {
            const PhoneBook::Id id = query.value(0).toULongLong();
            if (id >= data.nextId || query.isNull(7)) {
                throw std::runtime_error("Некорректный ID или отсутствует телефон у контакта " + std::to_string(id));
            }
            auto text = [&](int column) { return query.value(column).toString().toStdString(); };
            PhoneNumber phone(static_cast<PhoneType>(query.value(7).toInt()), text(8));
            auto found = data.contacts.find(id);
            if (found == data.contacts.end()) {
                Contact contact(text(1), text(2), text(6), phone);
                contact.setPatronymic(text(3));
                contact.setAddress(text(4));
                contact.setBirthDate(text(5));
                data.contacts.emplace(id, std::move(contact));
            } else {
                found->second.addPhone(phone);
            }
        }
        checkSql(!query.lastError().isValid(), query.lastError());
    });
    revision_ = revision;
    return data;
}

void DatabaseStorage::save(const PhoneBookData& data) const {
    auto db = QSqlDatabase::database(connection_);
    inTransaction(db, [&] {
        QSqlQuery state(db);
        state.prepare("UPDATE phonebook.state SET next_id = ?, revision = revision + 1 "
                      "WHERE id = 1 AND revision = ? RETURNING revision");
        state.addBindValue(static_cast<qint64>(data.nextId));
        state.addBindValue(revision_);
        executeSql(state);
        if (!state.next()) {
            throw std::runtime_error("Справочник уже изменён. Откройте его заново перед сохранением.");
        }

        QSqlQuery ids(db), remove(db), upsert(db), clearPhones(db), addPhone(db);
        executeSql(ids, "SELECT id FROM phonebook.contacts");
        remove.prepare("DELETE FROM phonebook.contacts WHERE id = ?");
        while (ids.next()) {
            if (data.contacts.count(ids.value(0).toULongLong()) == 0) {
                remove.bindValue(0, ids.value(0));
                executeSql(remove);
            }
        }
        upsert.prepare(R"(
            INSERT INTO phonebook.contacts (id, first_name, last_name, patronymic, address, birth_date, email)
            VALUES (?, ?, ?, ?, ?, CAST(NULLIF(?, '') AS date), ?)
            ON CONFLICT (id) DO UPDATE SET first_name = excluded.first_name, last_name = excluded.last_name,
                patronymic = excluded.patronymic, address = excluded.address,
                birth_date = excluded.birth_date, email = excluded.email)");
        clearPhones.prepare("DELETE FROM phonebook.phones WHERE contact_id = ?");
        addPhone.prepare("INSERT INTO phonebook.phones (contact_id, position, kind, number) VALUES (?, ?, ?, ?)");
        for (const auto& [id, c] : data.contacts) {
            const auto key = static_cast<qint64>(id);
            const auto date = QDate::fromString(QString::fromStdString(c.getBirthDate()), "dd.MM.yyyy");
            upsert.bindValue(0, key);
            upsert.bindValue(1, QString::fromStdString(c.getFirstName()));
            upsert.bindValue(2, QString::fromStdString(c.getLastName()));
            upsert.bindValue(3, QString::fromStdString(c.getPatronymic()));
            upsert.bindValue(4, QString::fromStdString(c.getAddress()));
            upsert.bindValue(5, date.toString(Qt::ISODate));
            upsert.bindValue(6, QString::fromStdString(c.getEmail()));
            executeSql(upsert);
            clearPhones.bindValue(0, key);
            executeSql(clearPhones);
            int position = 0;
            for (const auto& phone : c.getPhones()) {
                addPhone.bindValue(0, key);
                addPhone.bindValue(1, position++);
                addPhone.bindValue(2, static_cast<int>(phone.getType()));
                addPhone.bindValue(3, QString::fromStdString(phone.getNumber()));
                executeSql(addPhone);
            }
        }
    });
    ++revision_;
}

#include <QApplication>
#include <QComboBox>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

constexpr ContactField columns[] = {
    ContactField::LastName, ContactField::FirstName, ContactField::Patronymic,
    ContactField::Phone, ContactField::Email, ContactField::Address, ContactField::BirthDate
};

const char* windowStyle = R"(
    QWidget { color: #182e41; font: 10pt "Segoe UI"; }
    QMainWindow, QDialog, QWidget#page { background: #f3f6fa; }
    QLabel#title { font-size: 20pt; font-weight: 700; }
    QLabel#subtitle { font-size: 12pt; font-weight: 600; }
    QLabel#muted { color: #586f82; }
    QLabel#error { color: #ad283e; font-weight: 600; }
    QLineEdit, QComboBox, QPushButton {
        background: white; border: 1px solid #cad6e0; border-radius: 7px;
        padding: 6px 10px; min-height: 21px;
    }
    QLineEdit:focus, QComboBox:focus, QPushButton:focus { border-color: #147775; }
    QComboBox QAbstractItemView { background: white; selection-background-color: #d5f0ea; selection-color: #143a37; }
    QPushButton { font-weight: 600; padding: 6px 14px; }
    QPushButton:hover { background: #eaf1f7; }
    QPushButton:checked { color: #08635e; background: #d9f2ed; border-color: #8acbc1; }
    QPushButton#primary { background: #096c67; color: white; border-color: #096c67; }
    QPushButton#primary:hover { background: #065953; }
    QPushButton#danger { color: #b02e43; }
    QPushButton#danger:hover { background: #fff0f2; }
    QPushButton:disabled, QPushButton#danger:disabled { color: #8494a2; background: #edf1f6; }
    QTableWidget, QLabel#empty {
        background: white; alternate-background-color: #f8fafc;
        border: 1px solid #d8e1e9; border-radius: 9px;
        selection-background-color: #d5f0ea; selection-color: #123d39;
    }
    QTableWidget::item { padding: 6px; border: none; }
    QHeaderView::section { background: #e6edf4; color: #385069; border: none;
        border-right: 1px solid #d6dfe9; font-weight: 600; padding: 10px 6px; }
    QScrollArea, QWidget#numbers { background: transparent; border: none; }
    QToolTip { background: #183349; color: white; border: 0; padding: 5px; }
)";

QPixmap addressBookIcon() {
    QPixmap icon(88, 88);
    icon.setDevicePixelRatio(2);
    icon.fill(Qt::transparent);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#096c67"));
    painter.drawRoundedRect(QRectF(4, 1, 38, 42), 9, 9);
    painter.setBrush(Qt::white);
    painter.drawEllipse(QPointF(24, 16), 5, 5);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Qt::white, 3, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(QRectF(15, 25, 18, 13), 0, 180 * 16);
    painter.setPen(QPen(QColor("#60c8b2"), 3, Qt::SolidLine, Qt::RoundCap));
    for (int y : {12, 22, 32}) painter.drawLine(2, y, 8, y);
    return icon;
}

QPushButton* button(const QString& text, const char* name = "") {
    auto* result = new QPushButton(text);
    result->setObjectName(name);
    result->setCursor(Qt::PointingHandCursor);
    result->setAutoDefault(false);
    return result;
}

QString cellText(const Contact& contact, ContactField field) {
    if (field != ContactField::Phone) {
        const auto value = fieldValues(contact, field).front();
        return QString::fromUtf8(value.data(), value.size());
    }
    QStringList numbers;
    for (const auto& phone : contact.getPhones()) {
        const auto type = static_cast<int>(phone.getType());
        numbers << QString::fromStdString(phone.getNumber()) + "  ·  " + phoneTypes[type];
    }
    return numbers.join('\n');
}

} // namespace

ContactDialog::ContactDialog(const Contact* existing, QWidget* parent) : QDialog(parent) {
    setWindowTitle(existing ? "Изменить контакт" : "Новый контакт");
    setMinimumSize(510, 500);
    resize(570, 590);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 22);
    layout->setSpacing(12);
    auto* title = new QLabel(windowTitle());
    title->setObjectName("title");
    layout->addWidget(title);

    auto* form = new QGridLayout;
    form->setVerticalSpacing(6);
    form->setHorizontalSpacing(14);
    for (int i = 0; i < 6; ++i) {
        const int row = (i / 2) * 2;
        QString label = fieldNames[i];
        if (i == 0 || i == 1 || i == 5) label += " *";
        form->addWidget(new QLabel(label), row, i % 2);
        fields_[i] = new QLineEdit;
        fields_[i]->setObjectName("field" + QString::number(i));
        fields_[i]->setAccessibleName(fieldNames[i]);
        if (existing) fields_[i]->setText(cellText(*existing, static_cast<ContactField>(i)));
        form->addWidget(fields_[i], row + 1, i % 2);
    }
    fields_[4]->setPlaceholderText("ДД.ММ.ГГГГ");
    fields_[5]->setPlaceholderText("name@example.ru");
    layout->addLayout(form);

    auto* phones = new QHBoxLayout;
    auto* label = new QLabel("Телефоны *");
    label->setObjectName("subtitle");
    phones->addWidget(label);
    phones->addStretch();
    auto* addNumber = button("+  Ещё номер", "addPhone");
    phones->addWidget(addNumber);
    layout->addLayout(phones);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setMinimumHeight(56);
    auto* numbers = new QWidget;
    numbers->setObjectName("numbers");
    phoneRows_ = new QVBoxLayout(numbers);
    phoneRows_->setContentsMargins(0, 0, 6, 0);
    phoneRows_->setAlignment(Qt::AlignTop);
    scroll->setWidget(numbers);
    layout->addWidget(scroll, 1);
    if (existing) {
        for (const auto& phone : existing->getPhones()) addPhoneRow(&phone);
    } else {
        addPhoneRow();
    }
    connect(addNumber, &QPushButton::clicked, this, [this, scroll] {
        addPhoneRow();
        auto* number = phoneRows_->itemAt(phoneRows_->count() - 1)->widget()->findChild<QLineEdit*>();
        number->setFocus();
        QTimer::singleShot(0, number, [scroll, number] { scroll->ensureWidgetVisible(number); });
    });

    error_ = new QLabel;
    error_->setObjectName("error");
    error_->setWordWrap(true);
    error_->hide();
    layout->addWidget(error_);
    auto* actions = new QHBoxLayout;
    auto* note = new QLabel("* Обязательные поля");
    note->setObjectName("muted");
    actions->addWidget(note);
    actions->addStretch();
    auto* cancel = button("Отмена", "cancel");
    auto* save = button("Сохранить", "primary");
    save->setDefault(true);
    actions->addWidget(cancel);
    actions->addWidget(save);
    layout->addLayout(actions);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save, &QPushButton::clicked, this, &ContactDialog::validateForm);
}

void ContactDialog::addPhoneRow(const PhoneNumber* phone) {
    auto* row = new QWidget;
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* type = new QComboBox;
    type->addItems({"Рабочий", "Домашний", "Служебный"});
    type->setAccessibleName("Тип телефона");
    auto* number = new QLineEdit;
    number->setPlaceholderText("+7(812)123-45-67");
    number->setAccessibleName("Номер телефона");
    number->setObjectName("phoneNumber");
    if (phone) {
        type->setCurrentIndex(static_cast<int>(phone->getType()));
        number->setText(QString::fromStdString(phone->getNumber()));
    }
    auto* remove = button("×", "danger");
    remove->setToolTip("Удалить номер");
    remove->setAccessibleName("Удалить номер");
    layout->addWidget(type);
    layout->addWidget(number, 1);
    layout->addWidget(remove);
    phoneRows_->addWidget(row);
    connect(remove, &QPushButton::clicked, this, [this, row] {
        if (phoneRows_->count() == 1) {
            error_->setText("Нужен хотя бы один номер телефона.");
            error_->show();
            return;
        }
        phoneRows_->removeWidget(row);
        row->hide();
        row->deleteLater();
        error_->hide();
    });
}

void ContactDialog::validateForm() {
    QLineEdit* current = nullptr;
    try {
        auto value = [&](int i) {
            current = fields_[i];
            return current->text().toStdString();
        };
        const auto first = Validator::validateName(value(0));
        const auto last = Validator::validateName(value(1));
        const auto email = Validator::validateEmail(value(5));
        auto readNumber = [&](int i) {
            auto* row = phoneRows_->itemAt(i)->widget();
            current = row->findChild<QLineEdit*>();
            const auto type = row->findChild<QComboBox*>()->currentIndex();
            return PhoneNumber(static_cast<PhoneType>(type), current->text().toStdString());
        };
        Contact contact(first, last, email, readNumber(0));
        for (int i = 1; i < phoneRows_->count(); ++i) contact.addPhone(readNumber(i));
        contact.setPatronymic(value(2));
        contact.setAddress(value(3));
        contact.setBirthDate(value(4));
        contact_ = std::move(contact);
        accept();
    } catch (const std::exception& error) {
        error_->setText(current->accessibleName() + " — " + QString::fromUtf8(error.what()));
        error_->show();
        current->setFocus();
        current->selectAll();
    }
}

const Contact& ContactDialog::contact() const {
    return contact_.value();
}

MainWindow::MainWindow(const IContactStorage& storage, const QString& source) : storage_(storage) {
    book_.load(storage_);
    setWindowTitle("Телефонный справочник");
    const auto icon = addressBookIcon();
    setWindowIcon(QIcon(icon));
    resize(1180, 680);
    setMinimumSize(800, 460);
    setStyleSheet(windowStyle);
    auto* page = new QWidget;
    page->setObjectName("page");
    setCentralWidget(page);
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(26, 22, 26, 18);
    layout->setSpacing(16);
    auto* top = new QHBoxLayout;
    auto* logo = new QLabel;
    logo->setPixmap(icon);
    top->addWidget(logo);
    top->addSpacing(6);
    auto* title = new QLabel("Контакты");
    title->setObjectName("title");
    top->addWidget(title);
    top->addStretch();
    auto* add = button("+  Добавить контакт", "primary");
    add->setShortcut(QKeySequence::New);
    add->setToolTip("Новый контакт (Ctrl+N)");
    top->addWidget(add);
    layout->addLayout(top);

    auto* tools = new QHBoxLayout;
    search_ = new QLineEdit;
    search_->setObjectName("search");
    search_->setPlaceholderText("Поиск по имени, телефону, почте или адресу");
    search_->setClearButtonEnabled(true);
    tools->addWidget(search_, 1);
    filterButton_ = button("Фильтры", "filters");
    filterButton_->setCheckable(true);
    tools->addWidget(filterButton_);
    auto* reset = button("Сбросить", "reset");
    tools->addWidget(reset);
    tools->addSpacing(12);
    editButton_ = button("Изменить", "edit");
    deleteButton_ = button("Удалить", "danger");
    tools->addWidget(editButton_);
    tools->addWidget(deleteButton_);
    layout->addLayout(tools);

    auto* panel = new QWidget;
    auto* grid = new QGridLayout(panel);
    grid->setContentsMargins(0, 0, 0, 0);
    for (int i = 0; i < 7; ++i) {
        filters_[i] = new QLineEdit;
        filters_[i]->setObjectName("filter" + QString::number(i));
        filters_[i]->setPlaceholderText(fieldNames[i]);
        filters_[i]->setClearButtonEnabled(true);
        grid->addWidget(filters_[i], i / 4, i % 4);
        connect(filters_[i], &QLineEdit::textChanged, this, &MainWindow::refresh);
    }
    phoneType_ = new QComboBox;
    phoneType_->addItems({"Все типы телефонов", "Рабочий", "Домашний", "Служебный"});
    grid->addWidget(phoneType_, 1, 3);
    panel->hide();
    layout->addWidget(panel);
    connect(filterButton_, &QPushButton::toggled, panel, &QWidget::setVisible);
    connect(phoneType_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refresh);
    connect(search_, &QLineEdit::textChanged, this, &MainWindow::refresh);
    connect(reset, &QPushButton::clicked, this, &MainWindow::clearSearch);

    table_ = new QTableWidget(0, std::size(columns));
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setShowGrid(false);
    table_->setAlternatingRowColors(true);
    table_->setWordWrap(false);
    table_->verticalHeader()->hide();
    table_->setHorizontalHeaderLabels({"Фамилия", "Имя", "Отчество", "Телефоны", "Email", "Адрес", "Дата рождения"});
    const int widths[] = {127, 112, 130, 246, 175, 160, 150};
    for (int i = 0; i < table_->columnCount(); ++i) table_->setColumnWidth(i, widths[i]);
    auto* header = table_->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setMinimumSectionSize(80);
    header->setSectionsClickable(true);
    header->setSortIndicator(0, Qt::AscendingOrder);
    header->setSortIndicatorShown(true);
    header->setStretchLastSection(true);
    layout->addWidget(table_, 1);
    empty_ = new QLabel;
    empty_->setObjectName("empty");
    empty_->setAlignment(Qt::AlignCenter);
    layout->addWidget(empty_, 1);

    auto* bottom = new QHBoxLayout;
    count_ = new QLabel;
    count_->setObjectName("muted");
    bottom->addWidget(count_);
    bottom->addStretch();
    auto* location = new QLabel("Хранилище · " + source);
    location->setObjectName("muted");
    bottom->addWidget(location);
    layout->addLayout(bottom);

    connect(header, &QHeaderView::sortIndicatorChanged, this, &MainWindow::refresh);
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        const bool selected = selectedId().has_value();
        editButton_->setEnabled(selected);
        deleteButton_->setEnabled(selected);
    });
    connect(add, &QPushButton::clicked, this, [this] { openEditor(std::nullopt); });
    auto edit = [this] {
        if (auto id = selectedId()) openEditor(id);
    };
    connect(editButton_, &QPushButton::clicked, this, edit);
    connect(table_, &QTableWidget::cellDoubleClicked, this, edit);
    connect(deleteButton_, &QPushButton::clicked, this, &MainWindow::removeSelected);
    auto* findShortcut = new QShortcut(QKeySequence::Find, this);
    connect(findShortcut, &QShortcut::activated, this, [this] {
        search_->setFocus();
        search_->selectAll();
    });
    auto* editShortcut = new QShortcut(QKeySequence(Qt::Key_Return), table_);
    editShortcut->setContext(Qt::WidgetShortcut);
    connect(editShortcut, &QShortcut::activated, this, edit);
    refresh();
}

std::optional<PhoneBook::Id> MainWindow::selectedId() const {
    const auto rows = table_->selectionModel()->selectedRows();
    if (rows.empty()) return std::nullopt;
    return rows.front().data(Qt::UserRole).toULongLong();
}

void MainWindow::clearSearch() {
    search_->clear();
    for (auto* field : filters_) field->clear();
    phoneType_->setCurrentIndex(0);
}

void MainWindow::refresh() {
    const auto selected = selectedId();
    std::vector<SearchFilter> filters;
    const auto type = static_cast<ContactField>(static_cast<int>(ContactField::Phone) + phoneType_->currentIndex());
    for (int i = 0; i < 7; ++i) {
        const auto value = filters_[i]->text().trimmed();
        if (!value.isEmpty()) {
            filters.push_back({i == 6 ? type : static_cast<ContactField>(i), value.toStdString()});
        }
    }
    const bool typeOnly = type != ContactField::Phone && filters_[6]->text().trimmed().isEmpty();
    const auto active = filters.size() + (typeOnly ? 1 : 0);
    filterButton_->setText(active ? QString("Фильтры (%1)").arg(active) : "Фильтры");
    auto ids = book_.search(filters);
    const auto query = search_->text().trimmed().toStdString();
    const auto word = textKey(query);
    const auto phone = fieldKey(ContactField::Phone, query);
    ids.erase(std::remove_if(ids.begin(), ids.end(), [&](PhoneBook::Id id) {
        const auto& contact = book_.getContact(id);
        if (typeOnly && fieldValues(contact, type).empty()) return true;
        if (query.empty()) return false;
        for (const auto field : columns) {
            const auto& key = field == ContactField::Phone ? phone : word;
            if (!key.empty() && matchesFilter(contact, field, key)) return false;
        }
        return true;
    }), ids.end());

    const auto* header = table_->horizontalHeader();
    const auto sort = columns[header->sortIndicatorSection()];
    book_.sortContacts(ids, sort == ContactField::Phone ? type : sort,
                       header->sortIndicatorOrder() == Qt::AscendingOrder);
    table_->setUpdatesEnabled(false);
    table_->clearSelection();
    table_->setRowCount(static_cast<int>(ids.size()));
    int row = 0;
    for (auto id : ids) {
        const auto& contact = book_.getContact(id);
        for (int column = 0; column < table_->columnCount(); ++column) {
            const auto text = cellText(contact, columns[column]);
            auto* item = new QTableWidgetItem(text.isEmpty() ? "—" : text);
            item->setToolTip(text.toHtmlEscaped().replace("\n", "<br>"));
            if (column == 0) item->setData(Qt::UserRole, static_cast<qulonglong>(id));
            table_->setItem(row, column, item);
        }
        table_->setRowHeight(row, 20 + table_->fontMetrics().lineSpacing() * contact.getPhones().size());
        if (selected == id) table_->selectRow(row);
        ++row;
    }
    table_->setUpdatesEnabled(true);
    const bool hasSelection = selectedId().has_value();
    editButton_->setEnabled(hasSelection);
    deleteButton_->setEnabled(hasSelection);
    table_->setVisible(!ids.empty());
    empty_->setVisible(ids.empty());
    const auto total = book_.search().size();
    empty_->setText(total ? "<h2>Совпадений нет</h2>Измените запрос или сбросьте фильтры."
                          : "<h2>Пока нет контактов</h2>Нажмите «Добавить контакт» или Ctrl+N.");
    count_->setText(QString("Показано %1 из %2").arg(ids.size()).arg(total));
}

void MainWindow::openEditor(std::optional<PhoneBook::Id> id) {
    ContactDialog dialog(id ? &book_.getContact(*id) : nullptr, this);
    while (dialog.exec() == QDialog::Accepted) {
        try {
            PhoneBook updated = book_;
            PhoneBook::Id saved;
            if (id) {
                saved = *id;
                updated.editContact(saved, dialog.contact());
            } else {
                saved = updated.addContact(dialog.contact());
            }
            updated.save(storage_);
            book_ = std::move(updated);
            if (!id) clearSearch();
            refresh();
            for (int row = 0; row < table_->rowCount(); ++row) {
                if (table_->item(row, 0)->data(Qt::UserRole).toULongLong() == saved) {
                    table_->selectRow(row);
                    table_->scrollToItem(table_->item(row, 0));
                    break;
                }
            }
            return;
        } catch (const std::exception& e) {
            QMessageBox::critical(this, "Не удалось сохранить контакт", QString::fromUtf8(e.what()));
        }
    }
}

void MainWindow::removeSelected() {
    const auto id = selectedId();
    if (!id) return;
    const auto& contact = book_.getContact(*id);
    const auto name = QString::fromStdString(contact.getLastName() + " " + contact.getFirstName());
    QDialog confirm(this);
    confirm.setWindowTitle("Удаление контакта");
    confirm.setMinimumWidth(380);
    auto* layout = new QVBoxLayout(&confirm);
    layout->setContentsMargins(22, 20, 22, 20);
    layout->setSpacing(12);
    auto* question = new QLabel("Удалить контакт «" + name + "»?");
    question->setWordWrap(true);
    question->setObjectName("subtitle");
    layout->addWidget(question);
    layout->addWidget(new QLabel(QString::fromStdString(contact.getEmail())));
    auto* actions = new QHBoxLayout;
    auto* cancel = button("Отмена", "cancel");
    auto* remove = button("Удалить", "confirmDelete");
    cancel->setDefault(true);
    actions->addStretch();
    actions->addWidget(cancel);
    actions->addWidget(remove);
    layout->addLayout(actions);
    connect(cancel, &QPushButton::clicked, &confirm, &QDialog::reject);
    connect(remove, &QPushButton::clicked, &confirm, &QDialog::accept);
    if (confirm.exec() != QDialog::Accepted) return;
    try {
        PhoneBook updated = book_;
        updated.removeContact(*id);
        updated.save(storage_);
        book_ = std::move(updated);
        refresh();
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Не удалось удалить контакт", QString::fromUtf8(e.what()));
    }
}

#endif
