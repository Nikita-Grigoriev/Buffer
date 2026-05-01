#pragma once

#include <algorithm>
#include <iterator>
#include <memory>
#include <type_traits>

namespace ct {

template <typename T>
class CircularBuffer;

template <typename T, bool isConst>
struct CircularBufferIterator {
public:
  using value_type = T;
  using difference_type = std::ptrdiff_t;
  using iterator_category = std::random_access_iterator_tag;
  using pointer = std::conditional_t<isConst, const T*, T*>;
  using reference = std::conditional_t<isConst, const value_type&, value_type&>;

  CircularBufferIterator(difference_type offset, const CircularBuffer<T>* buffer)
      : _offset(offset)
      , _buffer(buffer) {}

  CircularBufferIterator() = default;

  operator CircularBufferIterator<T, true>() const noexcept {
    return CircularBufferIterator<T, true>(_offset, _buffer);
  }

  CircularBufferIterator& operator++() noexcept {
    ++_offset;
    return *this;
  }

  CircularBufferIterator operator++(int) noexcept {
    CircularBufferIterator tmp(*this);
    ++(*this);
    return tmp;
  }

  CircularBufferIterator& operator--() noexcept {
    --_offset;
    return *this;
  }

  CircularBufferIterator operator--(int) noexcept {
    CircularBufferIterator tmp(*this);
    --(*this);
    return tmp;
  }

  CircularBufferIterator& operator+=(difference_type shift) noexcept {
    _offset += shift;
    return *this;
  }

  CircularBufferIterator& operator-=(difference_type shift) noexcept {
    _offset -= shift;
    return *this;
  }

  reference operator*() const noexcept {
    return *((*this).operator->());
  }

  reference operator[](difference_type index) const noexcept {
    return *((*this) + index);
  }

  pointer operator->() const noexcept {
    if (_buffer->_first + _offset >= _buffer->_data + _buffer->_capacity) {
      return _buffer->_data + (_offset - ((_buffer->_data + _buffer->_capacity) - _buffer->_first));
    }
    return (_buffer->_first + _offset);
  }

  bool operator<(const CircularBufferIterator<T, true>& other) const noexcept {
    return other._offset > _offset;
  }

  bool operator>(const CircularBufferIterator<T, true>& other) const noexcept {
    return other._offset < _offset;
  }

  bool operator<=(const CircularBufferIterator<T, true>& other) const noexcept {
    return other._offset >= _offset;
  }

  bool operator>=(const CircularBufferIterator<T, true>& other) const noexcept {
    return other._offset <= _offset;
  }

  friend CircularBufferIterator operator+(const CircularBufferIterator& it, difference_type shift) noexcept {
    CircularBufferIterator tmp(it);
    tmp += shift;
    return tmp;
  }

  friend CircularBufferIterator operator+(difference_type shift, const CircularBufferIterator& it) noexcept {
    return it + shift;
  }

  friend CircularBufferIterator operator-(const CircularBufferIterator& it, difference_type shift) noexcept {
    CircularBufferIterator tmp(it);
    tmp -= shift;
    return tmp;
  }

  friend difference_type operator-(const CircularBufferIterator& it1, const CircularBufferIterator& it2) noexcept {
    return it1._offset - it2._offset;
  }

  bool operator==(const CircularBufferIterator<T, true>& other) const noexcept {
    return (_buffer->_data == other._buffer->_data) && (_buffer->_first == other._buffer->_first) &&
           (_offset == other._offset) && (_buffer->_capacity == other._buffer->_capacity);
  }

  bool operator!=(const CircularBufferIterator<T, true>& other) const noexcept {
    return !((*this) == other);
  }

private:
  difference_type _offset;
  const CircularBuffer<T>* _buffer;

  template <typename U, bool Const>
  friend struct CircularBufferIterator;
  friend CircularBuffer<T>;
};

template <typename T>
class CircularBuffer {
public:
  using ValueType = T;

  using Reference = T&;
  using ConstReference = const T&;

  using Pointer = T*;
  using ConstPointer = const T*;

  using Iterator = CircularBufferIterator<T, false>;
  using ConstIterator = CircularBufferIterator<T, true>;

  using ReverseIterator = std::reverse_iterator<Iterator>;
  using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

public:
  CircularBuffer(std::size_t capacity)
      : _data(static_cast<T*>(
            capacity == 0 ? nullptr : operator new(sizeof(T) * capacity, static_cast<std::align_val_t>(alignof(T)))
        ))
      , _first(_data)
      , _size(0)
      , _capacity(capacity) {}

  // O(1), nothrow
  CircularBuffer() noexcept
      : CircularBuffer(0) {}

  // O(n), strong
  CircularBuffer(const CircularBuffer& other)
      : CircularBuffer(other.size()) {
    if (other.empty()) {
      return;
    }
    for (const auto& it : other) {
      push_back(it);
    }
  }

  // O(1), nothrow
  CircularBuffer(CircularBuffer&& other) noexcept
      : CircularBuffer() {
    swap(other);
  }

  // O(n), strong
  CircularBuffer& operator=(const CircularBuffer& other) {
    if (this != &other) {
      CircularBuffer tmp(other);
      swap(tmp);
    }
    return *this;
  }

  // O(1), nothrow
  CircularBuffer& operator=(CircularBuffer&& other) {
    CircularBuffer tmp(std::move(other));
    swap(tmp);
    return *this;
  }

  // O(n), nothrow
  ~CircularBuffer() noexcept {
    clear();
    operator delete(data(), static_cast<std::align_val_t>(alignof(T)));
  }

  // O(1), nothrow
  size_t size() const noexcept {
    return _size;
  }

  // O(1), nothrow
  bool empty() const noexcept {
    return size() == 0;
  }

