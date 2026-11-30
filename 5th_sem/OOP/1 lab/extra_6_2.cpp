#include "mystring.h"

#include <cstdlib>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>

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
    MyString text("abc");
    const MyString& read_only = text;
    static_assert(std::is_same<decltype(*read_only.cbegin()), const char&>::value,
                  "const_iterator must return a const reference");
    static_assert(std::is_same<decltype(*read_only.rcbegin()), const char&>::value,
                  "const_reverse_iterator must return a const reference");

    auto position = text.begin();
    const char first = *position++;
    *position = 'B';
    // Ожидается «PASS: iterator». Постфиксный шаг даёт 'a', после записи строка равна "aBc".
    Check(first == 'a' && text == MyString("aBc"), "iterator");

    // Ожидается «PASS: const_iterator». Прямой обход даёт "aBc".
    Check(std::string(read_only.cbegin(), read_only.cend()) == "aBc", "const_iterator");

    const std::string backward(text.rbegin(), text.rend());
    *text.rbegin() = 'C';
    // Ожидается «PASS: reverse_iterator». Обход даёт "cBa", после записи строка равна "aBC".
    Check(backward == "cBa" && text == MyString("aBC"), "reverse_iterator");

    // Ожидается «PASS: const_reverse_iterator». Обратный обход даёт "CBa".
    Check(std::string(read_only.rcbegin(), read_only.rcend()) == "CBa", "const_reverse_iterator");

    MyString edited("abc");
    edited.insert(std::next(edited.begin()), "!");
    const bool inserted = edited == MyString("a!bc");
    edited.replace(std::next(edited.cbegin()), 1, "?");
    const bool replaced = edited == MyString("a?bc");
    edited.erase(std::next(edited.cbegin()), 1);
    const bool erased = edited == MyString("abc");
    const MyString tail("wxyz");
    edited.append(tail, std::next(tail.cbegin()), 2);
    // Ожидается «PASS: iterator edits». Строка последовательно становится "a!bc", "a?bc", "abc" и "abcxy".
    Check(inserted && replaced && erased && edited == MyString("abcxy"), "iterator edits");

    const auto from = std::next(edited.cbegin());
    // Ожидается «PASS: iterator queries». Получаем подстроку "bc", индекс 3 и символ 'b'.
    Check(edited.substr(from, 2) == MyString("bc") && edited.find("xy", from) == 3 &&
              edited.at(from) == 'b' && edited[from] == 'b',
          "iterator queries");

    const MyString empty;
    // Ожидается «PASS: empty ranges». Начало и конец совпадают в обоих направлениях.
    Check(empty.cbegin() == empty.cend() && empty.rcbegin() == empty.rcend(), "empty ranges");

    bool wrong_owner = false;
    try {
        edited.insert(text.begin(), "!");
    } catch (const std::invalid_argument&) {
        wrong_owner = true;
    }
    // Ожидается «PASS: foreign iterator». Вставка с чужим итератором вызывает исключение.
    Check(wrong_owner && edited == MyString("abcxy"), "foreign iterator");
}
