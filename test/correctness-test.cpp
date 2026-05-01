#include "circular-buffer.h"
#include "element.h"
#include "fault-injection.h"
#include "test-utils.h"

#include <catch2/catch_all.hpp>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>

namespace ct_test {
class CorrectnessTest : public BaseTest {};

[[maybe_unused]] void magic([[maybe_unused]] Element& c) {
  c = 42;
}

void magic(const Element&) {}

template <class It>
It advance(It it, typename std::iterator_traits<It>::difference_type n) {
  while (n > 0) {
    --n;
    ++it;
  }
  while (n < 0) {
    ++n;
    --it;
  }
  return it;
}

std::ptrdiff_t as_diff(std::size_t n) {
  return static_cast<std::ptrdiff_t>(n);
}

TEST_CASE_METHOD(CorrectnessTest, "default ctor") {
  Container c;
  REQUIRE(0 == c.capacity());
  instances_guard.expect_no_instances();
}

TEST_CASE_METHOD(CorrectnessTest, "push_back single lvalue") {
  Container c;
  Element e = 42;
  c.push_back(e);
  expect_eq(c, {42});
}

TEST_CASE_METHOD(CorrectnessTest, "push_back single xvalue") {
  Container c;
  Element e = 42;
  c.push_back(std::move(e));
  REQUIRE(e.is_moved_from());
  expect_eq(c, {42});
}

TEST_CASE_METHOD(CorrectnessTest, "push_back single prvalue") {
  Container c;
  c.push_back(42);
  expect_eq(c, {42});
}

TEST_CASE_METHOD(CorrectnessTest, "push_back many lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});
  expect_eq(c, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "push_back many rvalue") {
  Container c;
  mass_push_back_rvalue(c, {1, 2, 3, 4});
  expect_eq(c, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front single lvalue") {
  Container c;
  Element e = 42;
  c.push_front(e);
  expect_eq(c, {42});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front single xvalue") {
  Container c;
  Element e = 42;
  c.push_front(std::move(e));
  REQUIRE(e.is_moved_from());
  expect_eq(c, {42});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front single prvalue") {
  Container c;
  c.push_front(42);
  expect_eq(c, {42});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front many lvalue") {
  Container c;
  mass_push_front(c, {1, 2, 3, 4});
  expect_eq(c, {4, 3, 2, 1});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front many rvalue") {
  Container c;
  mass_push_front_rvalue(c, {1, 2, 3, 4});
  expect_eq(c, {4, 3, 2, 1});
}

TEST_CASE_METHOD(CorrectnessTest, "push back front") {
  Container c;
  mass_push_back(c, {1, 2});
  mass_push_front(c, {3, 4});
  mass_push_back(c, {5});

  expect_eq(c, {4, 3, 1, 2, 5});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front from self copy") {
  Container c;
  mass_push_back(c, {1, 2, 3});
  c.push_front(c[0]);
  expect_eq(c, {1, 1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "push_front from self move") {
  Container c;
  mass_push_back(c, {1, 2, 3});
  c.push_front(std::move(c[0]));
  expect_eq(c, {1, -1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "push_back from self copy") {
  Container c;
  mass_push_back(c, {1, 2, 3});
  c.push_back(c[0]);
  expect_eq(c, {1, 2, 3, 1});
}

TEST_CASE_METHOD(CorrectnessTest, "push_back from self move") {
  Container c;
  mass_push_back(c, {1, 2, 3});
  c.push_back(std::move(c[0]));
  expect_eq(c, {-1, 2, 3, 1});
}

TEST_CASE_METHOD(CorrectnessTest, "pop_back") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  c.pop_back();
  expect_eq(c, {1, 2});

  c.pop_back();
  expect_eq(c, {1});

  c.pop_back();
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "pop_front") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  c.pop_front();
  expect_eq(c, {2, 3});

  c.pop_front();
  expect_eq(c, {3});

  c.pop_front();
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "push_back lvalue reallocation") {
  static constexpr int N = 500;

  Container c;
  c.reserve(N);
  for (int i = 0; i < N; ++i) {
    c.push_back(2 * i + 1);
  }

  Element x = N;
  Element::reset_counters();
  c.push_back(x);
  REQUIRE(1 == Element::get_copy_counter());
}

TEST_CASE_METHOD(CorrectnessTest, "push_back xvalue reallocation") {
  static constexpr int N = 500;

  Container c;
  c.reserve(N);
  for (int i = 0; i < N; ++i) {
    c.push_back(2 * i + 1);
  }

  Element x = N;
  Element::reset_counters();
  c.push_back(std::move(x));
  REQUIRE(0 == Element::get_copy_counter());
}

TEST_CASE_METHOD(CorrectnessTest, "push_back prvalue reallocation") {
  static constexpr int N = 500;

  Container c;
  c.reserve(N);
  for (int i = 0; i < N; ++i) {
    c.push_back(2 * i + 1);
  }

  Element::reset_counters();
  c.push_back(N);
  REQUIRE(0 == Element::get_copy_counter());
}

TEST_CASE_METHOD(CorrectnessTest, "push_front lvalue reallocation") {
  static constexpr int N = 500;

  Container c;
  c.reserve(N);
  for (int i = 0; i < N; ++i) {
    c.push_front(2 * i + 1);
  }

  Element x = N;
  Element::reset_counters();
  c.push_front(x);
  REQUIRE(1 == Element::get_copy_counter());
}

TEST_CASE_METHOD(CorrectnessTest, "push_front xvalue reallocation") {
  static constexpr int N = 500;

  Container c;
  c.reserve(N);
  for (int i = 0; i < N; ++i) {
    c.push_front(2 * i + 1);
  }

  Element x = N;
  Element::reset_counters();
  c.push_front(std::move(x));
  REQUIRE(0 == Element::get_copy_counter());
}

TEST_CASE_METHOD(CorrectnessTest, "push_front prvalue reallocation") {
  static constexpr int N = 500;

  Container c;
  c.reserve(N);
  for (int i = 0; i < N; ++i) {
    c.push_front(2 * i + 1);
  }

  Element::reset_counters();
  c.push_front(N);
  REQUIRE(0 == Element::get_copy_counter());
}

TEST_CASE_METHOD(CorrectnessTest, "copy ctor") {
  Container c1;
  mass_push_back(c1, {1, 2, 3, 4});

  Container c2 = c1;
  expect_eq(c2, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "move ctor") {
  Container c1;
  mass_push_back(c1, {1, 2, 3, 4});

  Container c2 = std::move(c1);
  expect_eq(c2, {1, 2, 3, 4});
  expect_empty(c1);
}

TEST_CASE_METHOD(CorrectnessTest, "copy ctor empty") {
  Container c1;
  Container c2 = c1;
  expect_empty(c2);
}

TEST_CASE_METHOD(CorrectnessTest, "move ctor empty") {
  Container c1;
  Container c2 = std::move(c1);
  expect_empty(c1);
  expect_empty(c2);
}

TEST_CASE_METHOD(CorrectnessTest, "copy assignment") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3, 4});
  mass_push_back(c2, {5, 6, 7, 8, 9});

  c1 = c2;
  expect_eq(c1, {5, 6, 7, 8, 9});
}

TEST_CASE_METHOD(CorrectnessTest, "move assignment") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3, 4});
  mass_push_back(c2, {5, 6, 7, 8, 9});

