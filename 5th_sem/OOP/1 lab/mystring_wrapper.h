#ifndef _MYSTRING_WRAPPER_H_
#define _MYSTRING_WRAPPER_H_

class MyString;

namespace mystring_wrapper {

// Selects an overload by its parameters for the C++11 build in test.sh.
template <typename... Args>
struct Select {
    template <typename Return>
    auto Of(Return (MyString::*method)(Args...)) const -> decltype(method) {
        return method;
    }

    template <typename Return>
    auto Of(Return (MyString::*method)(Args...) const) const -> decltype(method) {
        return method;
    }
};

} // namespace mystring_wrapper

#endif // _MYSTRING_WRAPPER_H_
