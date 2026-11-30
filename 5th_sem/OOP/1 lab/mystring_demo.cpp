#include "mystring_demo.h"

#include <iostream>

#include "mystring.h"

__declspec(noinline) void Modify(MyString& str) {
    if (str.length() == 0) {
        str = "A picture is worth a thousand words.";
    }
}

int main() {
    MyString str;
    Modify(str);
    std::cout << "Current string: " << str << "\n" << "Size: " << str.length() << "\n";
    return 0;
}
