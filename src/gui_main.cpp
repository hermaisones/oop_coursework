#include "PhoneBook.h"

#include <QApplication>
#include <QMessageBox>
#include <memory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Телефонный справочник");
    app.setStyle("Fusion");

    try {
        const bool postgres = app.arguments().contains("--postgres");
        std::unique_ptr<IContactStorage> storage;
        if (postgres) {
            storage = std::make_unique<DatabaseStorage>();
        } else {
            storage = std::make_unique<FileStorage>("contacts.txt");
        }
        MainWindow window(*storage, postgres ? "PostgreSQL" : "contacts.txt");
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Не удалось открыть справочник", QString::fromUtf8(error.what()));
        return 1;
    }
}
