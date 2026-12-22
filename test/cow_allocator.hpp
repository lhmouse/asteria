// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_TEST_COW_ALLOCATOR_
#define ASTERIA_TEST_COW_ALLOCATOR_

#include <cstddef>
#include <cstdlib>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace cow_test {

template<typename elementT>
class fat_pointer;

template<typename elementT>
class test_allocator;

// Shared allocation statistics for all instantiations of `test_allocator`.
inline size_t alloc_live_allocs = 0;
inline size_t alloc_total_allocs = 0;
inline size_t alloc_total_deallocs = 0;
inline size_t alloc_fail_remaining = static_cast<size_t>(-1);
inline size_t alloc_live_objects = 0;
inline size_t alloc_total_constructs = 0;
inline size_t alloc_total_destroys = 0;

struct alloc_state
  {
    static void
    reset() noexcept
      {
        alloc_live_allocs = 0;
        alloc_total_allocs = 0;
        alloc_total_deallocs = 0;
        alloc_fail_remaining = static_cast<size_t>(-1);
        alloc_live_objects = 0;
        alloc_total_constructs = 0;
        alloc_total_destroys = 0;
      }

    // Allow `n` more successful allocations, then throw `std::bad_alloc`
    // from the next one. The failure is one-shot.
    static void
    fail_after(size_t n) noexcept
      {
        alloc_fail_remaining = n;
      }

    static void
    dont_fail() noexcept
      {
        alloc_fail_remaining = static_cast<size_t>(-1);
      }
  };

// A "fat" fancy pointer carrying both the address and the number of elements
// in the allocation. In particular it does NOT provide `operator->` and is not
// convertible to a raw pointer, so any code that assumes a raw pointer will
// fail to compile.
template<typename elementT>
class fat_pointer
  {
    template<typename> friend class fat_pointer;
    template<typename> friend class test_allocator;

  private:
    elementT* m_ptr = nullptr;
    size_t m_count = 0;

  public:
    using element_type = elementT;

    constexpr fat_pointer() noexcept = default;

    constexpr fat_pointer(::std::nullptr_t) noexcept
      :
        m_ptr(nullptr), m_count(0)
      {
      }

    explicit constexpr
    fat_pointer(elementT* ptr, size_t count = 1) noexcept
      :
        m_ptr(ptr), m_count(count)
      {
      }

    template<typename otherT,
    typename ::std::enable_if<::std::is_convertible<otherT*, elementT*>::value, int>::type = 0>
    constexpr
    fat_pointer(const fat_pointer<otherT>& other) noexcept
      :
        m_ptr(other.m_ptr), m_count(other.m_count)
      {
      }

    template<typename otherT,
    typename ::std::enable_if<::std::is_convertible<otherT*, elementT*>::value
        && !::std::is_same<otherT, elementT>::value, int>::type = 0>
    fat_pointer&
    operator=(const fat_pointer<otherT>& other) noexcept
      {
        this->m_ptr = other.m_ptr;
        this->m_count = other.m_count;
        return *this;
      }

    typename ::std::add_lvalue_reference<elementT>::type
    operator*() const noexcept
      {
        return *this->m_ptr;
      }

    explicit constexpr
    operator bool() const noexcept
      {
        return this->m_ptr != nullptr;
      }

    friend constexpr
    bool
    operator==(const fat_pointer& lhs, const fat_pointer& rhs) noexcept
      {
        return lhs.m_ptr == rhs.m_ptr;
      }

    friend constexpr
    bool
    operator!=(const fat_pointer& lhs, const fat_pointer& rhs) noexcept
      {
        return lhs.m_ptr != rhs.m_ptr;
      }

    friend constexpr
    bool
    operator==(const fat_pointer& ptr, ::std::nullptr_t) noexcept
      {
        return ptr.m_ptr == nullptr;
      }

    friend constexpr
    bool
    operator!=(const fat_pointer& ptr, ::std::nullptr_t) noexcept
      {
        return ptr.m_ptr != nullptr;
      }

    friend constexpr
    bool
    operator==(::std::nullptr_t, const fat_pointer& ptr) noexcept
      {
        return ptr.m_ptr == nullptr;
      }

    friend constexpr
    bool
    operator!=(::std::nullptr_t, const fat_pointer& ptr) noexcept
      {
        return ptr.m_ptr != nullptr;
      }
  };

template<typename elementT>
class test_allocator
  {
    template<typename> friend class test_allocator;

  private:
    int m_id = 0;

  public:
    using value_type = elementT;
    using pointer = fat_pointer<elementT>;
    using size_type = size_t;
    using difference_type = ptrdiff_t;

    template<typename otherT>
    struct rebind
      {
        using other = test_allocator<otherT>;
      };

    constexpr test_allocator() noexcept = default;

    explicit constexpr
    test_allocator(int id) noexcept
      :
        m_id(id)
      {
      }

    template<typename otherT>
    constexpr
    test_allocator(const test_allocator<otherT>& other) noexcept
      :
        m_id(other.m_id)
      {
      }

    constexpr int
    id() const noexcept
      {
        return this->m_id;
      }

    pointer
    allocate(size_t n)
      {
        if(alloc_fail_remaining == 0) {
          alloc_fail_remaining = static_cast<size_t>(-1);
          throw ::std::bad_alloc();
        }
        if(alloc_fail_remaining != static_cast<size_t>(-1))
          alloc_fail_remaining -= 1;

        if(n > this->max_size())
          throw ::std::bad_alloc();

        void* raw = ::operator new(n * sizeof(elementT));
        alloc_live_allocs += 1;
        alloc_total_allocs += 1;
        return pointer(static_cast<elementT*>(raw), n);
      }

    void
    deallocate(pointer ptr, size_t n) noexcept
      {
        if(ptr == nullptr) {
          if(n != 0)
            ::std::abort();
          return;
        }

        // The fat pointer records how many elements were allocated. Make sure
        // the container passes the same count back.
        if(ptr.m_count != n)
          ::std::abort();

        alloc_live_allocs -= 1;
        alloc_total_deallocs += 1;
        ::operator delete(static_cast<void*>(::std::addressof(*ptr)));
      }

    size_t
    max_size() const noexcept
      {
        return static_cast<size_t>(-1) / sizeof(elementT);
      }

    template<typename objectT, typename... argsT>
    void
    construct(objectT* ptr, argsT&&... args)
      {
        ::new(static_cast<void*>(ptr)) objectT(::std::forward<argsT>(args)...);
        alloc_live_objects += 1;
        alloc_total_constructs += 1;
      }

    template<typename objectT>
    void
    destroy(objectT* ptr) noexcept
      {
        ptr->~objectT();
        alloc_live_objects -= 1;
        alloc_total_destroys += 1;
      }

    friend
    bool
    operator==(const test_allocator& lhs, const test_allocator& rhs) noexcept
      {
        return lhs.m_id == rhs.m_id;
      }

    friend
    bool
    operator!=(const test_allocator& lhs, const test_allocator& rhs) noexcept
      {
        return lhs.m_id != rhs.m_id;
      }
  };

}  // namespace cow_test

namespace std {

template<typename elementT>
struct pointer_traits<cow_test::fat_pointer<elementT>>
  {
    using pointer = cow_test::fat_pointer<elementT>;
    using element_type = elementT;
    using difference_type = ptrdiff_t;

    template<typename otherT>
    using rebind = cow_test::fat_pointer<otherT>;

    static constexpr
    pointer
    pointer_to(element_type& ref) noexcept
      {
        return pointer(::std::addressof(ref));
      }
  };

}  // namespace std

#endif  // ASTERIA_TEST_COW_ALLOCATOR_
