#include "mystring.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <memory>
#include <ostream>
#include <sstream>
#include <utility>

namespace {

// One position is reserved for the '\0'.
constexpr int cMaxSize = std::numeric_limits<int>::max() - 1;

void ValidateCount(int count) {
    if (count < 0) {
        throw std::invalid_argument("MyString: count must not be negative");
    }
}

void ValidateSource(const char* source) {
    if (source == nullptr) {
        throw std::invalid_argument("MyString: source must not be null");
    }
}

void ValidateIndex(int index, int size) {
    if (index < 0 || index > size) {
        throw std::out_of_range("MyString: index is out of range");
    }
}

int ClampCount(int count, int available) {
    ValidateCount(count);
    return count < available ? count : available;
}

int ToStringSize(std::size_t size) {
    if (size > static_cast<std::size_t>(cMaxSize)) {
        throw std::length_error("MyString: string is too long");
    }
    return static_cast<int>(size);
}

int CStringSize(const char* source) {
    ValidateSource(source);
    return ToStringSize(std::strlen(source));
}

int SourceIndex(const char* source, const char* position) {
    ValidateSource(source);
    int index = 0;
    while (source + index != position) {
        if (source[index] == '\0') {
            throw std::invalid_argument("MyString: iterator is outside the source string");
        }
        if (index == cMaxSize) {
            throw std::length_error("MyString: string is too long");
        }
        ++index;
    }
    return index;
}

int SourceIndex(const std::string& source, std::string::const_iterator position) {
    // As with standard string operations, position must belong to source.
    return ToStringSize(static_cast<std::size_t>(position - source.cbegin()));
}

// Analog of std::strlen that does not read beyond the limit.
int BoundedCStringSize(const char* source, int limit) {
    int size = 0;
    while (size < limit && source[size] != '\0') {
        ++size;
    }
    return size;
}

template <typename Number>
bool ReadNumber(const std::string& text, Number& value) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    if (!(input >> value) || !std::isfinite(value)) {
        return false;
    }
    input >> std::ws;
    return input.eof();
}

template <typename Number>
Number ParseNumber(const MyString& text) {
    Number value{};
    if (!ReadNumber(std::string(text.c_str(), text.size()), value)) {
        throw MyStringConversionError("MyString: invalid numeric conversion");
    }
    return value;
}

template <typename Real>
std::string FormatReal(Real value) {
    if (!std::isfinite(value)) {
        throw MyStringConversionError("MyString: expected a finite number");
    }

    std::ostringstream output;
    output.imbue(std::locale::classic());
    std::string text;
    // Increase precision only if parsing the text would change the value.
    for (int digits = std::numeric_limits<Real>::digits10; digits <= std::numeric_limits<Real>::max_digits10; ++digits) {
        output.str("");
        output << std::setprecision(digits) << value;
        text = output.str();
        Real parsed{};
        if (ReadNumber(text, parsed) && parsed == value) {
            break;
        }
    }
    return text;
}

// For one pattern the Aho-Corasick trie has one branch. A state is the
// matched prefix length. A missing transition follows a suffix link.
int FollowTransition(const char* pattern, const int* suffix_links, int state, char symbol) {
    while (state > 0 && pattern[state] != symbol) {
        state = suffix_links[state - 1];
    }
    return pattern[state] == symbol ? state + 1 : 0;
}

} // namespace

struct MyString::SourceView {
    SourceView(const char* source) : data(source), size(CStringSize(source)) {}
    SourceView(const std::string& source)
        : data(source.data()), size(ToStringSize(source.size())) {}
    SourceView(const MyString& source) : data(source.c_str()), size(source.size()) {}
    SourceView(const char* source, int source_size) : data(source), size(source_size) {}

    const char* data;
    int size;
};

MyString::MyString() : data_(nullptr), size_(0), capacity_(0) {}

MyString::MyString(const char* source) : MyString() {
    ReplaceRange(0, 0, source);
}

MyString::MyString(const std::string& source) : MyString() {
    ReplaceRange(0, 0, source);
}

