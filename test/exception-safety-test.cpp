#include "circular-buffer.h"
#include "element.h"
#include "fault-injection.h"
#include "test-utils.h"

#include <catch2/catch_all.hpp>

namespace ct_test {
class ExceptionSafetyTest : public BaseTest {};

TEST_CASE_METHOD(ExceptionSafetyTest, "default ctor nothrow") {
  assert_nothrow([] { Container c; });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "push_back lvalue") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4});

    StrongExceptionSafetyGuard sg(c);
    Element e = 42;
    c.push_back(e);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "push_back xvalue") {
  faulty_run([] {
    Container c;
    mass_push_back_rvalue(c, {1, 2, 3, 4});

    Element e = 42;
    StrongExceptionSafetyGuard sg_c(c);
    StrongExceptionSafetyGuard sg_e(e);
    c.push_back(std::move(e));
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "push_back prvalue") {
  faulty_run([] {
    Container c;
    mass_push_back_rvalue(c, {1, 2, 3, 4});

    StrongExceptionSafetyGuard sg(c);
    c.push_back(42);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "push_front lvalue") {
  faulty_run([] {
    Container c;
    mass_push_front(c, {1, 2, 3, 4});

    StrongExceptionSafetyGuard sg(c);
    Element e = 42;
    c.push_front(e);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "push_front xvalue") {
  faulty_run([] {
    Container c;
    mass_push_front_rvalue(c, {1, 2, 3, 4});

    Element e = 42;
    StrongExceptionSafetyGuard sg_c(c);
    StrongExceptionSafetyGuard sg_e(e);
    c.push_front(std::move(e));
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "push_front prvalue") {
  faulty_run([] {
    Container c;
    mass_push_front_rvalue(c, {1, 2, 3, 4});

    StrongExceptionSafetyGuard sg(c);
    c.push_front(42);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "insert 1 lvalue") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4, 5});

    Element e = 42;
    StrongExceptionSafetyGuard sg(c);
    c.insert(c.begin() + 2, e);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "insert 1 xvalue") {
  faulty_run([] {
    Container c;
    mass_push_back_rvalue(c, {1, 2, 3, 4, 5});

    Element e = 42;
    StrongExceptionSafetyGuard sg_c(c);
    StrongExceptionSafetyGuard sg_e(e);
    c.insert(c.begin() + 2, std::move(42));
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "insert 1 prvalue") {
  faulty_run([] {
    Container c;
    mass_push_back_rvalue(c, {1, 2, 3, 4, 5});

    StrongExceptionSafetyGuard sg(c);
    c.insert(c.begin() + 2, 42);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "insert 2 lvalue") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4, 5});

    Element e = 42;
    StrongExceptionSafetyGuard sg(c);
    c.insert(c.begin() + 3, e);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "insert 2 xvalue") {
  faulty_run([] {
    Container c;
    mass_push_back_rvalue(c, {1, 2, 3, 4, 5});

    Element e = 42;
    StrongExceptionSafetyGuard sg_c(c);
    StrongExceptionSafetyGuard sg_e(e);
    c.insert(c.begin() + 3, std::move(e));
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "insert 2 prvalue") {
  faulty_run([] {
    Container c;
    mass_push_back_rvalue(c, {1, 2, 3, 4, 5});

    StrongExceptionSafetyGuard sg(c);
    c.insert(c.begin() + 3, 42);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "erase 1") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4, 5, 6});

    StrongExceptionSafetyGuard sg(c);
    c.erase(c.begin() + 2);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "erase 2") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4, 5, 6});

    StrongExceptionSafetyGuard sg(c);
    c.erase(c.begin() + 3);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "erase range") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4, 5, 6, 7, 8});

    StrongExceptionSafetyGuard sg(c);
    c.erase(c.begin() + 2, c.end() - 2);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "clear nothrow") {
  assert_nothrow([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4});
    c.clear();
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "exception in copy ctor") {
  faulty_run([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4, 5});

    Container c2 = c;
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "move ctor nothrow") {
  assert_nothrow([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4});
    Container c2 = std::move(c);
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "exception in copy assignment") {
  faulty_run([] {
    Container c1;
    mass_push_back(c1, {1, 2, 3, 4});

    Container c2;
    mass_push_back(c2, {5, 6, 7, 8, 9});

    StrongExceptionSafetyGuard sg(c1);
    c1 = c2;
  });
}

TEST_CASE_METHOD(ExceptionSafetyTest, "move assignment nothrow") {
  assert_nothrow([] {
    Container c;
    mass_push_back(c, {1, 2, 3, 4});
    Container c2;
    mass_push_back(c2, {5, 6, 7, 8});
    c2 = std::move(c);
  });
}
} // namespace ct_test
