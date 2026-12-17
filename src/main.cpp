#include "PhoneBook.h"

#include <exception>
#include <iostream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    const UINT previousCodePage = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
#endif

    int result = 0;
    try {
        FileStorage storage("contacts.txt");
        ConsoleUI app(storage);
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Не удалось открыть справочник. " << error.what() << '\n';
        result = 1;
    }

#ifdef _WIN32
    std::cout.flush();
    if (previousCodePage != 0) {
        SetConsoleOutputCP(previousCodePage);
    }
#endif
    return result;
}
