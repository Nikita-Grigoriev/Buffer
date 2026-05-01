#pragma once

#include <cstddef>
#include <set>

namespace ct_test {
class Element;

class NoNewInstancesGuard {
public:
  NoNewInstancesGuard();

  NoNewInstancesGuard(const NoNewInstancesGuard&) = delete;
  NoNewInstancesGuard& operator=(const NoNewInstancesGuard&) = delete;

  ~NoNewInstancesGuard();

  void expect_no_instances();

  bool check_no_new_instances() const noexcept;

private:
  std::set<const Element*> old_instances;
};

class Element {
public:
  Element(int data);
  Element(const Element& other);
  Element(Element&& other) noexcept;
  ~Element();

  Element& operator=(const Element& c);
  Element& operator=(Element&& c) noexcept;
  operator int() const;

  bool is_moved_from() const;

  static void reset_counters() noexcept;
  static size_t get_copy_counter() noexcept;
  static size_t get_move_counter() noexcept;

protected:
  void add_instance() noexcept;
  void delete_instance() noexcept;
  void assert_exists() const noexcept;

protected:
  int data;
  bool moved_from{false};

  static std::set<const Element*> instances;
  inline static size_t copy_counter = 0;
  inline static size_t move_counter = 0;

  friend class NoNewInstancesGuard;
};
} // namespace ct_test
