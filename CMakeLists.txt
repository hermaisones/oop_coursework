cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(phonebook_core src/PhoneBook.cpp)
target_include_directories(phonebook_core PUBLIC src)

add_executable(phonebook src/main.cpp)
target_link_libraries(phonebook PRIVATE phonebook_core)

enable_testing()
add_executable(contact_test tests/contact_test.cpp)
target_link_libraries(contact_test PRIVATE phonebook_core)
add_test(NAME contact_test COMMAND contact_test)

add_executable(storage_test tests/storage_test.cpp)
target_link_libraries(storage_test PRIVATE phonebook_core)
add_test(NAME storage_test COMMAND storage_test)

add_test(NAME console_test COMMAND ${CMAKE_COMMAND}
    "-DPROGRAM=$<TARGET_FILE:phonebook>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/console_test.cmake")

option(PHONEBOOK_WITH_QT "Build the Qt Widgets application with PostgreSQL support" OFF)
if(PHONEBOOK_WITH_QT)
    find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
    add_library(phonebook_widgets src/PhoneBook.cpp)
    target_compile_definitions(phonebook_widgets PUBLIC PHONEBOOK_WITH_QT)
    target_include_directories(phonebook_widgets PUBLIC src)
    target_link_libraries(phonebook_widgets PUBLIC Qt6::Widgets Qt6::Sql)

    add_executable(phonebook_gui WIN32 src/gui_main.cpp)
    target_link_libraries(phonebook_gui PRIVATE phonebook_widgets)

    add_executable(postgres_test tests/postgres_test.cpp)
    target_link_libraries(postgres_test PRIVATE phonebook_widgets)

    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(gui_test tests/gui_test.cpp)
    target_link_libraries(gui_test PRIVATE phonebook_widgets Qt6::Test)
    add_test(NAME gui_test COMMAND gui_test -platform offscreen)
    set_tests_properties(gui_test PROPERTIES TIMEOUT 30)
endif()