  c1 = std::move(c2);
  expect_eq(c1, {5, 6, 7, 8, 9});
}

TEST_CASE_METHOD(CorrectnessTest, "copy_assignment empty to empty") {
  Container c1, c2;
  c1 = c2;
  expect_empty(c1);
  expect_empty(c2);
}

TEST_CASE_METHOD(CorrectnessTest, "move assignment empty to empty") {
  Container c1, c2;
  c1 = std::move(c2);
  expect_empty(c1);
  expect_empty(c2);
}

TEST_CASE_METHOD(CorrectnessTest, "copy assignment empty to nonempty") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3, 4});

  c1 = c2;
  expect_empty(c1);
}

TEST_CASE_METHOD(CorrectnessTest, "move assignment empty to nonempty") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3, 4});

  c1 = std::move(c2);
  expect_empty(c1);
}

TEST_CASE_METHOD(CorrectnessTest, "copy assignment nonempty to empty") {
  Container c1, c2;
  mass_push_back(c2, {5, 6, 7, 8});

  c1 = c2;
  expect_eq(c1, {5, 6, 7, 8});
}

TEST_CASE_METHOD(CorrectnessTest, "move assignment nonempty to empty") {
  Container c1, c2;
  mass_push_back(c2, {5, 6, 7, 8});

  c1 = std::move(c2);
  expect_eq(c1, {5, 6, 7, 8});
}