MyString::MyString(const MyString& source) : MyString() {
    ReplaceRange(0, 0, source);
}

MyString::MyString(MyString&& source) noexcept : MyString() {
    *this = std::move(source);
}

MyString::MyString(const char* source, int count) : MyString() {
    ReplaceRange(0, 0, PartOf(source, 0, count));
}

MyString::MyString(const std::string& source, int count) : MyString() {
    ReplaceRange(0, 0, PartOf(source, 0, count));
}

MyString::MyString(const MyString& source, int count) : MyString() {
    ReplaceRange(0, 0, PartOf(source, 0, count));
}

MyString::MyString(int count, char symbol) : MyString() {
    FillRange(0, 0, count, symbol);
}

MyString::MyString(int value) : MyString(std::to_string(value)) {}

MyString::MyString(float value) : MyString(FormatReal(value)) {}

MyString::MyString(double value) : MyString(FormatReal(value)) {}

MyString::~MyString() {
    delete[] data_;
}

MyString& MyString::operator=(const char* source) {
    return ReplaceRange(0, size_, source);
}

MyString& MyString::operator=(const std::string& source) {
    return ReplaceRange(0, size_, source);
}

MyString& MyString::operator=(const MyString& source) {
    return ReplaceRange(0, size_, source);
}

MyString& MyString::operator=(MyString&& source) noexcept {
    if (this != &source) {
        delete[] data_;
        data_ = source.data_;
        size_ = source.size_;
        capacity_ = source.capacity_;
        source.data_ = nullptr;
        source.size_ = 0;
        source.capacity_ = 0;
    }
    return *this;
}

MyString& MyString::operator=(char symbol) {
    return FillRange(0, size_, 1, symbol);
}

const char* MyString::c_str() const {
    return data_ != nullptr ? data_ : "";
}

int MyString::size() const {
    return size_;
}

int MyString::length() const {
    return size();
}

int MyString::capacity() const {
    return capacity_;
}

bool MyString::empty() const {
    return size_ == 0;
}

MyString::iterator MyString::begin() noexcept {
    return iterator(this, 0);
}

MyString::iterator MyString::end() noexcept {
    return iterator(this, size_);
}

MyString::const_iterator MyString::begin() const noexcept {
    return cbegin();
}

MyString::const_iterator MyString::end() const noexcept {
    return cend();
}

MyString::const_iterator MyString::cbegin() const noexcept {
    return const_iterator(this, 0);
}

MyString::const_iterator MyString::cend() const noexcept {
    return const_iterator(this, size_);
}

MyString::reverse_iterator MyString::rbegin() noexcept {
    return reverse_iterator(end());
}

MyString::reverse_iterator MyString::rend() noexcept {
    return reverse_iterator(begin());
}

MyString::const_reverse_iterator MyString::rbegin() const noexcept {
    return rcbegin();
}

MyString::const_reverse_iterator MyString::rend() const noexcept {
    return rcend();
}

MyString::const_reverse_iterator MyString::rcbegin() const noexcept {
    return const_reverse_iterator(cend());
}

MyString::const_reverse_iterator MyString::rcend() const noexcept {
    return const_reverse_iterator(cbegin());
}

void MyString::clear() {
    OpenGap(0, size_, 0);
}

void MyString::shrink_to_fit() {
    const int fitted_capacity = size_ > 0 ? size_ + 1 : 0;
    if (fitted_capacity != capacity_) {
        Reallocate(fitted_capacity);
    }
}

MyString& MyString::insert(int index, int count, char symbol) {
    return FillRange(index, 0, count, symbol);
}

MyString& MyString::insert(int index, const char* source) {
    return ReplaceRange(index, 0, source);
}

MyString& MyString::insert(int index, const std::string& source) {
    return ReplaceRange(index, 0, source);
}

MyString& MyString::insert(int index, const MyString& source) {
    return ReplaceRange(index, 0, source);
}

MyString& MyString::insert(int index, const char* source, int count) {
    return ReplaceRange(index, 0, PartOf(source, 0, count));
}

