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
