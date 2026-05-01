#include "circular-buffer.h"
#include "element.h"
#include "test-utils.h"

#include <catch2/catch_all.hpp>

namespace ct_test {
class PerformanceTest : public BaseTest {};

TEST_CASE_METHOD(PerformanceTest, "insert begin") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.insert(c.begin(), 42);
  }
}

TEST_CASE_METHOD(PerformanceTest, "insert end") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.insert(c.end(), 42);
  }
}

TEST_CASE_METHOD(PerformanceTest, "insert middle 1") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  mass_push_back(c, {1, 2});

  for (size_t i = 0; i < N; ++i) {
    c.insert(c.begin() + 2, 42);
  }
}

TEST_CASE_METHOD(PerformanceTest, "insert middle 2") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  mass_push_back(c, {1, 2});

  for (size_t i = 0; i < N; ++i) {
    c.insert(c.end() - 2, 42);
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase begin") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = 0; i < N; ++i) {
    c.erase(c.begin());
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase end") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = 0; i < N; ++i) {
    c.erase(c.end() - 1);
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase middle 1") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = 2; i < N; ++i) {
    c.erase(c.begin() + 2);
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase middle 2") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = 2; i < N; ++i) {
    c.erase(c.end() - 2);
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase range 1") {
  constexpr size_t N = 2'000;
  constexpr size_t K = 1'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = K + 2; i < N; i += K) {
    c.erase(c.begin() + 2, c.begin() + 2 + K);
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase range 2") {
  constexpr size_t N = 2'000;
  constexpr size_t K = 1'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = K + 2; i < N; i += K) {
    c.erase(c.end() - 2 - K, c.end() - 2);
  }
}

TEST_CASE_METHOD(PerformanceTest, "erase range 3") {
  constexpr size_t N = 2'000;

  Container c;
  c.reserve(N);

  for (size_t i = 0; i < N; ++i) {
    c.push_back(42);
  }

  for (size_t i = 4; i < N; ++i) {
    c.erase(c.begin() + 2, c.end() - 2);
  }
}
} // namespace ct_test