MyString& MyString::insert(int index, const std::string& source, int count) {
    return ReplaceRange(index, 0, PartOf(source, 0, count));
}

MyString& MyString::insert(int index, const MyString& source, int count) {
    return ReplaceRange(index, 0, PartOf(source, 0, count));
}

MyString& MyString::insert(int index, const char* source, int source_index, int count) {
    return ReplaceRange(index, 0, PartOf(source, source_index, count));
}

MyString& MyString::insert(int index, const std::string& source, int source_index, int count) {
    return ReplaceRange(index, 0, PartOf(source, source_index, count));
}

MyString& MyString::insert(int index, const MyString& source, int source_index, int count) {
    return ReplaceRange(index, 0, PartOf(source, source_index, count));
}

MyString& MyString::insert(const_iterator position, int count, char symbol) {
    return insert(IndexOf(position), count, symbol);
}

MyString& MyString::insert(const_iterator position, const char* source) {
    return insert(IndexOf(position), source);
}

MyString& MyString::insert(const_iterator position, const std::string& source) {
    return insert(IndexOf(position), source);
}

MyString& MyString::insert(const_iterator position, const MyString& source) {
    return insert(IndexOf(position), source);
}

MyString& MyString::insert(const_iterator position, const char* source, int count) {
    return insert(IndexOf(position), source, count);
}

MyString& MyString::insert(const_iterator position, const std::string& source, int count) {
    return insert(IndexOf(position), source, count);
}

MyString& MyString::insert(const_iterator position, const MyString& source, int count) {
    return insert(IndexOf(position), source, count);
}

MyString& MyString::insert(const_iterator position, const char* source, int source_index,
                           int count) {
    return insert(IndexOf(position), source, source_index, count);
}

MyString& MyString::insert(const_iterator position, const std::string& source, int source_index,
                           int count) {
    return insert(IndexOf(position), source, source_index, count);
}

MyString& MyString::insert(const_iterator position, const MyString& source, int source_index,
                           int count) {
    return insert(IndexOf(position), source, source_index, count);
}

MyString& MyString::insert(const_iterator position, const char* source,
                           const char* source_position, int count) {
    return insert(IndexOf(position), source, SourceIndex(source, source_position), count);
}

MyString& MyString::insert(const_iterator position, const std::string& source,
                           std::string::const_iterator source_position, int count) {
    return insert(IndexOf(position), source, SourceIndex(source, source_position), count);
}

MyString& MyString::insert(const_iterator position, const MyString& source,
                           const_iterator source_position, int count) {
    return insert(IndexOf(position), source, source.IndexOf(source_position), count);
}

MyString& MyString::append(int count, char symbol) {
    return FillRange(size_, 0, count, symbol);
}

MyString& MyString::append(const char* source) {
    return ReplaceRange(size_, 0, source);
}

MyString& MyString::append(const std::string& source) {
    return ReplaceRange(size_, 0, source);
}

MyString& MyString::append(const MyString& source) {
    return ReplaceRange(size_, 0, source);
}

MyString& MyString::append(const char* source, int count) {
    return ReplaceRange(size_, 0, PartOf(source, 0, count));
}

MyString& MyString::append(const std::string& source, int count) {
    return ReplaceRange(size_, 0, PartOf(source, 0, count));
}

MyString& MyString::append(const MyString& source, int count) {
    return ReplaceRange(size_, 0, PartOf(source, 0, count));
}

MyString& MyString::append(const char* source, int source_index, int count) {
    return ReplaceRange(size_, 0, PartOf(source, source_index, count));
}

MyString& MyString::append(const std::string& source, int source_index, int count) {
    return ReplaceRange(size_, 0, PartOf(source, source_index, count));
}

MyString& MyString::append(const MyString& source, int source_index, int count) {
    return ReplaceRange(size_, 0, PartOf(source, source_index, count));
}

MyString& MyString::append(const char* source, const char* source_position, int count) {
    return append(source, SourceIndex(source, source_position), count);
}

