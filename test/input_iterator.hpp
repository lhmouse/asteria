// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_TEST_INPUT_ITERATOR_
#define ASTERIA_TEST_INPUT_ITERATOR_

#include <cstddef>
#include <iterator>
#include <stdexcept>

namespace cow_test {

// A minimal legacy input iterator. Its category is `std::input_iterator_tag`,
// so `estimate_distance()` cannot compute a distance in advance.
template<typename elementT>
class input_iterator
  {
  public:
    using iterator_category  = ::std::input_iterator_tag;
    using value_type         = elementT;
    using difference_type    = ::std::ptrdiff_t;
    using pointer            = const elementT*;
    using reference          = const elementT&;

  private:
    const elementT* m_ptr = nullptr;

  public:
    constexpr input_iterator() noexcept = default;

    explicit constexpr
    input_iterator(const elementT* ptr) noexcept
      :
        m_ptr(ptr)
      {
      }

    reference
    operator*() const noexcept
      {
        return *this->m_ptr;
      }

    pointer
    operator->() const noexcept
      {
        return this->m_ptr;
      }

    input_iterator&
    operator++() noexcept
      {
        this->m_ptr += 1;
        return *this;
      }

    input_iterator
    operator++(int) noexcept
      {
        auto old = *this;
        this->m_ptr += 1;
        return old;
      }

    friend constexpr
    bool
    operator==(const input_iterator& lhs, const input_iterator& rhs) noexcept
      {
        return lhs.m_ptr == rhs.m_ptr;
      }

    friend constexpr
    bool
    operator!=(const input_iterator& lhs, const input_iterator& rhs) noexcept
      {
        return lhs.m_ptr != rhs.m_ptr;
      }
  };

// Adapts another iterator type as a single-pass input iterator.
template<typename iteratorT>
class input_iterator_adapter
  {
  public:
    using iterator_category  = ::std::input_iterator_tag;
    using value_type         = typename ::std::iterator_traits<iteratorT>::value_type;
    using difference_type    = typename ::std::iterator_traits<iteratorT>::difference_type;
    using pointer            = typename ::std::iterator_traits<iteratorT>::pointer;
    using reference          = typename ::std::iterator_traits<iteratorT>::reference;

  private:
    iteratorT m_it = { };

  public:
    constexpr input_iterator_adapter() noexcept = default;

    explicit constexpr
    input_iterator_adapter(iteratorT it) noexcept
      :
        m_it(it)
      {
      }

    reference
    operator*() const noexcept
      {
        return *this->m_it;
      }

    pointer
    operator->() const noexcept
      {
        return this->m_it.operator->();
      }

    input_iterator_adapter&
    operator++() noexcept
      {
        ++ this->m_it;
        return *this;
      }

    input_iterator_adapter
    operator++(int) noexcept
      {
        auto old = *this;
        ++ this->m_it;
        return old;
      }

    friend constexpr
    bool
    operator==(const input_iterator_adapter& lhs,
                const input_iterator_adapter& rhs) noexcept
      {
        return lhs.m_it == rhs.m_it;
      }

    friend constexpr
    bool
    operator!=(const input_iterator_adapter& lhs,
                const input_iterator_adapter& rhs) noexcept
      {
        return lhs.m_it != rhs.m_it;
      }
  };

// An input iterator that throws when incremented past a chosen position.
template<typename elementT>
class throwing_input_iterator
  {
  public:
    using iterator_category  = ::std::input_iterator_tag;
    using value_type         = elementT;
    using difference_type    = ::std::ptrdiff_t;
    using pointer            = const elementT*;
    using reference          = const elementT&;

  private:
    const elementT* m_ptr = nullptr;
    const elementT* m_throw_at = nullptr;

  public:
    constexpr throwing_input_iterator() noexcept = default;

    explicit constexpr
    throwing_input_iterator(const elementT* ptr, const elementT* throw_at = nullptr) noexcept
      :
        m_ptr(ptr), m_throw_at(throw_at)
      {
      }

    reference
    operator*() const noexcept
      {
        return *this->m_ptr;
      }

    pointer
    operator->() const noexcept
      {
        return this->m_ptr;
      }

    throwing_input_iterator&
    operator++()
      {
        if(this->m_throw_at && (this->m_ptr == this->m_throw_at))
          throw ::std::runtime_error("throwing_input_iterator: injected failure");
        this->m_ptr += 1;
        return *this;
      }

    throwing_input_iterator
    operator++(int)
      {
        auto old = *this;
        ++ (*this);
        return old;
      }

    friend constexpr
    bool
    operator==(const throwing_input_iterator& lhs,
                const throwing_input_iterator& rhs) noexcept
      {
        return lhs.m_ptr == rhs.m_ptr;
      }

    friend constexpr
    bool
    operator!=(const throwing_input_iterator& lhs,
                const throwing_input_iterator& rhs) noexcept
      {
        return lhs.m_ptr != rhs.m_ptr;
      }
  };

}  // namespace cow_test

#endif  // ASTERIA_TEST_INPUT_ITERATOR_