  // O(1), nothrow
  size_t capacity() const noexcept {
    return _capacity;
  }

  // O(1), nothrow
  Iterator begin() noexcept {
    return Iterator(0, this);
  }

  // O(1), nothrow
  ConstIterator begin() const noexcept {
    return ConstIterator(0, this);
  }

  // O(1), nothrow
  Iterator end() noexcept {
    return Iterator(size(), this);
  }

  // O(1), nothrow
  ConstIterator end() const noexcept {
    return ConstIterator(size(), this);
  }

  // O(1), nothrow
  ReverseIterator rbegin() noexcept {
    return ReverseIterator(end());
  }

  // O(1), nothrow
  ConstReverseIterator rbegin() const noexcept {
    return ConstReverseIterator((end()));
  }

  // O(1), nothrow
  ReverseIterator rend() noexcept {
    return ReverseIterator(begin());
  }

  // O(1), nothrow
  ConstReverseIterator rend() const noexcept {
    return ConstReverseIterator(begin());
  }

  // O(1), nothrow
  T& operator[](size_t index) noexcept {
    return begin()[index];
  }

  // O(1), nothrow
  const T& operator[](size_t index) const noexcept {
    return begin()[index];
  }

  // O(1), nothrow
  T& back() noexcept {
    return begin()[size() - 1];
  }

  // O(1), nothrow
  const T& back() const noexcept {
    return begin()[size() - 1];
  }

  // O(1), nothrow
  T& front() noexcept {
    return *_first;
  }

  // O(1), nothrow
  const T& front() const noexcept {
    return *_first;
  }

  // O(1), strong
  void push_back(const T& val) {
    push_impl(val, false);
  }

  // O(1), strong
  void push_back(T&& val) {
    push_impl(std::move(val), false);
  }

  // O(1), strong
  void push_front(const T& val) {
    push_impl(val, true);
  }

  // O(1), strong
  void push_front(T&& val) {
    push_impl(std::move(val), true);
  }

  // O(1), nothrow
  void pop_back() noexcept {
    begin()[size() - 1].~T();
    --_size;
  }

  // O(1), nothrow
  void pop_front() noexcept {
    front().~T();
    --_size;
    if (size() != 0) {
      if (_first == data() + capacity() - 1) {
        _first = data();
      } else {
        ++_first;
      }
    }
  }

  // O(n), strong
  void reserve(size_t desired_capacity) {
    if (desired_capacity <= capacity()) {
      return;
    }
    change_capacity(desired_capacity);
  }

  // O(n), strong
  Iterator insert(ConstIterator pos, const T& val) {
    return insert_impl(pos, val);
  }

  // O(n), strong
  Iterator insert(ConstIterator pos, T&& val) {
    return insert_impl(pos, std::move(val));
  }

  // O(n), nothrow
  Iterator erase(ConstIterator pos) noexcept {
    return erase(pos, pos + 1);
  }

  // O(n), nothrow
  Iterator erase(ConstIterator first, ConstIterator last) noexcept {
    if (first == last) {
      return Iterator(first._offset, this);
    }

    std::size_t offset = first - begin();
    std::size_t count = last - first;

    if (offset < size() - (offset + count)) {
      std::rotate(begin(), begin() + offset, begin() + offset + count);
      std::destroy_n(begin(), count);

      _first = _data + ((_first - _data + count) % _capacity);
    } else {
      std::rotate(begin() + offset, begin() + offset + count, begin() + size());
      std::destroy_n(begin() + size() - count, count);
    }

    _size -= count;
    return begin() + offset;
  }

  // O(n), nothrow
  void clear() noexcept {
    std::destroy_n(begin(), size());
    _size = 0;
  }

  // O(1), nothrow
  void swap(CircularBuffer& other) noexcept {
    std::swap(_data, other._data);
    std::swap(_first, other._first);
    std::swap(_size, other._size);
    std::swap(_capacity, other._capacity);
  }

  // O(1), nothrow
  friend void swap(CircularBuffer& first, CircularBuffer& second) noexcept {
    first.swap(second);
  }

private:
  void change_capacity(std::size_t new_capacity) {
    CircularBuffer tmp(new_capacity);
    for (auto& it : (*this)) {
      tmp.push_back(std::move(it));
    }
    swap(tmp);
  }

  template <typename U>
  Iterator insert_impl(ConstIterator pos, U&& val) {
    std::size_t offset = pos - begin();

    if (offset > (size() / 2)) {
      push_back(std::forward<U>(val));

      std::rotate(begin() + offset, end() - 1, end());

    } else {
      push_front(std::forward<U>(val));

      std::rotate(begin(), begin() + 1, begin() + offset + 1);
    }

    return (begin() + offset);
  }

  template <typename U>
  void push_impl(U&& value, bool push_front) {
    if (size() == capacity()) {
      CircularBuffer tmp((capacity() * 2) + 1);
      new (tmp.data() + (push_front ? 0 : size())) T(std::forward<U>(value));
      std::uninitialized_move(begin(), end(), tmp.data() + push_front);
      tmp._size += size();
      swap(tmp);
    } else {
      if (push_front) {
        ValueType* new_first = _data + ((_first - _data - 1 + _capacity) % _capacity);
        new (new_first) T(std::forward<U>(value));
        _first = new_first;
      } else {
        ValueType* value_place = _data + ((_first - _data + size()) % _capacity);
        new (value_place) T(std::forward<U>(value));
      }
    }
    ++_size;
  }

  Pointer data() noexcept {
    return _data;
  }

  ValueType* _data;
  ValueType* _first;
  std::size_t _size;
  std::size_t _capacity;

  template <typename U, bool Const>
  friend struct CircularBufferIterator;
};
} // namespace ct