MyString& MyString::append(const std::string& source, std::string::const_iterator source_position,
                           int count) {
    return append(source, SourceIndex(source, source_position), count);
}

MyString& MyString::append(const MyString& source, const_iterator source_position, int count) {
    return append(source, source.IndexOf(source_position), count);
}

MyString& MyString::erase(int index, int count) {
    return ReplaceRange(index, count, "");
}

MyString& MyString::erase(const_iterator position, int count) {
    return erase(IndexOf(position), count);
}

MyString& MyString::replace(int index, int count, const char* source) {
    return ReplaceRange(index, count, source);
}

MyString& MyString::replace(int index, int count, const std::string& source) {
    return ReplaceRange(index, count, source);
}

MyString& MyString::replace(int index, int count, const MyString& source) {
    return ReplaceRange(index, count, source);
}

MyString& MyString::replace(int index, int count, const char* source, int source_count) {
    return ReplaceRange(index, count, PartOf(source, 0, source_count));
}

MyString& MyString::replace(int index, int count, const std::string& source, int source_count) {
    return ReplaceRange(index, count, PartOf(source, 0, source_count));
}

MyString& MyString::replace(int index, int count, const MyString& source, int source_count) {
    return ReplaceRange(index, count, PartOf(source, 0, source_count));
}

MyString& MyString::replace(int index, int count, const char* source,
                            int source_index, int source_count) {
    return ReplaceRange(index, count, PartOf(source, source_index, source_count));
}

MyString& MyString::replace(int index, int count, const std::string& source,
                            int source_index, int source_count) {
    return ReplaceRange(index, count, PartOf(source, source_index, source_count));
}

MyString& MyString::replace(int index, int count, const MyString& source,
                            int source_index, int source_count) {
    return ReplaceRange(index, count, PartOf(source, source_index, source_count));
}

MyString& MyString::replace(const_iterator position, int count, const char* source) {
    return replace(IndexOf(position), count, source);
}

MyString& MyString::replace(const_iterator position, int count, const std::string& source) {
    return replace(IndexOf(position), count, source);
}

MyString& MyString::replace(const_iterator position, int count, const MyString& source) {
    return replace(IndexOf(position), count, source);
}

MyString& MyString::replace(const_iterator position, int count, const char* source,
                            int source_count) {
    return replace(IndexOf(position), count, source, source_count);
}

MyString& MyString::replace(const_iterator position, int count, const std::string& source,
                            int source_count) {
    return replace(IndexOf(position), count, source, source_count);
}

MyString& MyString::replace(const_iterator position, int count, const MyString& source,
                            int source_count) {
    return replace(IndexOf(position), count, source, source_count);
}

MyString& MyString::replace(const_iterator position, int count, const char* source,
                            int source_index, int source_count) {
    return replace(IndexOf(position), count, source, source_index, source_count);
}

MyString& MyString::replace(const_iterator position, int count, const std::string& source,
                            int source_index, int source_count) {
    return replace(IndexOf(position), count, source, source_index, source_count);
}

MyString& MyString::replace(const_iterator position, int count, const MyString& source,
                            int source_index, int source_count) {
    return replace(IndexOf(position), count, source, source_index, source_count);
}

MyString& MyString::replace(const_iterator position, int count, const char* source,
                            const char* source_position, int source_count) {
    return replace(IndexOf(position), count, source, SourceIndex(source, source_position),
                   source_count);
}

MyString& MyString::replace(const_iterator position, int count, const std::string& source,
                            std::string::const_iterator source_position, int source_count) {
    return replace(IndexOf(position), count, source, SourceIndex(source, source_position),
                   source_count);
}

MyString& MyString::replace(const_iterator position, int count, const MyString& source,
                            const_iterator source_position, int source_count) {
    return replace(IndexOf(position), count, source, source.IndexOf(source_position),
                   source_count);
}

MyString MyString::substr(int index) const {
    return substr(index, size_);
}

MyString MyString::substr(int index, int count) const {
    MyString result;
    result.ReplaceRange(0, 0, PartOf(*this, index, count));
    return result;
}

