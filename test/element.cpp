#include "element.h"

#include "fault-injection.h"

#include <catch2/catch_test_macros.hpp>

#include <utility>

namespace ct_test {
Element::Element(int data)
    : data(data) {
  fault_injection_point();
  add_instance();
}

Element::Element(const Element& other)
    : data(other.data) {
  other.assert_exists();
  fault_injection_point();
  add_instance();
  ++copy_counter;
}

Element::Element(Element&& other) noexcept
    : data(std::exchange(other.data, -1)) {
  other.assert_exists();
  add_instance();
  ++move_counter;
  other.moved_from = true;
}

Element::~Element() {
  delete_instance();
}

Element& Element::operator=(const Element& other) {
  assert_exists();
  other.assert_exists();
  fault_injection_point();

  ++copy_counter;
  data = other.data;
  return *this;
}

Element& Element::operator=(Element&& other) noexcept {
  assert_exists();
  other.assert_exists();

  ++move_counter;
  data = std::exchange(other.data, -1);
  other.moved_from = true;
  return *this;
}

Element::operator int() const {
  assert_exists();
  fault_injection_point();

  return data;
}

bool Element::is_moved_from() const {
  return moved_from;
}

void Element::reset_counters() noexcept {
  copy_counter = 0;
  move_counter = 0;
}

size_t Element::get_copy_counter() noexcept {
  return copy_counter;
}

size_t Element::get_move_counter() noexcept {
  return move_counter;
}

void Element::add_instance() noexcept {
  FaultInjectionDisable dg;
  auto p = instances.insert(this);
  if (!p.second) {
    FAIL_CHECK(
        "A new object is created at the address " << static_cast<void*>(this)
                                                  << " while the previous object at this address was not destroyed"
    );
  }
}

void Element::delete_instance() noexcept {
  FaultInjectionDisable dg;
  size_t erased = instances.erase(this);
  if (erased != 1) {
    FAIL_CHECK("Attempt of destroying non-existing object at address " << static_cast<void*>(this));
  }
}

void Element::assert_exists() const noexcept {
  FaultInjectionDisable dg;
  bool exists = instances.find(this) != instances.end();
  if (!exists) {
    FAIL_CHECK("Accessing a non-existing object at address " << static_cast<const void*>(this));
  }
}

std::set<const Element*> Element::instances;

NoNewInstancesGuard::NoNewInstancesGuard()
    : old_instances(Element::instances) {}

NoNewInstancesGuard::~NoNewInstancesGuard() {
  CHECK(old_instances == Element::instances);
}

void NoNewInstancesGuard::expect_no_instances() {
  CHECK(old_instances == Element::instances);
}

bool NoNewInstancesGuard::check_no_new_instances() const noexcept {
  return old_instances == Element::instances;
}
} // namespace ct_test
