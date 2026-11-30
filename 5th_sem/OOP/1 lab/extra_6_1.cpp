#include "mystring.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {

void Check(bool passed, const char* name) {
    if (!passed) {
        std::cerr << "FAIL: " << name << '\n';
        std::exit(EXIT_FAILURE);
    }
    std::cout << "PASS: " << name << '\n';
}

} // Безымянное пространство имён

int main() {
    MyString source("abc");
    const char* buffer = source.c_str();
    MyString moved(std::move(source));
    // Ожидается «PASS: move constructor». Буфер тот же, исходная строка пуста.
    Check(moved.c_str() == buffer && moved == MyString("abc") &&
              source.empty() && source.capacity() == 0,
          "move constructor");

    MyString assigned("old text");
    assigned = std::move(moved);
    // Ожидается «PASS: move assignment». Старый текст заменён, источник пуст.
    Check(assigned.c_str() == buffer && assigned == MyString("abc") &&
              moved.empty() && moved.capacity() == 0,
          "move assignment");

    const MyString integer(0x1234568);
    const MyString real(0.05);
    // Ожидается «PASS: numeric conversions». Числа преобразуются в "19088744" и "0.05" и обратно.
    Check(integer == MyString("19088744") && integer.to_int() == 19088744 &&
              real == MyString("0.05") && MyString(0.05f) == real &&
              real.to_float() == 0.05f,
          "numeric conversions");

    bool invalid_number = false;
    try {
        MyString("12x").to_int();
    } catch (const MyStringConversionError&) {
        invalid_number = true;
    }
    // Ожидается «PASS: conversion exception». Строка "12x" вызывает исключение.
    Check(invalid_number, "conversion exception");

    MyString text("abc");
    text.at(1) = 'X';
    bool invalid_index = false;
    try {
        text.at(3);
    } catch (const std::out_of_range&) {
        invalid_index = true;
    }
    // Ожидается «PASS: checked access». Получается "aXc", а индекс 3 вызывает исключение.
    Check(text == MyString("aXc") && invalid_index, "checked access");

    const char* file_name = "mystring_extra_6_1_test.txt";
    if (std::filesystem::exists(file_name)) {
        std::cerr << "FAIL: file I/O (temporary file already exists)\n";
        return EXIT_FAILURE;
    }
    {
        std::ofstream output(file_name);
        output << MyString("a b") << '\n';
    }
    MyString restored;
    std::ifstream input(file_name);
    const bool read_line = static_cast<bool>(input >> restored);
    input.close();
    std::filesystem::remove(file_name);
    // Ожидается «PASS: file I/O». После чтения пробел в строке "a b" сохраняется.
    Check(read_line && restored == MyString("a b"), "file I/O");

    const MyString haystack("aaaababa");
    // Ожидается «PASS: substring search». Поиск возвращает 2, 5 и -1.
    Check(haystack.find("aab") == 2 && haystack.find("aba", 4) == 5 &&
              haystack.find("xyz") == -1,
          "substring search");
}