TEST_CASE_METHOD(CorrectnessTest, "copy assignment self") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});

  c = c;
  expect_eq(c, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "move assignment self") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});

  c = std::move(c);
  expect_eq(c, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "assignment self empty") {
  Container c;
  c = c;
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "swap") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3, 4});
  mass_push_back(c2, {5, 6, 7, 8, 9});

  swap(c1, c2);
  expect_eq(c1, {5, 6, 7, 8, 9});
  expect_eq(c2, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "swap self") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});

  swap(c, c);
  expect_eq(c, {1, 2, 3, 4});
}

TEST_CASE_METHOD(CorrectnessTest, "swap empty") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3, 4});

  swap(c1, c2);
  expect_empty(c1);
  expect_eq(c2, {1, 2, 3, 4});

  swap(c1, c2);
  expect_eq(c1, {1, 2, 3, 4});
  expect_empty(c2);
}

TEST_CASE_METHOD(CorrectnessTest, "swap empty empty") {
  Container c1, c2;
  swap(c1, c2);
  expect_empty(c1);
  expect_empty(c2);
}

TEST_CASE_METHOD(CorrectnessTest, "swap empty self") {
  Container c;
  swap(c, c);
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "empty") {
  Container c;
  expect_empty(c);

  c.push_back(1);
  REQUIRE_FALSE(c.empty());
  REQUIRE(0 != c.size());
  REQUIRE(c.begin() != c.end());

  c.pop_front();
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "size") {
  Container c;
  expect_empty(c);
  c.push_back(42);
  REQUIRE(1 == c.size());
  c.push_front(42);
  REQUIRE(2 == c.size());
  c.pop_back();
  REQUIRE(1 == c.size());
  c.pop_front();
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "subscript") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});
  REQUIRE(1 == c[0]);
  REQUIRE(2 == c[1]);
  REQUIRE(3 == c[2]);
  REQUIRE(4 == c[3]);
  c[2] = 5;
  REQUIRE(5 == c[2]);
}

TEST_CASE_METHOD(CorrectnessTest, "subscript const") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});
  REQUIRE(3 == std::as_const(c)[2]);
}

TEST_CASE_METHOD(CorrectnessTest, "back front") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  REQUIRE(1 == c.front());
  REQUIRE(1 == std::as_const(c).front());
  REQUIRE(5 == c.back());
  REQUIRE(5 == std::as_const(c).back());
}

TEST_CASE_METHOD(CorrectnessTest, "back front ref") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  c.front() = 6;
  c.back() = 7;
  expect_eq(c, {6, 2, 3, 4, 7});
}

TEST_CASE_METHOD(CorrectnessTest, "back front cref") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  REQUIRE(&c.front() == &std::as_const(c).front());
  REQUIRE(&c.back() == &std::as_const(c).back());
}

TEST_CASE_METHOD(CorrectnessTest, "back front ncref") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  magic(std::as_const(c).front());
  magic(std::as_const(c).back());
  expect_eq(c, {1, 2, 3, 4, 5});
}

TEST_CASE_METHOD(CorrectnessTest, "clear") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});

  c.clear();
  expect_empty(c);

  mass_push_back(c, {5, 6, 7, 8});
  expect_eq(c, {5, 6, 7, 8});
}

