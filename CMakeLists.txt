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
    set(PHONEBOOK_QT_MAJOR "5" CACHE STRING "Qt major version for the GUI")
    set_property(CACHE PHONEBOOK_QT_MAJOR PROPERTY STRINGS 5 6)
    if(PHONEBOOK_QT_MAJOR STREQUAL "5")
        if(WIN32 AND MINGW)
            file(GLOB qt5_kits LIST_DIRECTORIES true
                "C:/Qt/5.14.*/mingw73_64" "C:/Qt/Qt5.14.*/5.14.*/mingw73_64")
        endif()
        find_package(Qt5 5.14 REQUIRED COMPONENTS Widgets Sql Test HINTS ${qt5_kits})
        message(STATUS "PhoneBook: Qt ${Qt5Core_VERSION} (${Qt5_DIR})")
    elseif(PHONEBOOK_QT_MAJOR STREQUAL "6")
        find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Test)
        message(STATUS "PhoneBook: Qt ${Qt6Core_VERSION} (${Qt6_DIR})")
    else()
        message(FATAL_ERROR "PHONEBOOK_QT_MAJOR must be 5 or 6")
    endif()
    set(qt Qt${PHONEBOOK_QT_MAJOR})
    add_library(phonebook_widgets src/PhoneBook.cpp)
    target_compile_definitions(phonebook_widgets PUBLIC PHONEBOOK_WITH_QT)
    target_include_directories(phonebook_widgets PUBLIC src)
    target_link_libraries(phonebook_widgets PUBLIC ${qt}::Widgets ${qt}::Sql)

    add_executable(phonebook_gui WIN32 src/gui_main.cpp)
    target_link_libraries(phonebook_gui PRIVATE phonebook_widgets)

    add_executable(postgres_test tests/postgres_test.cpp)
    target_link_libraries(postgres_test PRIVATE phonebook_widgets)

    add_executable(gui_test tests/gui_test.cpp)
    target_link_libraries(gui_test PRIVATE phonebook_widgets ${qt}::Test)
    add_test(NAME gui_test COMMAND gui_test -platform offscreen)
    set_tests_properties(gui_test PROPERTIES TIMEOUT 30)

    # The Qt 5 installer and MSYS2 may use different bin directories.
    if(WIN32 AND PHONEBOOK_QT_MAJOR STREQUAL "5")
        set(runtime "${CMAKE_CURRENT_BINARY_DIR}")
        if(CMAKE_CONFIGURATION_TYPES)
            string(APPEND runtime "/$<CONFIG>")
        endif()
        add_custom_target(qt5_runtime
            COMMAND ${CMAKE_COMMAND} -E make_directory "${runtime}/platforms" "${runtime}/sqldrivers"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:Qt5::Core>" "$<TARGET_FILE:Qt5::Gui>" "$<TARGET_FILE:Qt5::Widgets>"
                "$<TARGET_FILE:Qt5::Sql>" "$<TARGET_FILE:Qt5::Test>" "${runtime}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:Qt5::QWindowsIntegrationPlugin>" "$<TARGET_FILE:Qt5::QOffscreenIntegrationPlugin>"
                "${runtime}/platforms"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:Qt5::QPSQLDriverPlugin>" "${runtime}/sqldrivers"
            VERBATIM)
        foreach(target phonebook_gui postgres_test gui_test)
            add_dependencies(${target} qt5_runtime)
        endforeach()
    endif()
endif()
