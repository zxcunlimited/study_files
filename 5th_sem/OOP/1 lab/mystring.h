#ifndef _MYSTRING_H_
#define _MYSTRING_H_

#include <cstddef>
#include <iosfwd>
#include <iterator>
#include <stdexcept>
#include <string>
#include <type_traits>

#if defined(_WIN32) && defined(MYSTRING_BUILD_DLL)
#define MYSTRING_API __declspec(dllexport)
#elif defined(_WIN32) && defined(MYSTRING_USE_DLL)
#define MYSTRING_API __declspec(dllimport)
#else
#define MYSTRING_API
#endif

class MyStringConversionError : public std::invalid_argument {
public:
    using std::invalid_argument::invalid_argument;
};

class MYSTRING_API MyString {
    template <typename Owner>
    class BasicIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = char;
        using difference_type = std::ptrdiff_t;
        using pointer = typename std::conditional<std::is_const<Owner>::value,
                                                  const char*, char*>::type;
        using reference = typename std::conditional<std::is_const<Owner>::value,
                                                    const char&, char&>::type;

        BasicIterator() noexcept : owner_(nullptr), index_(0) {}

        template <typename OtherOwner,
                  typename std::enable_if<std::is_convertible<OtherOwner*, Owner*>::value,
                  int>::type = 0>
        BasicIterator(const BasicIterator<OtherOwner>& other) noexcept
            : owner_(other.owner_), index_(other.index_) {}

        reference operator*() const {
            if (owner_ == nullptr) {
                throw std::out_of_range("MyString: iterator is not bound to a string");
            }
            return (*owner_)[index_];
        }

        pointer operator->() const {
            return &**this;
        }

        BasicIterator& operator++() {
            if (owner_ == nullptr || index_ >= owner_->size()) {
                throw std::out_of_range("MyString: cannot advance iterator");
            }
            ++index_;
            return *this;
        }

        BasicIterator operator++(int) {
            BasicIterator previous(*this);
            ++*this;
            return previous;
        }

        BasicIterator& operator--() {
            if (owner_ == nullptr || index_ == 0) {
                throw std::out_of_range("MyString: cannot retreat iterator");
            }
            --index_;
            return *this;
        }

        BasicIterator operator--(int) {
            BasicIterator previous(*this);
            --*this;
            return previous;
        }

        template <typename OtherOwner>
        bool operator==(const BasicIterator<OtherOwner>& other) const noexcept {
            return owner_ == other.owner_ && index_ == other.index_;
        }

        template <typename OtherOwner>
        bool operator!=(const BasicIterator<OtherOwner>& other) const noexcept {
            return !(*this == other);
        }

    private:
        friend class MyString;
        template <typename>
        friend class BasicIterator;

        BasicIterator(Owner* owner, int index) noexcept : owner_(owner), index_(index) {}

        Owner* owner_;
        int index_;
    };

