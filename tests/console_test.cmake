cmake_minimum_required(VERSION 3.16)

set(folder "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/console-test")
file(MAKE_DIRECTORY "${folder}")
set(data "${folder}/contacts.txt")
if(EXISTS "${data}")
    message(FATAL_ERROR "Test directory already contains contacts.txt")
endif()

function(run_menu keys expected_code)
    file(WRITE "${folder}/input.txt" "${keys}")
    execute_process(COMMAND "${PROGRAM}" WORKING_DIRECTORY "${folder}"
        INPUT_FILE "${folder}/input.txt" OUTPUT_VARIABLE output ERROR_VARIABLE errors
        RESULT_VARIABLE code ENCODING UTF-8 TIMEOUT 10)
    if(NOT "${code}" STREQUAL "${expected_code}")
        message(FATAL_ERROR "Unexpected exit code ${code}\n${errors}\n${output}")
    endif()
    set(screen "${output}${errors}" PARENT_SCOPE)
endfunction()

function(expect_text text)
    string(FIND "${screen}" "${text}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "Missing text: ${text}\n${screen}")
    endif()
endfunction()

# Повтор ввода после ошибок, два телефона, сохранение и перезапуск.
run_menu("2\n1Иван\nИван\nПетров\nbad\niv @ mail.ru\n2\n123\n88121234567\n1\n1\n+7(812)123-45-68\n0\nИванович\nМосква\n29.02.1900\n29.02.2000\n1\n0\n" 0)
expect_text("Такой даты не существует")
expect_text("Контакт сохранён. ID 1")
run_menu("1\n0\n" 0)
expect_text("[ID 1] Петров Иван Иванович")
expect_text("iv@mail.ru")
expect_text("+7(812)123-45-68")

# Отмена изменения, отказ от удаления и конец ввода посреди добавления.
file(READ "${data}" before)
run_menu("3\n1\n1\nПётр\n/\n4\n1\n0\n2\nАнна\n" 0)
file(READ "${data}" after)
if(NOT before STREQUAL after)
    message(FATAL_ERROR "Cancelled actions changed the data")
endif()

# Редактирование, запрет удаления последнего телефона и добавление второго контакта.
run_menu("3\n1\n9\n1\n9\n8\n1\n3\n88121234599\n2\nСмирнов\n10\n2\nАнна\nБелова\na@b\n1\n88121234570\n0\n\n\n\n1\n0\n" 0)
expect_text("Последний телефон удалить нельзя")
expect_text("Изменения сохранены")
expect_text("Контакт сохранён. ID 2")
run_menu("5\n2\nсми\n4\nМОСК\n0\n0\n" 0)
expect_text("Контактов: 1")
expect_text("[ID 1] Смирнов Иван")
expect_text("Служебный  88121234599")
run_menu("6\n2\n1\n0\n" 0)
string(FIND "${screen}" "[ID 2] Белова" a)
string(FIND "${screen}" "[ID 1] Смирнов" b)
if(a LESS 0 OR b LESS_EQUAL a)
    message(FATAL_ERROR "Wrong sort order\n${screen}")
endif()

run_menu("4\n1\n1\n0\n" 0)
run_menu("1\n0\n" 0)
expect_text("Загружено контактов: 1")
expect_text("[ID 2] Белова")

# Повреждённый файл не должен быть заменён пустым справочником.
file(WRITE "${data}" "damaged")
run_menu("2\n0\n" 1)
expect_text("Не удалось открыть справочник")
file(READ "${data}" contents)
if(NOT contents STREQUAL "damaged")
    message(FATAL_ERROR "Damaged file was overwritten")
endif()
file(REMOVE "${folder}/input.txt" "${data}")
