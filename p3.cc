#ifndef DYNARRAY_HPP
#define DYNARRAY_HPP

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T> class Dynarray {
  static_assert(!std::is_reference_v<T>,
                "Dynarray<T> cannot hold reference types.");
  static_assert(!std::is_const_v<T> && !std::is_volatile_v<T>,
                "Dynarray<T> cannot hold cv-qualified element types.");

public:
  using value_type = T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using pointer = value_type *;
  using const_pointer = const value_type *;
  using reference = value_type &;
  using const_reference = const value_type &;
  using iterator = pointer;
  using const_iterator = const_pointer;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
  pointer data_ = nullptr;
  size_type size_ = 0;

public:
  Dynarray() = default;

  explicit Dynarray(size_type n) : data_(new value_type[n]()), size_(n) {}

  Dynarray(size_type n, const value_type &x) : data_(new value_type[n]), size_(n) {
    std::fill(data_, data_ + n, x);
  }

  template <typename ForwardIter,
            typename = std::enable_if_t<std::is_base_of_v<
                std::forward_iterator_tag,
                typename std::iterator_traits<ForwardIter>::iterator_category>>>
  Dynarray(ForwardIter begin, ForwardIter end)
      : data_(new value_type[static_cast<size_type>(std::distance(begin, end))]),
        size_(static_cast<size_type>(std::distance(begin, end))) {
    std::copy(begin, end, data_);
  }

  Dynarray(const Dynarray &other)
      : data_(new value_type[other.size_]), size_(other.size_) {
    std::copy(other.data_, other.data_ + other.size_, data_);
  }

  Dynarray(Dynarray &&other) noexcept
      : data_(other.data_), size_(other.size_) {
    other.data_ = nullptr;
    other.size_ = 0;
  }

  Dynarray &operator=(const Dynarray &other) {
    if (this != &other) {
      pointer newdata = new value_type[other.size_];
      std::copy(other.data_, other.data_ + other.size_, newdata);
      delete[] data_;
      data_ = newdata;
      size_ = other.size_;
    }
    return *this;
  }

  Dynarray &operator=(Dynarray &&other) noexcept {
    if (this != &other) {
      delete[] data_;
      data_ = other.data_;
      size_ = other.size_;
      other.data_ = nullptr;
      other.size_ = 0;
    }
    return *this;
  }

  ~Dynarray() { delete[] data_; }

  size_type size() const { return size_; }
  bool empty() const { return size_ == 0; }

  reference at(size_type n) {
    if (n >= size_)
      throw std::out_of_range{"Dynarray index out of range!"};
    return data_[n];
  }

  const_reference at(size_type n) const {
    if (n >= size_)
      throw std::out_of_range{"Dynarray index out of range!"};
    return data_[n];
  }

  reference operator[](size_type n) { return data_[n]; }
  const_reference operator[](size_type n) const { return data_[n]; }

  iterator begin() { return data_; }
  iterator end() { return data_ + size_; }
  const_iterator begin() const { return data_; }
  const_iterator end() const { return data_ + size_; }
  const_iterator cbegin() const { return data_; }
  const_iterator cend() const { return data_ + size_; }

  reverse_iterator rbegin() { return reverse_iterator{end()}; }
  reverse_iterator rend() { return reverse_iterator{begin()}; }
  const_reverse_iterator rbegin() const { return const_reverse_iterator{end()}; }
  const_reverse_iterator rend() const { return const_reverse_iterator{begin()}; }
  const_reverse_iterator crbegin() const {
    return const_reverse_iterator{cend()};
  }
  const_reverse_iterator crend() const {
    return const_reverse_iterator{cbegin()};
  }

  bool operator<(const Dynarray &other) const {
    return std::lexicographical_compare(
        data_, data_ + size_, other.data_, other.data_ + other.size_);
  }

  bool operator==(const Dynarray &other) const {
    return std::equal(data_, data_ + size_, other.data_,
                      other.data_ + other.size_);
  }

  bool operator!=(const Dynarray &other) const { return !(*this == other); }
  bool operator>(const Dynarray &other) const { return other < *this; }
  bool operator<=(const Dynarray &other) const { return !(other < *this); }
  bool operator>=(const Dynarray &other) const { return !(*this < other); }
};

template <typename ForwardIter>
Dynarray(ForwardIter, ForwardIter)
    -> Dynarray<typename std::iterator_traits<ForwardIter>::value_type>;

template <typename T>
std::ostream &operator<<(std::ostream &os, const Dynarray<T> &a) {
  os << '[';
  for (typename Dynarray<T>::size_type i = 0; i != a.size(); ++i) {
    if (i != 0)
      os << ", ";
    os << a[i];
  }
  return os << ']';
}

#endif // DYNARRAY_HPP