public:
    // Structural changes and moves invalidate the affected string iterators.
    using iterator = BasicIterator<MyString>;
    using const_iterator = BasicIterator<const MyString>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    MyString();
    MyString(const char* source);
    MyString(const std::string& source);
    MyString(const MyString& source);
    MyString(MyString&& source) noexcept;
    MyString(const char* source, int count);
    MyString(const std::string& source, int count);
    MyString(const MyString& source, int count);
    MyString(int count, char symbol);
    explicit MyString(int value);
    explicit MyString(float value);
    explicit MyString(double value);
    ~MyString();

    MyString& operator=(const char* source);
    MyString& operator=(const std::string& source);
    MyString& operator=(const MyString& source);
    MyString& operator=(MyString&& source) noexcept;
    MyString& operator=(char symbol);

    const char* c_str() const;
    int size() const;
    int length() const;
    int capacity() const;
    bool empty() const;

    iterator begin() noexcept;
    iterator end() noexcept;
    const_iterator begin() const noexcept;
    const_iterator end() const noexcept;
    const_iterator cbegin() const noexcept;
    const_iterator cend() const noexcept;
    reverse_iterator rbegin() noexcept;
    reverse_iterator rend() noexcept;
    const_reverse_iterator rbegin() const noexcept;
    const_reverse_iterator rend() const noexcept;
    const_reverse_iterator rcbegin() const noexcept;
    const_reverse_iterator rcend() const noexcept;

    void clear();
    void shrink_to_fit();

    MyString& insert(int index, int count, char symbol);
    MyString& insert(int index, const char* source);
    MyString& insert(int index, const std::string& source);
    MyString& insert(int index, const MyString& source);
    MyString& insert(int index, const char* source, int count);
    MyString& insert(int index, const std::string& source, int count);
    MyString& insert(int index, const MyString& source, int count);
    MyString& insert(int index, const char* source, int source_index, int count);
    MyString& insert(int index, const std::string& source, int source_index, int count);
    MyString& insert(int index, const MyString& source, int source_index, int count);

    MyString& insert(const_iterator position, int count, char symbol);
    MyString& insert(const_iterator position, const char* source);
    MyString& insert(const_iterator position, const std::string& source);
    MyString& insert(const_iterator position, const MyString& source);
    MyString& insert(const_iterator position, const char* source, int count);
    MyString& insert(const_iterator position, const std::string& source, int count);
    MyString& insert(const_iterator position, const MyString& source, int count);
    MyString& insert(const_iterator position, const char* source, int source_index, int count);
    MyString& insert(const_iterator position, const std::string& source, int source_index,
                     int count);
    MyString& insert(const_iterator position, const MyString& source, int source_index, int count);
    // Source positions must belong to the source. C-string sources must be null-terminated.
    MyString& insert(const_iterator position, const char* source, const char* source_position,
                     int count);
    MyString& insert(const_iterator position, const std::string& source,
                     std::string::const_iterator source_position, int count);
    MyString& insert(const_iterator position, const MyString& source, const_iterator source_position,
                     int count);

    MyString& append(int count, char symbol);
    MyString& append(const char* source);
    MyString& append(const std::string& source);
    MyString& append(const MyString& source);
    MyString& append(const char* source, int count);
    MyString& append(const std::string& source, int count);
    MyString& append(const MyString& source, int count);
    MyString& append(const char* source, int source_index, int count);
    MyString& append(const std::string& source, int source_index, int count);
    MyString& append(const MyString& source, int source_index, int count);
    MyString& append(const char* source, const char* source_position, int count);
    MyString& append(const std::string& source, std::string::const_iterator source_position,
                     int count);
    MyString& append(const MyString& source, const_iterator source_position, int count);

    MyString& erase(int index, int count);
    MyString& erase(const_iterator position, int count);

    MyString& replace(int index, int count, const char* source);
    MyString& replace(int index, int count, const std::string& source);
    MyString& replace(int index, int count, const MyString& source);
    MyString& replace(int index, int count, const char* source, int source_count);
    MyString& replace(int index, int count, const std::string& source, int source_count);
    MyString& replace(int index, int count, const MyString& source, int source_count);
    MyString& replace(int index, int count, const char* source, int source_index, int source_count);
    MyString& replace(int index, int count, const std::string& source,
                      int source_index, int source_count);
    MyString& replace(int index, int count, const MyString& source,
                      int source_index, int source_count);

    MyString& replace(const_iterator position, int count, const char* source);
    MyString& replace(const_iterator position, int count, const std::string& source);
    MyString& replace(const_iterator position, int count, const MyString& source);
    MyString& replace(const_iterator position, int count, const char* source, int source_count);
    MyString& replace(const_iterator position, int count, const std::string& source,
                      int source_count);
    MyString& replace(const_iterator position, int count, const MyString& source, int source_count);
    MyString& replace(const_iterator position, int count, const char* source,
                      int source_index, int source_count);
    MyString& replace(const_iterator position, int count, const std::string& source,
                      int source_index, int source_count);
    MyString& replace(const_iterator position, int count, const MyString& source,
                      int source_index, int source_count);
    MyString& replace(const_iterator position, int count, const char* source,
                      const char* source_position, int source_count);
    MyString& replace(const_iterator position, int count, const std::string& source,
                      std::string::const_iterator source_position, int source_count);
    MyString& replace(const_iterator position, int count, const MyString& source,
                      const_iterator source_position, int source_count);

    MyString substr(int index) const;
    MyString substr(int index, int count) const;
    MyString substr(const_iterator position) const;
    MyString substr(const_iterator position, int count) const;

    MyString operator+(const char* source) const;
    MyString operator+(const std::string& source) const;
    MyString operator+(const MyString& source) const;

    MyString& operator+=(const char* source);
    MyString& operator+=(const std::string& source);
    MyString& operator+=(const MyString& source);

    char& operator[](int index);
    const char& operator[](int index) const;
    char& operator[](const_iterator position);
    const char& operator[](const_iterator position) const;
    char& at(int index);
    const char& at(int index) const;
    char& at(const_iterator position);
    const char& at(const_iterator position) const;

    int to_int() const;
    float to_float() const;

    // Lexicographic order, returns -1, 0 or 1.
    int compare(const MyString& other) const;

    bool operator>(const MyString& other) const;
    bool operator<(const MyString& other) const;
    bool operator>=(const MyString& other) const;
    bool operator<=(const MyString& other) const;
    bool operator!=(const MyString& other) const;
    bool operator==(const MyString& other) const;

    // Returns the index of the first occurrence or -1 if there is none.
    int find(const char* source) const;
    int find(const std::string& source) const;
    int find(const MyString& source) const;
    int find(const char* source, int index) const;
    int find(const std::string& source, int index) const;
    int find(const MyString& source, int index) const;
    int find(const char* source, const_iterator position) const;
    int find(const std::string& source, const_iterator position) const;
    int find(const MyString& source, const_iterator position) const;

private:
    // Characters of a source string. All three source types convert to it,
    // which keeps each public overload down to a single line.
    struct SourceView;

    static SourceView PartOf(const SourceView& source, int source_index, int count);
    // Reads no further than source_index + count: the source may lack '\0'.
    static SourceView PartOf(const char* source, int source_index, int count);

    // Moves the characters into a new buffer of exactly new_capacity bytes.
    void Reallocate(int new_capacity);
    // Grows the buffer to fit required_size characters, never shrinks it.
    void EnsureCapacity(int required_size);
    // Replaces count characters at index with a gap of inserted_size characters
    // and shifts the tail. The only place where stored characters are moved.
    void OpenGap(int index, int count, int inserted_size);
    // Writes source over the gap. The source may point into this string.
    MyString& ReplaceRange(int index, int count, const SourceView& source);
    MyString& FillRange(int index, int count, int symbol_count, char symbol);
    bool PointsToOwnBuffer(const char* source) const;
    MyString ConcatenatedWith(const SourceView& source) const;
    int FindFrom(const SourceView& source, int index) const;
    int IndexOf(const_iterator position) const;

    char* data_;
    int size_;
    int capacity_;
};

MYSTRING_API std::ostream& operator<<(std::ostream& stream, const MyString& value);
// Reads one line, preserving spaces and leaving value unchanged on failure.
MYSTRING_API std::istream& operator>>(std::istream& stream, MyString& value);

#undef MYSTRING_API

#endif // _MYSTRING_H_
