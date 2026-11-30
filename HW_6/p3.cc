#ifndef DYNARRAY_HPP
#define DYNARRAY_HPP

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T>
class Dynarray
{
    static_assert(!std::is_reference_v<T>,
                  "Dynarray element type must not be a reference");
    static_assert(!std::is_const_v<T> && !std::is_volatile_v<T>,
                  "Dynarray element type must not be const or volatile");

public:
    using size_type = std::size_t;
    using value_type = T;
    using pointer = value_type *;
    using reference = value_type &;
    using const_pointer = const value_type *;
    using const_reference = const value_type &;
    using difference_type = std::ptrdiff_t;
    using iterator = pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
    size_type size_;
    pointer data_;

public:
    Dynarray() : size_(0), data_(nullptr) {}

    explicit Dynarray(size_type n)
        : size_(n), data_(n == 0 ? nullptr : new value_type[n]{}) {}

    Dynarray(size_type n, const_reference x) : Dynarray(n)
    {
        for (size_type i = 0; i < size_; i++)
        {
            data_[i] = x;
        }
    }

    template <typename ForwardIter,
              typename = std::enable_if_t<std::is_base_of_v<
                  std::forward_iterator_tag,
                  typename std::iterator_traits<ForwardIter>::iterator_category>>>
    Dynarray(ForwardIter begin, ForwardIter end)
        : Dynarray(begin == end ? 0 : static_cast<size_type>(std::distance(begin, end)))
    {
        for (size_type i = 0; i < size_; i++, ++begin)
        {
            data_[i] = *begin;
        }
    }

    Dynarray(const Dynarray &other) : Dynarray(other.size_)
    {
        for (size_type i = 0; i < size_; i++)
        {
            data_[i] = other.data_[i];
        }
    }

    Dynarray(Dynarray &&other) noexcept
        : size_(other.size_), data_(other.data_)
    {
        other.size_ = 0;
        other.data_ = nullptr;
    }

    Dynarray &operator=(const Dynarray &other)
    {
        if (this == &other)
        {
            return *this;
        }

        Dynarray copy(other);
        std::swap(size_, copy.size_);
        std::swap(data_, copy.data_);
        return *this;
    }

    Dynarray &operator=(Dynarray &&other) noexcept
    {
        if (this == &other)
        {
            return *this;
        }

        delete[] data_;
        data_ = other.data_;
        size_ = other.size_;
        other.data_ = nullptr;
        other.size_ = 0;
        return *this;
    }

    ~Dynarray()
    {
        delete[] data_;
    }

    size_type size() const
    {
        return size_;
    }

    bool empty() const
    {
        return size_ == 0;
    }

    reference at(size_type i)
    {
        if (i >= size_)
        {
            throw std::out_of_range{"Dynarray index out of range!"};
        }
        return data_[i];
    }

    const_reference at(size_type i) const
    {
        if (i >= size_)
        {
            throw std::out_of_range{"Dynarray index out of range!"};
        }
        return data_[i];
    }

    reference operator[](size_type i)
    {
        return data_[i];
    }

    const_reference operator[](size_type i) const
    {
        return data_[i];
    }

    iterator begin()
    {
        return data_;
    }

    const_iterator begin() const
    {
        return data_;
    }

    iterator end()
    {
        return size_ == 0 ? data_ : data_ + size_;
    }

    const_iterator end() const
    {
        return size_ == 0 ? data_ : data_ + size_;
    }

    const_iterator cbegin() const
    {
        return begin();
    }

    const_iterator cend() const
    {
        return end();
    }

    reverse_iterator rbegin()
    {
        return reverse_iterator(end());
    }

    const_reverse_iterator rbegin() const
    {
        return const_reverse_iterator(end());
    }

    reverse_iterator rend()
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator rend() const
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crbegin() const
    {
        return rbegin();
    }

    const_reverse_iterator crend() const
    {
        return rend();
    }
};

template <typename ForwardIter,
          typename = std::enable_if_t<std::is_base_of_v<
              std::forward_iterator_tag,
              typename std::iterator_traits<ForwardIter>::iterator_category>>>
Dynarray(ForwardIter, ForwardIter)
    -> Dynarray<typename std::iterator_traits<ForwardIter>::value_type>;

template <typename T>
bool operator==(const Dynarray<T> &a, const Dynarray<T> &b)
{
    return a.size() == b.size() &&
           (a.empty() || std::equal(a.begin(), a.end(), b.begin()));
}

template <typename T>
bool operator!=(const Dynarray<T> &a, const Dynarray<T> &b)
{
    return !(a == b);
}

template <typename T>
bool operator<(const Dynarray<T> &a, const Dynarray<T> &b)
{
    if (a.empty() || b.empty())
    {
        return a.empty() && !b.empty();
    }
    return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename T>
bool operator<=(const Dynarray<T> &a, const Dynarray<T> &b)
{
    return !(b < a);
}

template <typename T>
bool operator>(const Dynarray<T> &a, const Dynarray<T> &b)
{
    return b < a;
}

template <typename T>
bool operator>=(const Dynarray<T> &a, const Dynarray<T> &b)
{
    return !(a < b);
}

template <typename T>
std::ostream &operator<<(std::ostream &os, const Dynarray<T> &a)
{
    os << '[';
    for (typename Dynarray<T>::size_type i = 0; i < a.size(); i++)
    {
        if (i != 0)
        {
            os << ", ";
        }
        os << a[i];
    }
    os << ']';
    return os;
}

#endif
