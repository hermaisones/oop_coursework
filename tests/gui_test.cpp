#include "PhoneBook.h"

#include <QApplication>
#include <QComboBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <iostream>
#include <memory>

void check(bool ok, const char* message) {
    if (!ok) {
        std::cerr << message << std::endl;
        std::exit(1);
    }
}

template<class Widget>
Widget* child(QWidget* parent, const QString& name = {}) {
    check(parent != nullptr, "Missing window");
    auto* widget = parent->findChild<Widget*>(name);
    check(widget != nullptr, "Missing control");
    return widget;
}

void preview(QWidget* widget, const char* name) {
    if (qEnvironmentVariableIsSet("PHONEBOOK_TEST_PREVIEWS")) {
        widget->grab().save(QString::fromLatin1(name) + ".png");
    }
}

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    QTemporaryDir temporary;
    check(temporary.isValid(), "Cannot create test folder");
    FileStorage file(std::filesystem::u8path(temporary.filePath("contacts.txt").toStdString()));
    const bool postgres = app.arguments().contains("--postgres");
    std::unique_ptr<DatabaseStorage> database;
    if (postgres) {
        check(qEnvironmentVariable("PGDATABASE").startsWith("phonebook_test_"), "Use a test database");
        database = std::make_unique<DatabaseStorage>();
    }
    IContactStorage& storage = postgres ? static_cast<IContactStorage&>(*database) : file;
    MainWindow window(storage, postgres ? "PostgreSQL" : "contacts.txt");
    window.show();
    QApplication::processEvents();
    auto* table = child<QTableWidget>(&window);
    auto* add = child<QPushButton>(&window, "primary");
    auto* edit = child<QPushButton>(&window, "edit");
    auto* remove = child<QPushButton>(&window, "danger");
    check(table->rowCount() == 0 && table->columnCount() == 8 && table->isVisible()
          && !edit->isEnabled(), "Empty directory");
    preview(&window, "empty");

    QTimer::singleShot(0, [] {
        auto* form = QApplication::activeModalWidget();
        auto* save = child<QPushButton>(form, "primary");
        save->click();
        check(child<QLabel>(form, "error")->isVisible(), "Empty form accepted");
        child<QLineEdit>(form, "field0")->setText("Алёна");
        child<QLineEdit>(form, "field1")->setText("Петрова");
        child<QLineEdit>(form, "field2")->setText("Андреевна");
        child<QLineEdit>(form, "field3")->setText("Санкт-Петербург");
        child<QLineEdit>(form, "field4")->setText("29.02.2000");
        child<QLineEdit>(form, "field5")->setText("alena @ mail.ru");
        child<QLineEdit>(form, "phoneNumber")->setText("+7(812)123-45-67");
        child<QPushButton>(form, "addPhone")->click();
        form->findChildren<QComboBox*>().last()->setCurrentIndex(1);
        form->findChildren<QLineEdit*>("phoneNumber").last()->setText("88129999999");
        save->click();
    });
    add->click();
    check(table->rowCount() == 1 && table->item(0, 6)->text().contains("Домашний: 88129999999"), "Adding numbers");
    QTimer::singleShot(0, [] {
        auto* form = QApplication::activeModalWidget();
        child<QLineEdit>(form, "field0")->setText("Иван");
        child<QLineEdit>(form, "field1")->setText("Белов");
        child<QLineEdit>(form, "field5")->setText("ivan@mail.ru");
        child<QLineEdit>(form, "phoneNumber")->setText("88121234568");
        child<QPushButton>(form, "primary")->click();
    });
    add->click();
    check(table->rowCount() == 2 && table->item(0, 0)->text() == "1"
          && table->item(0, 1)->text() == "Петрова", "Default ID order");
    auto* field = child<QComboBox>(&window, "sortField");
    auto* order = child<QComboBox>(&window, "sortOrder");
    auto* sort = child<QPushButton>(&window, "sort");
    order->setCurrentIndex(1);
    sort->click();
    check(table->item(0, 0)->text() == "2", "Descending ID sort");
    field->setCurrentIndex(1);
    order->setCurrentIndex(0);
    sort->click();
    check(table->item(0, 1)->text() == "Белов", "Ascending surname sort");
    auto* header = table->horizontalHeader();
    QTest::mouseClick(header->viewport(), Qt::LeftButton, Qt::NoModifier,
                      QPoint(header->sectionViewportPosition(1) + 12, header->height() / 2));
    check(table->item(0, 1)->text() == "Петрова" && order->currentIndex() == 1, "Header click");
    check(table->currentRow() == 1, "Selection follows ID");
    auto* type = child<QComboBox>(&window, "phoneType");
    type->setCurrentIndex(2);
    check(table->rowCount() == 1 && table->item(0, 1)->text() == "Петрова", "Filter home phones");
    type->setCurrentIndex(0);
    check(table->rowCount() == 2, "Clear phone type");
    child<QLineEdit>(&window, "filter0")->setText("АЛЁН");
    child<QLineEdit>(&window, "filter3")->setText("петербург");
    child<QLineEdit>(&window, "filter6")->setText("88121234567");
    child<QLineEdit>(&window, "search")->setText("alena@");
    check(table->rowCount() == 1 && table->item(0, 1)->text() == "Петрова", "Combined filters");
    child<QLineEdit>(&window, "filter3")->setText("Москва");
    check(table->rowCount() == 0 && table->isVisible(), "No matching contact");
    child<QPushButton>(&window, "reset")->click();
    check(table->rowCount() == 2, "Reset filters");
    table->selectRow(0);
    window.activateWindow();
    table->setFocus();
    QApplication::processEvents();
    check(table->hasFocus(), "Table focus");
    preview(&window, "table");
    QTimer::singleShot(0, [] {
        auto* form = QApplication::activeModalWidget();
        preview(form, "editor");
        child<QLineEdit>(form, "field1")->setText("Смирнова");
        child<QPushButton>(form, "danger")->click();
        child<QPushButton>(form, "primary")->click();
    });
    QTest::keyClick(window.windowHandle(), Qt::Key_Return);
    check(table->item(0, 1)->text() == "Смирнова" && !table->item(0, 6)->text().contains("123-45"),
          "Edit selected contact");
    window.activateWindow();
    QApplication::processEvents();
    QTest::keyClick(window.windowHandle(), Qt::Key_F, Qt::ControlModifier);
    check(child<QLineEdit>(&window, "search")->hasFocus(), "Search shortcut");
    QTimer::singleShot(0, [] { QApplication::activeModalWidget()->close(); });
    remove->click();
    check(table->rowCount() == 2, "Delete cancellation");
    QTimer::singleShot(0, [] {
        child<QPushButton>(QApplication::activeModalWidget(), "confirmDelete")->click();
    });
    remove->click();
    PhoneBook reopened;
    check(reopened.load(storage) && reopened.search().size() == 1, "Persisted deletion");
    check(reopened.getContact(2).getLastName() == "Белов", "Wrong contact deleted");
    std::cout << "GUI test passed\n";
}