MyString MyString::substr(const_iterator position) const {
    return substr(IndexOf(position));
}

MyString MyString::substr(const_iterator position, int count) const {
    return substr(IndexOf(position), count);
}

MyString MyString::operator+(const char* source) const {
    return ConcatenatedWith(source);
}

MyString MyString::operator+(const std::string& source) const {
    return ConcatenatedWith(source);
}

MyString MyString::operator+(const MyString& source) const {
    return ConcatenatedWith(source);
}

MyString& MyString::operator+=(const char* source) {
    return append(source);
}

MyString& MyString::operator+=(const std::string& source) {
    return append(source);
}

MyString& MyString::operator+=(const MyString& source) {
    return append(source);
}

char& MyString::operator[](int index) {
    return const_cast<char&>(static_cast<const MyString&>(*this)[index]);
}

const char& MyString::operator[](int index) const {
    if (index < 0 || index >= size_) {
        throw std::out_of_range("MyString: index is out of range");
    }
    return data_[index];
}

char& MyString::operator[](const_iterator position) {
    return (*this)[IndexOf(position)];
}

const char& MyString::operator[](const_iterator position) const {
    return (*this)[IndexOf(position)];
}

char& MyString::at(int index) {
    return (*this)[index];
}

const char& MyString::at(int index) const {
    return (*this)[index];
}

char& MyString::at(const_iterator position) {
    return (*this)[position];
}

const char& MyString::at(const_iterator position) const {
    return (*this)[position];
}

int MyString::to_int() const {
    return ParseNumber<int>(*this);
}

float MyString::to_float() const {
    return ParseNumber<float>(*this);
}

int MyString::compare(const MyString& other) const {
    const int common_size = size_ < other.size_ ? size_ : other.size_;
    const int order = std::memcmp(c_str(), other.c_str(), common_size);
    if (order != 0) {
        return order < 0 ? -1 : 1;
    }
    if (size_ == other.size_) {
        return 0;
    }
    return size_ < other.size_ ? -1 : 1;
}

bool MyString::operator>(const MyString& other) const {
    return compare(other) > 0;
}

bool MyString::operator<(const MyString& other) const {
    return compare(other) < 0;
}

bool MyString::operator>=(const MyString& other) const {
    return compare(other) >= 0;
}

bool MyString::operator<=(const MyString& other) const {
    return compare(other) <= 0;
}

bool MyString::operator!=(const MyString& other) const {
    return compare(other) != 0;
}

bool MyString::operator==(const MyString& other) const {
    return compare(other) == 0;
}

int MyString::find(const char* source) const {
    return FindFrom(source, 0);
}

int MyString::find(const std::string& source) const {
    return FindFrom(source, 0);
}

int MyString::find(const MyString& source) const {
    return FindFrom(source, 0);
}

int MyString::find(const char* source, int index) const {
    return FindFrom(source, index);
}

int MyString::find(const std::string& source, int index) const {
    return FindFrom(source, index);
}

int MyString::find(const MyString& source, int index) const {
    return FindFrom(source, index);
}

int MyString::find(const char* source, const_iterator position) const {
    return find(source, IndexOf(position));
}

int MyString::find(const std::string& source, const_iterator position) const {
    return find(source, IndexOf(position));
}

int MyString::find(const MyString& source, const_iterator position) const {
    return find(source, IndexOf(position));
}

int MyString::IndexOf(const_iterator position) const {
    if (position.owner_ != this) {
        throw std::invalid_argument("MyString: iterator does not belong to this string");
    }
    return position.index_;
}

// Cuts out a part of the source string and returns it as a SourceView.
MyString::SourceView MyString::PartOf(const SourceView& source, int source_index, int count) {
    ValidateIndex(source_index, source.size);
    return SourceView(source.data + source_index, ClampCount(count, source.size - source_index));
}