TEST_CASE_METHOD(CorrectnessTest, "clear empty") {
  Container c;
  c.clear();
  expect_empty(c);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator deref 1") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator i = std::next(c.begin(), 3);
  REQUIRE(4 == *i);
  magic(*i);
  expect_eq(c, {1, 2, 3, 42, 5, 6});

  Container::ConstIterator j = std::next(c.begin(), 2);
  REQUIRE(3 == *j);
  magic(*j);
  expect_eq(c, {1, 2, 3, 42, 5, 6});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator deref 1c") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  const Container::Iterator i = std::next(c.begin(), 3);
  REQUIRE(4 == *i);
  magic(*i);
  expect_eq(c, {1, 2, 3, 42, 5, 6});

  const Container::ConstIterator j = std::next(c.begin(), 2);
  REQUIRE(3 == *j);
  magic(*j);
  expect_eq(c, {1, 2, 3, 42, 5, 6});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator deref 2") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator i = std::next(c.begin(), 3);
  magic(*i.operator->());
  expect_eq(c, {1, 2, 3, 42, 5, 6});

  Container::ConstIterator j = std::next(c.begin(), 2);
  magic(*j.operator->());
  expect_eq(c, {1, 2, 3, 42, 5, 6});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator deref 2c") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  const Container::Iterator i = std::next(c.begin(), 3);
  magic(*i.operator->());
  expect_eq(c, {1, 2, 3, 42, 5, 6});

  const Container::ConstIterator j = std::next(c.begin(), 2);
  REQUIRE(3 == *j);
  magic(*j.operator->());
  expect_eq(c, {1, 2, 3, 42, 5, 6});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator increment 1") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator i = c.begin();
  REQUIRE(1 == *i);
  REQUIRE(2 == *++i);
  REQUIRE(3 == *++i);
  REQUIRE(4 == *++i);
  REQUIRE(5 == *++i);
  REQUIRE(c.end() == ++i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator increment 1c") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator i = c.begin();
  REQUIRE(1 == *i);
  REQUIRE(2 == *++i);
  REQUIRE(3 == *++i);
  REQUIRE(4 == *++i);
  REQUIRE(5 == *++i);
  REQUIRE(c.end() == ++i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator increment 2") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator i = std::next(c.begin(), 3);
  REQUIRE(4 == *i);
  ++ ++i;
  REQUIRE(6 == *i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator increment 2c") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::ConstIterator i = std::next(c.begin(), 3);
  REQUIRE(4 == *i);
  ++ ++i;
  REQUIRE(6 == *i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator increment 3") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  Container::Iterator i = c.begin();
  REQUIRE(1 == *i);
  Container::Iterator j = i++;
  REQUIRE(2 == *i);
  REQUIRE(1 == *j);
  j = i++;
  REQUIRE(3 == *i);
  REQUIRE(2 == *j);
  j = i++;
  REQUIRE(c.end() == i);
  REQUIRE(3 == *j);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator increment 3c") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  Container::ConstIterator i = std::as_const(c).begin();
  REQUIRE(1 == *i);
  Container::ConstIterator j = i++;
  REQUIRE(2 == *i);
  REQUIRE(1 == *j);
  j = i++;
  REQUIRE(3 == *i);
  REQUIRE(2 == *j);
  j = i++;
  REQUIRE(std::as_const(c).end() == i);
  REQUIRE(3 == *j);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator decrement 1") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator i = c.end();
  REQUIRE(5 == *--i);
  REQUIRE(4 == *--i);
  REQUIRE(3 == *--i);
  REQUIRE(2 == *--i);
  REQUIRE(1 == *--i);
  REQUIRE(c.begin() == i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator decrement 1c") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator i = c.end();
  REQUIRE(5 == *--i);
  REQUIRE(4 == *--i);
  REQUIRE(3 == *--i);
  REQUIRE(2 == *--i);
  REQUIRE(1 == *--i);
  REQUIRE(c.begin() == i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator decrement 2") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator i = std::prev(c.end(), 3);
  REQUIRE(4 == *i);
  -- --i;
  REQUIRE(2 == *i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator decrement 2c") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::ConstIterator i = std::prev(c.end(), 3);
  REQUIRE(4 == *i);
  -- --i;
  REQUIRE(2 == *i);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator decrement 3") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  Container::Iterator i = c.end();
  Container::Iterator j = i--;
  REQUIRE(3 == *i);
  REQUIRE(c.end() == j);
  j = i--;
  REQUIRE(2 == *i);
  REQUIRE(3 == *j);
  j = i--;
  REQUIRE(1 == *i);
  REQUIRE(2 == *j);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator decrement 3c") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  Container::ConstIterator i = std::as_const(c).end();
  Container::ConstIterator j = i--;
  REQUIRE(3 == *i);
  REQUIRE(c.end() == j);
  j = i--;
  REQUIRE(2 == *i);
  REQUIRE(3 == *j);
  j = i--;
  REQUIRE(1 == *i);
  REQUIRE(2 == *j);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator default ctor") {
  Container::Iterator i;
  Container::ConstIterator j;

  Container c;
  mass_push_back(c, {1, 2, 3, 4});

  i = c.begin();
  j = c.begin();
  REQUIRE(1 == *i);
  REQUIRE(1 == *j);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator swap") {
  Container c1, c2;
  mass_push_back(c1, {1, 2, 3});
  mass_push_back(c2, {4, 5, 6});

  Container::Iterator i = std::next(c1.begin(), 2);
  Container::Iterator j = c2.begin();

  {
    using std::swap;
    swap(i, j);
  }

  c1.erase(j);
  c2.erase(i);
  expect_eq(c1, {1, 2});
  expect_eq(c2, {5, 6});
}

TEST_CASE_METHOD(CorrectnessTest, "reverse iterator") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});
  expect_eq(ReverseView(c), {4, 3, 2, 1});

  REQUIRE(4 == *c.rbegin());
  REQUIRE(3 == *std::next(c.rbegin()));
  REQUIRE(1 == *std::prev(c.rend()));
}

TEST_CASE_METHOD(CorrectnessTest, "iterator constness") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  magic(*std::as_const(c).begin());
  magic(*std::prev(std::as_const(c).end()));
  expect_eq(c, {1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "reverse iterator constness") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  magic(*std::as_const(c).rbegin());
  magic(*std::prev(std::as_const(c).rend()));
  expect_eq(c, {1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator value type") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  Container::Iterator::value_type e = *c.begin();
  e = 42;
  expect_eq(c, {1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator value type const") {
  Container c;
  mass_push_back(c, {1, 2, 3});

  Container::ConstIterator::value_type e = *std::as_const(c).begin();
  e = 42;
  expect_eq(c, {1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "iterator conversions") {
  Container c;
  Container::ConstIterator i1 = c.begin();
  Container::Iterator i2 = c.end();

  REQUIRE(i1 == i1);
  REQUIRE(i1 == i2);
  REQUIRE(i2 == i1);
  REQUIRE(i2 == i2);
  REQUIRE_FALSE(i1 != i1);
  REQUIRE_FALSE(i1 != i2);
  REQUIRE_FALSE(i2 != i1);
  REQUIRE_FALSE(i2 != i2);

  REQUIRE(std::as_const(i1) == i1);
  REQUIRE(std::as_const(i1) == i2);
  REQUIRE(std::as_const(i2) == i1);
  REQUIRE(std::as_const(i2) == i2);
  REQUIRE_FALSE(std::as_const(i1) != i1);
  REQUIRE_FALSE(std::as_const(i1) != i2);
  REQUIRE_FALSE(std::as_const(i2) != i1);
  REQUIRE_FALSE(std::as_const(i2) != i2);

  REQUIRE(i1 == std::as_const(i1));
  REQUIRE(i1 == std::as_const(i2));
  REQUIRE(i2 == std::as_const(i1));
  REQUIRE(i2 == std::as_const(i2));
  REQUIRE_FALSE(i1 != std::as_const(i1));
  REQUIRE_FALSE(i1 != std::as_const(i2));
  REQUIRE_FALSE(i2 != std::as_const(i1));
  REQUIRE_FALSE(i2 != std::as_const(i2));

  REQUIRE(std::as_const(i1) == std::as_const(i1));
  REQUIRE(std::as_const(i1) == std::as_const(i2));
  REQUIRE(std::as_const(i2) == std::as_const(i1));
  REQUIRE(std::as_const(i2) == std::as_const(i2));
  REQUIRE_FALSE(std::as_const(i1) != std::as_const(i1));
  REQUIRE_FALSE(std::as_const(i1) != std::as_const(i2));
  REQUIRE_FALSE(std::as_const(i2) != std::as_const(i1));
  REQUIRE_FALSE(std::as_const(i2) != std::as_const(i2));
}

TEST_CASE_METHOD(CorrectnessTest, "iterator compare 1") {
  Container c;

  REQUIRE(c.begin() == c.end());
  REQUIRE_FALSE(c.begin() != c.end());

  REQUIRE_FALSE(c.begin() < c.end());
  REQUIRE_FALSE(c.begin() > c.end());
  REQUIRE(c.begin() <= c.end());
  REQUIRE(c.begin() >= c.end());
}

TEST_CASE_METHOD(CorrectnessTest, "iterator compare 2") {
  Container c;
  mass_push_back(c, {1, 2});

  Container::ConstIterator it1 = c.begin();
  Container::ConstIterator it2 = it1;

  REQUIRE(it1 == it2);
  REQUIRE(it1 <= it2);
  REQUIRE(it1 >= it2);

  REQUIRE_FALSE(it1 < it2);
  REQUIRE_FALSE(it1 > it2);

  ++it2;
  REQUIRE(it1 != it2);
  REQUIRE(it1 <= it2);
  REQUIRE(it1 < it2);
  REQUIRE(it2 >= it1);
  REQUIRE(it2 > it1);

  Container::ConstIterator end = c.end();

  REQUIRE(end == end);
  REQUIRE(end <= end);
  REQUIRE(end >= end);

  REQUIRE_FALSE(end < end);
  REQUIRE_FALSE(end > end);

  REQUIRE(it2 != end);
  REQUIRE(it2 < end);
  REQUIRE(end > it2);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator compare 3") {
  Container c;
  mass_push_back(c, {3, 4});
  mass_push_front(c, {2, 1});
  expect_eq(c, {1, 2, 3, 4});

  REQUIRE(c.begin() < c.end());

  REQUIRE(c.begin() <= c.begin() + 0);
  REQUIRE(c.begin() <= c.begin() + 1);
  REQUIRE(c.begin() <= c.begin() + 2);
  REQUIRE(c.begin() <= c.begin() + 3);

  REQUIRE(c.begin() + 1 <= c.end());
  REQUIRE(c.begin() + 2 <= c.end());
  REQUIRE(c.begin() + 3 <= c.end());
  REQUIRE(c.begin() + 4 <= c.end());
}

TEST_CASE_METHOD(CorrectnessTest, "iterator operators") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4});

  Container::Iterator it = c.begin();
  REQUIRE(1 == *it);
  REQUIRE(2 == *++it);
  REQUIRE(2 == *it++);
  REQUIRE(3 == *it);
  REQUIRE(3 == *it--);
  REQUIRE(1 == *--it);

  it += 3;
  REQUIRE(4 == *it);
  it -= 2;
  REQUIRE(2 == *it);
  REQUIRE(3 == *(it + 1));
  REQUIRE(3 == *(1 + it));
  REQUIRE(1 == *(it - 1));

  REQUIRE(3 == c.end() - it);

  REQUIRE(3 == it[1]);
  REQUIRE(1 == it[-1]);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator add positive") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator it = c.begin();

  REQUIRE(c.end() == it + c.size());

  for (std::ptrdiff_t i = 0; i <= static_cast<std::ptrdiff_t>(c.size()); ++i) {
    REQUIRE(advance(it, i) == it + i);
    REQUIRE(advance(it, i) == i + it);

    auto it2 = it;
    it2 += i;
    REQUIRE(advance(it, i) == it2);
  }
}

TEST_CASE_METHOD(CorrectnessTest, "iterator sub positive") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator it = c.end();

  REQUIRE(c.begin() == it - static_cast<std::ptrdiff_t>(c.size()));

  for (std::ptrdiff_t i = 0; i <= static_cast<std::ptrdiff_t>(c.size()); ++i) {
    REQUIRE(advance(it, -i) == it - i);

    auto it2 = it;
    it2 -= i;
    REQUIRE(advance(it, -i) == it2);
  }
}

TEST_CASE_METHOD(CorrectnessTest, "iterator add negative") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator it = c.end();

  REQUIRE(c.begin() == it + -as_diff(c.size()));

  for (std::ptrdiff_t i = 0; i <= static_cast<std::ptrdiff_t>(c.size()); ++i) {
    REQUIRE(advance(it, -i) == it + -i);
    REQUIRE(advance(it, -i) == -i + it);

    auto it2 = it;
    it2 += -i;
    REQUIRE(advance(it, -i) == it2);
  }
}

TEST_CASE_METHOD(CorrectnessTest, "iterator sub negative") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator it = c.begin();

  REQUIRE(c.end() == it - -as_diff(c.size()));

  for (std::ptrdiff_t i = 0; i <= static_cast<std::ptrdiff_t>(c.size()); ++i) {
    REQUIRE(advance(it, i) == it - -i);

    auto it2 = it;
    it2 -= -i;
    REQUIRE(advance(it, i) == it2);
  }
}

TEST_CASE_METHOD(CorrectnessTest, "iterator diff") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator it = c.begin();
  Container::ConstIterator end = c.end();

  REQUIRE(0 == it - it);
  REQUIRE(0 == end - end);
  REQUIRE(as_diff(c.size()) == end - it);
  REQUIRE(-as_diff(c.size()) == it - end);

  ++it;
  --end;

  REQUIRE(as_diff(c.size() - 2) == end - it);
  REQUIRE(-as_diff(c.size() - 2) == it - end);
}

TEST_CASE_METHOD(CorrectnessTest, "iterator subscript") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::ConstIterator it = c.begin();

  REQUIRE(c[0] == it[0]);
  REQUIRE(c[1] == it[1]);

  REQUIRE(&c[0] == &it[0]);
  REQUIRE(&c[1] == &it[1]);

  ++it;

  REQUIRE(c[0] == it[-1]);
  REQUIRE(c[1] == it[0]);
  REQUIRE(c[2] == it[1]);

  REQUIRE(&c[0] == &it[-1]);
  REQUIRE(&c[1] == &it[0]);
  REQUIRE(&c[2] == &it[1]);
}

TEST_CASE_METHOD(CorrectnessTest, "reserve") {
  Container c;
  c.reserve(10);
  REQUIRE(c.capacity() >= 10);
}

TEST_CASE_METHOD(CorrectnessTest, "reserve superfluous") {
  Container c;
  c.reserve(10);
  c.reserve(5);
  REQUIRE(c.capacity() >= 10);
}

TEST_CASE_METHOD(CorrectnessTest, "insert from self copy") {
  Container c;
  mass_push_back(c, {1, 2, 3});
  c.insert(c.begin() + 1, c[0]);
  expect_eq(c, {1, 1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "insert from self move") {
  Container c;
  mass_push_back(c, {1, 2, 3});
  c.insert(c.begin() + 1, std::move(c[0]));
  expect_eq(c, {-1, 1, 2, 3});
}

TEST_CASE_METHOD(CorrectnessTest, "insert empty lvalue") {
  Container c;

  Element e = 42;
  Container::Iterator it = c.insert(c.begin(), e);

  expect_eq(c, {42});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert empty xvalue") {
  Container c;

  Element e = 42;
  Container::Iterator it = c.insert(c.begin(), std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {42});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert empty prvalue") {
  Container c;

  Container::Iterator it = c.insert(c.begin(), 42);

  expect_eq(c, {42});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert singleton begin lvalue") {
  Container c;
  c.push_back(1);

  Element e = 42;
  Container::Iterator it = c.insert(c.begin(), e);

  expect_eq(c, {42, 1});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert singleton begin xvalue") {
  Container c;
  c.push_back(1);

  Element e = 42;
  Container::Iterator it = c.insert(c.begin(), std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {42, 1});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert singleton begin prvalue") {
  Container c;
  c.push_back(1);

  Container::Iterator it = c.insert(c.begin(), 42);

  expect_eq(c, {42, 1});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert singleton end lvalue") {
  Container c;
  c.push_back(1);

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 1, e);

  expect_eq(c, {1, 42});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert singleton end xvalue") {
  Container c;
  c.push_back(1);

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 1, std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {1, 42});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert singleton end prvalue") {
  Container c;
  c.push_back(1);

  Container::Iterator it = c.insert(c.begin() + 1, 42);

  expect_eq(c, {1, 42});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 1 lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin(), e);

  expect_eq(c, {42, 1, 2, 3, 4, 5});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 1 xvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin(), std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {42, 1, 2, 3, 4, 5});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 1 prvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.insert(c.begin(), 42);

  expect_eq(c, {42, 1, 2, 3, 4, 5});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 2 lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 1, e);

  expect_eq(c, {1, 42, 2, 3, 4, 5});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 2 xvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 1, std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {1, 42, 2, 3, 4, 5});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 2 prvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.insert(c.begin() + 1, 42);

  expect_eq(c, {1, 42, 2, 3, 4, 5});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 3 lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 2, e);

  expect_eq(c, {1, 2, 42, 3, 4, 5});
  REQUIRE(c.begin() + 2 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 3 xvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 2, std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {1, 2, 42, 3, 4, 5});
  REQUIRE(c.begin() + 2 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 3 prvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.insert(c.begin() + 2, 42);

  expect_eq(c, {1, 2, 42, 3, 4, 5});
  REQUIRE(c.begin() + 2 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 4 lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 3, e);

  expect_eq(c, {1, 2, 3, 42, 4, 5});
  REQUIRE(c.begin() + 3 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 4 xvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 3, std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {1, 2, 3, 42, 4, 5});
  REQUIRE(c.begin() + 3 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 4 prvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.insert(c.begin() + 3, 42);

  expect_eq(c, {1, 2, 3, 42, 4, 5});
  REQUIRE(c.begin() + 3 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 5 lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 4, e);

  expect_eq(c, {1, 2, 3, 4, 42, 5});
  REQUIRE(c.begin() + 4 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 5 xvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 4, std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {1, 2, 3, 4, 42, 5});
  REQUIRE(c.begin() + 4 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 5 prvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.insert(c.begin() + 4, 42);

  expect_eq(c, {1, 2, 3, 4, 42, 5});
  REQUIRE(c.begin() + 4 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 6 lvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 5, e);

  expect_eq(c, {1, 2, 3, 4, 5, 42});
  REQUIRE(c.begin() + 5 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 6 xvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Element e = 42;
  Container::Iterator it = c.insert(c.begin() + 5, std::move(e));
  REQUIRE(e.is_moved_from());

  expect_eq(c, {1, 2, 3, 4, 5, 42});
  REQUIRE(c.begin() + 5 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "insert 5 6 prvalue") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.insert(c.begin() + 5, 42);

  expect_eq(c, {1, 2, 3, 4, 5, 42});
  REQUIRE(c.begin() + 5 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase singleton") {
  Container c;
  mass_push_back(c, {1});

  Container::Iterator it = c.erase(c.begin());

  expect_empty(c);
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase pair first") {
  Container c;
  mass_push_back(c, {1, 2});

  Container::Iterator it = c.erase(c.begin());

  expect_eq(c, {2});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase pair second") {
  Container c;
  mass_push_back(c, {1, 2});

  Container::Iterator it = c.erase(c.begin() + 1);

  expect_eq(c, {1});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase 6 1") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator it = c.erase(c.begin());

  expect_eq(c, {2, 3, 4, 5, 6});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase 6 2") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator it = c.erase(c.begin() + 1);

  expect_eq(c, {1, 3, 4, 5, 6});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase 6 3") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator it = c.erase(c.begin() + 2);

  expect_eq(c, {1, 2, 4, 5, 6});
  REQUIRE(c.begin() + 2 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase 6 4") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator it = c.erase(c.begin() + 3);

  expect_eq(c, {1, 2, 3, 5, 6});
  REQUIRE(c.begin() + 3 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase 6 5") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator it = c.erase(c.begin() + 4);

  expect_eq(c, {1, 2, 3, 4, 6});
  REQUIRE(c.begin() + 4 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase 6 6") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6});

  Container::Iterator it = c.erase(c.begin() + 5);

  expect_eq(c, {1, 2, 3, 4, 5});
  REQUIRE(c.begin() + 5 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range short prefix") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.begin(), c.begin() + 2);

  expect_eq(c, {3, 4, 5, 6, 7});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range long prefix") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.begin(), c.begin() + 5);

  expect_eq(c, {6, 7});
  REQUIRE(c.begin() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range short suffix") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.end() - 2, c.end());

  expect_eq(c, {1, 2, 3, 4, 5});
  REQUIRE(c.end() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range long suffix") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.end() - 5, c.end());

  expect_eq(c, {1, 2});
  REQUIRE(c.end() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range middle wide") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.begin() + 1, c.end() - 1);

  expect_eq(c, {1, 7});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range middle narrow 1") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.begin() + 2, c.end() - 3);

  expect_eq(c, {1, 2, 5, 6, 7});
  REQUIRE(c.begin() + 2 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range middle narrow 2") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7});

  Container::Iterator it = c.erase(c.begin() + 3, c.end() - 2);

  expect_eq(c, {1, 2, 3, 6, 7});
  REQUIRE(c.begin() + 3 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range middle left") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7, 8});

  Container::Iterator it = c.erase(c.begin() + 1, c.begin() + 3);

  expect_eq(c, {1, 4, 5, 6, 7, 8});
  REQUIRE(c.begin() + 1 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range middle right") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5, 6, 7, 8});

  Container::Iterator it = c.erase(c.begin() + 5, c.begin() + 7);

  expect_eq(c, {1, 2, 3, 4, 5, 8});
  REQUIRE(c.begin() + 5 == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range whole") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  Container::Iterator it = c.erase(c.begin(), c.end());

  expect_empty(c);
  REQUIRE(c.end() == it);
}

TEST_CASE_METHOD(CorrectnessTest, "erase range null") {
  Container c;
  mass_push_back(c, {1, 2, 3, 4, 5});

  for (Container::Iterator it = c.begin(); it != c.end(); ++it) {
    Container::Iterator res_it = c.erase(it, it);
    expect_eq(c, {1, 2, 3, 4, 5});
    REQUIRE(it == res_it);
  }
}

TEST_CASE_METHOD(CorrectnessTest, "erase range 6") {
  Container c;
  mass_push_back(c, {1, 2});
  Container::Iterator it = c.erase(c.begin(), c.end());

  REQUIRE(c.empty());
  REQUIRE(it == c.begin());
}
} // namespace ct_test
