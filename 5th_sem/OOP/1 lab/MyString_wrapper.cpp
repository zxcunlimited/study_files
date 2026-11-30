#include "mystring_wrapper.h"

#include <pybind11/pybind11.h>

#include "mystring.h"

namespace py = pybind11;

// std::string overloads are left out: a Python str always reaches const char*.
PYBIND11_MODULE(mystring, module) {
    using mystring_wrapper::Select;

    py::class_<MyString>(module, "MyString")
        .def(py::init<>())
        .def(py::init<const char*>())
        .def(py::init<const MyString&>())
        .def(py::init<const char*, int>())
        .def(py::init<const MyString&, int>())
        .def(py::init<int, char>())

        .def("c_str", &MyString::c_str)
        .def("__bytes__", [](const MyString& self) {
            return py::bytes(self.c_str(), self.size());
        })
        .def("size", &MyString::size)
        .def("capacity", &MyString::capacity)
        .def("empty", &MyString::empty)
        .def("clear", &MyString::clear)
        .def("shrink_to_fit", &MyString::shrink_to_fit)

        .def("insert", Select<int, int, char>().Of(&MyString::insert))
        .def("insert", Select<int, const char*>().Of(&MyString::insert))
        .def("insert", Select<int, const MyString&>().Of(&MyString::insert))
        .def("insert", Select<int, const char*, int>().Of(&MyString::insert))
        .def("insert", Select<int, const MyString&, int>().Of(&MyString::insert))
        .def("insert", Select<int, const char*, int, int>().Of(&MyString::insert))
        .def("insert", Select<int, const MyString&, int, int>().Of(&MyString::insert))

        .def("append", Select<int, char>().Of(&MyString::append))
        .def("append", Select<const char*>().Of(&MyString::append))
        .def("append", Select<const MyString&>().Of(&MyString::append))
        .def("append", Select<const char*, int>().Of(&MyString::append))
        .def("append", Select<const MyString&, int>().Of(&MyString::append))
        .def("append", Select<const char*, int, int>().Of(&MyString::append))
        .def("append", Select<const MyString&, int, int>().Of(&MyString::append))

        .def("erase", Select<int, int>().Of(&MyString::erase))

        .def("replace", Select<int, int, const char*>().Of(&MyString::replace))
        .def("replace", Select<int, int, const MyString&>().Of(&MyString::replace))
        .def("replace", Select<int, int, const char*, int>().Of(&MyString::replace))
        .def("replace", Select<int, int, const MyString&, int>().Of(&MyString::replace))
        .def("replace", Select<int, int, const char*, int, int>().Of(&MyString::replace))
        .def("replace", Select<int, int, const MyString&, int, int>().Of(&MyString::replace))

        .def("substr", Select<int>().Of(&MyString::substr))
        .def("substr", Select<int, int>().Of(&MyString::substr))

        .def("compare", &MyString::compare)

        .def("find", Select<const char*>().Of(&MyString::find))
        .def("find", Select<const MyString&>().Of(&MyString::find))
        .def("find", Select<const char*, int>().Of(&MyString::find))
        .def("find", Select<const MyString&, int>().Of(&MyString::find))

        .def("__add__", Select<const char*>().Of(&MyString::operator+), py::is_operator())
        .def("__add__", Select<const MyString&>().Of(&MyString::operator+), py::is_operator())
        .def("__iadd__", Select<const char*>().Of(&MyString::operator+=), py::is_operator())
        .def("__iadd__", Select<const MyString&>().Of(&MyString::operator+=), py::is_operator())

        .def("__eq__", &MyString::operator==, py::is_operator())
        .def("__ne__", &MyString::operator!=, py::is_operator())
        .def("__lt__", &MyString::operator<, py::is_operator())
        .def("__le__", &MyString::operator<=, py::is_operator())
        .def("__gt__", &MyString::operator>, py::is_operator())
        .def("__ge__", &MyString::operator>=, py::is_operator())

        .def("__len__", &MyString::size)
        .def("__str__", &MyString::c_str)
        .def("__getitem__", [](const MyString& self, int index) { return self[index]; })
        .def("__setitem__", [](MyString& self, int index, char symbol) { self[index] = symbol; });
}