MyString::SourceView MyString::PartOf(const char* source, int source_index, int count) {
    ValidateSource(source);
    ValidateIndex(source_index, cMaxSize);
    const int scan_limit = count < cMaxSize - source_index ? source_index + count : cMaxSize;
    return PartOf(SourceView(source, BoundedCStringSize(source, scan_limit)), source_index, count);
}

void MyString::Reallocate(int new_capacity) {
    char* new_data = nullptr;
    if (new_capacity > 0) {
        new_data = new char[new_capacity];
        if (size_ > 0) {
            std::memcpy(new_data, data_, size_);
        }
        new_data[size_] = '\0';
    }
    delete[] data_;
    data_ = new_data;
    capacity_ = new_capacity;
}

void MyString::EnsureCapacity(int required_size) {
    if (required_size > 0 && required_size + 1 > capacity_) {
        Reallocate(required_size + 1);
    }
}

// Opens a gap of inserted_size characters at the given index, removing count characters.
// Example: inserting "@@" at index 1 opens a gap in "aaaaa": "a??aaaa".
void MyString::OpenGap(int index, int count, int inserted_size) {
    ValidateIndex(index, size_);
    const int removed_size = ClampCount(count, size_ - index);
    const int kept_size = size_ - removed_size;
    if (inserted_size > cMaxSize - kept_size) {
        throw std::length_error("MyString: string is too long");
    }

    EnsureCapacity(kept_size + inserted_size);
    if (data_ == nullptr) {
        return;
    }
    std::memmove(data_ + index + inserted_size, data_ + index + removed_size,
                 size_ - index - removed_size);
    size_ = kept_size + inserted_size;
    data_[size_] = '\0';
}

// Writes source over the gap, works in pair with OpenGap, or in initialization.
MyString& MyString::ReplaceRange(int index, int count, const SourceView& source) {
    // Opening the gap can overwrite or invalidate a source in this buffer.
    if (PointsToOwnBuffer(source.data)) {
        MyString source_copy;
        source_copy.ReplaceRange(0, 0, source);
        return ReplaceRange(index, count, source_copy);
    }
    OpenGap(index, count, source.size);
    if (source.size > 0) {
        std::memcpy(data_ + index, source.data, source.size);
    }
    return *this;
}

// Fills the gap with a symbol, works in pair with OpenGap, or in initialization.
MyString& MyString::FillRange(int index, int count, int symbol_count, char symbol) {
    ValidateCount(symbol_count);
    OpenGap(index, count, symbol_count);
    if (symbol_count > 0) {
        std::memset(data_ + index, symbol, symbol_count);
    }
    return *this;
}

bool MyString::PointsToOwnBuffer(const char* source) const {
    const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(source);
    const std::uintptr_t begin = reinterpret_cast<std::uintptr_t>(data_);
    return data_ != nullptr && address >= begin && address < begin + capacity_;
}

// Concatenates this string with the source and returns the result, used in operator+.
MyString MyString::ConcatenatedWith(const SourceView& source) const {
    MyString result(*this);
    result.ReplaceRange(result.size_, 0, source);
    return result;
}

int MyString::FindFrom(const SourceView& source, int index) const {
    ValidateIndex(index, size_);
    if (source.size == 0) {
        return index;
    }
    if (source.size > size_ - index) {
        return -1;
    }

    std::unique_ptr<int[]> suffix_links(new int[source.size]);
    suffix_links[0] = 0;
    for (int state = 1; state < source.size; ++state) {
        suffix_links[state] = FollowTransition(source.data, suffix_links.get(),
                                               suffix_links[state - 1], source.data[state]);
    }

    int matched = 0;
    for (int position = index; position < size_; ++position) {
        matched = FollowTransition(source.data, suffix_links.get(), matched, data_[position]);
        if (matched == source.size) {
            return position - source.size + 1;
        }
    }
    return -1;
}

std::ostream& operator<<(std::ostream& stream, const MyString& value) {
    return stream.write(value.c_str(), value.size());
}

std::istream& operator>>(std::istream& stream, MyString& value) {
    std::string line;
    if (std::getline(stream, line)) {
        value = line;
    }
    return stream;
}
