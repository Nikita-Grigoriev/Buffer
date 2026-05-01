#pragma once

#include "circular-buffer.h"
#include "element.h"
#include "fault-injection.h"

#include <catch2/catch_all.hpp>

template class ct::CircularBuffer<ct_test::Element>;

namespace ct_test {
using Container = ct::CircularBuffer<Element>;

template <typename C, typename T>
void mass_push_back(C& c, std::initializer_list<T> elems) {
  FaultInjectionDisable dg;
  c.reserve(c.size() + elems.size());
  for (const T& e : elems) {
    c.push_back(e);
  }
}

template <typename C, typename T>
void mass_push_back_rvalue(C& c, std::initializer_list<T> elems) {
  FaultInjectionDisable dg;
  c.reserve(c.size() + elems.size());
  for (const T& e : elems) {
    c.push_back(std::move(e));
  }
}

template <typename C, typename T>
void mass_push_front(C& c, std::initializer_list<T> elems) {
  FaultInjectionDisable dg;
  c.reserve(c.size() + elems.size());
  for (const T& e : elems) {
    c.push_front(e);
  }
}

template <typename C, typename T>
void mass_push_front_rvalue(C& c, std::initializer_list<T> elems) {
  FaultInjectionDisable dg;
  c.reserve(c.size() + elems.size());
  for (const T& e : elems) {
    c.push_front(std::move(e));
  }
}

template <class Actual, class Expected>
void expect_eq(const Actual& actual, const Expected& expected) {
  FaultInjectionDisable dg;

  REQUIRE(actual.size() == expected.size());

  auto expected_first = expected.begin();
  auto expected_last = expected.end();
  auto actual_first = actual.begin();
  auto actual_last = actual.end();

  while (true) {
    if (expected_first == expected_last || actual_first == actual_last) {
      break;
    }

    REQUIRE(*expected_first == *actual_first);
    ++expected_first;
    ++actual_first;
  }

  REQUIRE(expected_first == expected_last);
  REQUIRE(actual_first == actual_last);
}

template <>
inline void expect_eq<Element, Element>(const Element& actual, const Element& expected) {
  FaultInjectionDisable dg;

  REQUIRE(static_cast<int>(actual) == static_cast<int>(expected));
}

template <class Actual, class T>
void expect_eq(const Actual& actual, const std::initializer_list<T>& expected) {
  return expect_eq<Actual, std::initializer_list<T>>(actual, expected);
}

template <typename C>
void expect_empty(const C& c) {
  REQUIRE(c.empty());
  REQUIRE(c.size() == 0);
  REQUIRE(c.begin() == c.end());
}

// for old libc++ support
template <class It>
class ReverseView {
public:
  template <class R>
  ReverseView(const R& r) noexcept
      : ReverseView(r.begin(), r.end(), r.size()) {}

  ReverseView(It begin, It end, size_t size) noexcept
      : base_begin(begin)
      , base_end(end)
      , base_size(size) {}

  auto begin() const noexcept {
    return std::make_reverse_iterator(base_end);
  }

  auto end() const noexcept {
    return std::make_reverse_iterator(base_begin);
  }

  size_t size() const noexcept {
    return base_size;
  }

private:
  It base_begin;
  It base_end;
  size_t base_size;
};

template <class R>
ReverseView(const R& r) -> ReverseView<decltype(r.begin())>;

template <typename C>
class StrongExceptionSafetyGuard {
public:
  explicit StrongExceptionSafetyGuard(const C& c) noexcept
      : ref(c)
      , expected((FaultInjectionDisable{}, c)) {}

  StrongExceptionSafetyGuard(const StrongExceptionSafetyGuard&) = delete;

  ~StrongExceptionSafetyGuard() {
    if (std::uncaught_exceptions() > 0) {
      expect_eq(ref, expected);
    }
  }

private:
  const C& ref;
  C expected;
};

class BaseTest {
protected:
  NoNewInstancesGuard instances_guard;
};
} // namespace ct_test
