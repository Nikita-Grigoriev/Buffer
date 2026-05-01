#include "circular-buffer.h"
#include "element.h"
#include "test-utils.h"

#include <utility>

using Container = ct_test::Container;
using Element = ct_test::Element;

static_assert(
    !std::is_constructible_v<Container::Iterator, std::nullptr_t>,
    "Iterator should not be constructible from nullptr\n"
);
static_assert(
    !std::is_constructible_v<Container::ConstIterator, std::nullptr_t>,
    "ConstIterator should not be constructible from nullptr\n"
);
static_assert(
    !std::is_constructible_v<Container::ReverseIterator, std::nullptr_t>,
    "ReverseIterator should not be constructible from nullptr\n"
);
static_assert(
    !std::is_constructible_v<Container::ConstReverseIterator, std::nullptr_t>,
    "ConstReverseIterator should not be constructible from nullptr\n"
);

static_assert(std::is_trivial_v<Container::Iterator>);
static_assert(std::is_trivial_v<Container::ConstIterator>);

static_assert(std::is_same_v<Element, Container::Iterator::value_type>);
static_assert(std::is_same_v<Element&, Container::Iterator::reference>);
static_assert(std::is_same_v<Element*, Container::Iterator::pointer>);
static_assert(std::is_same_v<ptrdiff_t, Container::Iterator::difference_type>);
static_assert(std::is_same_v<std::random_access_iterator_tag, Container::Iterator::iterator_category>);

static_assert(std::is_same_v<Element, Container::ConstIterator::value_type>);
static_assert(std::is_same_v<const Element&, Container::ConstIterator::reference>);
static_assert(std::is_same_v<const Element*, Container::ConstIterator::pointer>);
static_assert(std::is_same_v<ptrdiff_t, Container::ConstIterator::difference_type>);
static_assert(std::is_same_v<std::random_access_iterator_tag, Container::ConstIterator::iterator_category>);
