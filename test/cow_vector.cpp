// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "cow_allocator.hpp"
#include "input_iterator.hpp"
#include "../asteria/rocket/cow_vector.hpp"
#include <cstring>
#include <stdexcept>
#include <vector>
using namespace ::asteria;
using namespace ::cow_test;

namespace {

using test_vector = cow_vector<int, test_allocator<int>>;
using test_alloc = test_allocator<int>;

constexpr size_t large_size = 10000;

// Counters for `test_value` objects.
size_t tv_live = 0;
size_t tv_constructed = 0;
size_t tv_destroyed = 0;
size_t tv_throw_remaining = static_cast<size_t>(-1);

static void
tv_maybe_throw()
  {
    if(tv_throw_remaining == 0) {
      tv_throw_remaining = static_cast<size_t>(-1);
      throw ::std::runtime_error("test_value: injected failure");
    }
    if(tv_throw_remaining != static_cast<size_t>(-1))
      tv_throw_remaining -= 1;
  }

static void
tv_dont_throw() noexcept
  {
    tv_throw_remaining = static_cast<size_t>(-1);
  }

static void
tv_fail_after(size_t n) noexcept
  {
    tv_throw_remaining = n;
  }

struct test_value
  {
    int value = 0;

    test_value()
      {
        tv_maybe_throw();
        tv_live += 1;
        tv_constructed += 1;
      }

    explicit test_value(int v)
      :
        value(v)
      {
        tv_maybe_throw();
        tv_live += 1;
        tv_constructed += 1;
      }

    test_value(const test_value& other)
      :
        value(other.value)
      {
        tv_maybe_throw();
        tv_live += 1;
        tv_constructed += 1;
      }

    test_value(test_value&& other)
      :
        value(other.value)
      {
        tv_maybe_throw();
        tv_live += 1;
        tv_constructed += 1;
      }

    test_value&
    operator=(const test_value& other) noexcept
      {
        this->value = other.value;
        return *this;
      }

    test_value&
    operator=(test_value&& other) noexcept
      {
        this->value = other.value;
        return *this;
      }

    ~test_value()
      {
        tv_live -= 1;
        tv_destroyed += 1;
      }
  };

// A value type that is movable but not copyable.
struct move_only_value
  {
    int value = 0;

    move_only_value() = default;

    explicit move_only_value(int v)
      :
        value(v)
      {
      }

    move_only_value(const move_only_value&) = delete;
    move_only_value& operator=(const move_only_value&) = delete;

    move_only_value(move_only_value&& other) noexcept
      :
        value(other.value)
      {
        other.value = -1;
      }

    move_only_value&
    operator=(move_only_value&& other) noexcept
      {
        this->value = other.value;
        other.value = -1;
        return *this;
      }
  };

// A value type that is copyable but not movable.
struct non_movable_value
  {
    int value = 0;

    non_movable_value() = default;

    explicit non_movable_value(int v)
      :
        value(v)
      {
      }

    non_movable_value(const non_movable_value& other)
      :
        value(other.value)
      {
      }

    non_movable_value&
    operator=(const non_movable_value& other)
      {
        this->value = other.value;
        return *this;
      }

    non_movable_value(non_movable_value&&) = delete;
    non_movable_value& operator=(non_movable_value&&) = delete;
  };

static void
check_no_leaks()
  {
    ASTERIA_TEST_CHECK(alloc_live_allocs == 0);
    ASTERIA_TEST_CHECK(alloc_total_allocs == alloc_total_deallocs);
    ASTERIA_TEST_CHECK(alloc_live_objects == 0);
    ASTERIA_TEST_CHECK(alloc_total_constructs == alloc_total_destroys);
    ASTERIA_TEST_CHECK(tv_live == 0);
    ASTERIA_TEST_CHECK(tv_constructed == tv_destroyed);
  }

static void
check_contents(const test_vector& vec, const int* expected, size_t n)
  {
    ASTERIA_TEST_CHECK(vec.size() == n);
    ASTERIA_TEST_CHECK(vec.ssize() == static_cast<test_vector::difference_type>(n));
    ASTERIA_TEST_CHECK(vec.empty() == (n == 0));
    if(n != 0) {
      ASTERIA_TEST_CHECK(::std::memcmp(vec.data(), expected, sizeof(int) * n) == 0);
      ASTERIA_TEST_CHECK(vec.front() == expected[0]);
      ASTERIA_TEST_CHECK(vec.back() == expected[n - 1]);
      ASTERIA_TEST_CHECK(vec.at(0) == expected[0]);
      ASTERIA_TEST_CHECK(vec.at(n - 1) == expected[n - 1]);
      ASTERIA_TEST_CHECK(*vec.ptr(0) == expected[0]);
      ASTERIA_TEST_CHECK(*vec.ptr(n - 1) == expected[n - 1]);
    }
    ASTERIA_TEST_CHECK(vec.ptr(n) == nullptr);
  }

static void
test_construction()
  {
    alloc_state::reset();

    {
      test_vector vec;
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.size() == 0);
      ASTERIA_TEST_CHECK(vec.capacity() == 0);
      ASTERIA_TEST_CHECK(!vec.unique());
      ASTERIA_TEST_CHECK(vec.use_count() == 0);
      ASTERIA_TEST_CHECK(vec.max_size() > 0);
      ASTERIA_TEST_CHECK(vec.begin() == vec.end());
      ASTERIA_TEST_CHECK(vec.rbegin() == vec.rend());
      ASTERIA_TEST_CHECK(vec.ptr(0) == nullptr);
    }

    {
      test_vector vec(test_alloc(7));
      ASTERIA_TEST_CHECK(vec.get_allocator().id() == 7);
      const test_vector& cvec = vec;
      ASTERIA_TEST_CHECK(cvec.get_allocator().id() == 7);
      ASTERIA_TEST_CHECK(vec.empty());
    }

    {
      test_vector vec(size_t(4), test_alloc(8));
      ASTERIA_TEST_CHECK(vec.get_allocator().id() == 8);
      static constexpr int expected[] = { 0, 0, 0, 0 };
      check_contents(vec, expected, 4);

      test_vector vec2(size_t(3), 7, test_alloc(9));
      ASTERIA_TEST_CHECK(vec2.get_allocator().id() == 9);
      static constexpr int expected2[] = { 7, 7, 7 };
      check_contents(vec2, expected2, 3);

      static constexpr int src[] = { 10, 20, 30 };
      test_vector vec3(src, src + 3, test_alloc(10));
      ASTERIA_TEST_CHECK(vec3.get_allocator().id() == 10);
      check_contents(vec3, src, 3);

      test_vector vec4({ 1, 2, 3 }, test_alloc(11));
      ASTERIA_TEST_CHECK(vec4.get_allocator().id() == 11);
      static constexpr int expected4[] = { 1, 2, 3 };
      check_contents(vec4, expected4, 3);
    }

    {
      // Non-standard variadic constructor extension.
      cow_vector<test_value, test_allocator<test_value>> values(size_t(3), 42);
      ASTERIA_TEST_CHECK(values.size() == 3);
      ASTERIA_TEST_CHECK(values.at(0).value == 42);
      ASTERIA_TEST_CHECK(values.at(1).value == 42);
      ASTERIA_TEST_CHECK(values.at(2).value == 42);
    }

    {
      static constexpr int expected[] = { 1, 2, 3 };
      test_vector base({ 1, 2, 3 }, test_alloc(12));

      test_vector copy(base);
      ASTERIA_TEST_CHECK(copy.get_allocator().id() == 12);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      ASTERIA_TEST_CHECK(base.use_count() == 2);
      ASTERIA_TEST_CHECK(copy.data() == base.data());
      check_contents(copy, expected, 3);

      test_vector copy2(base, test_alloc(13));
      ASTERIA_TEST_CHECK(copy2.get_allocator().id() == 13);
      ASTERIA_TEST_CHECK(copy2.use_count() == 3);
      ASTERIA_TEST_CHECK(copy2.data() == base.data());
      check_contents(copy2, expected, 3);

      const int* old_data = base.data();
      test_vector moved(move(base));
      ASTERIA_TEST_CHECK(moved.data() == old_data);
      check_contents(moved, expected, 3);
      ASTERIA_TEST_CHECK(base.empty());
      ASTERIA_TEST_CHECK(base.capacity() == 0);
      ASTERIA_TEST_CHECK(base.use_count() == 0);

      test_vector moved2(move(moved), test_alloc(14));
      ASTERIA_TEST_CHECK(moved2.get_allocator().id() == 14);
      check_contents(moved2, expected, 3);
      ASTERIA_TEST_CHECK(moved.empty());
      ASTERIA_TEST_CHECK(moved.capacity() == 0);
    }

    {
      test_vector lhs({ 1, 2 }, test_alloc(1));
      test_vector rhs({ 3, 4, 5 }, test_alloc(2));

      // Copy assignment shares storage; allocator propagation is off by default.
      lhs = rhs;
      ASTERIA_TEST_CHECK(lhs.get_allocator().id() == 1);
      ASTERIA_TEST_CHECK(lhs.use_count() == 2);
      ASTERIA_TEST_CHECK(lhs.data() == rhs.data());
      static constexpr int expected[] = { 3, 4, 5 };
      check_contents(lhs, expected, 3);

      // Move assignment transfers storage. The source obtains the previous
      // storage of the destination (allocators are not propagated here).
      test_vector other({ 6, 7 }, test_alloc(3));
      const int* old_data = other.data();
      test_vector target({ 8 }, test_alloc(4));
      target = move(other);
      ASTERIA_TEST_CHECK(target.data() == old_data);
      ASTERIA_TEST_CHECK(target.get_allocator().id() == 4);
      static constexpr int expected2[] = { 6, 7 };
      check_contents(target, expected2, 2);
      static constexpr int expected_old_target[] = { 8 };
      check_contents(other, expected_old_target, 1);
      ASTERIA_TEST_CHECK(other.get_allocator().id() == 3);

      // Initializer-list assignment.
      target = { 9, 10, 11 };
      static constexpr int expected3[] = { 9, 10, 11 };
      check_contents(target, expected3, 3);

      // Self-assignment.
      target = target;
      check_contents(target, expected3, 3);

      // Swap.
      test_vector a({ 1 }, test_alloc(5));
      test_vector b({ 2, 3 }, test_alloc(5));
      a.swap(b);
      static constexpr int expected_a[] = { 2, 3 };
      static constexpr int expected_b[] = { 1 };
      check_contents(a, expected_a, 2);
      check_contents(b, expected_b, 1);
      swap(a, b);
      check_contents(a, expected_b, 1);
      check_contents(b, expected_a, 2);
      ASTERIA_TEST_CHECK(a.get_allocator().id() == 5);
      ASTERIA_TEST_CHECK(b.get_allocator().id() == 5);
    }

    check_no_leaks();
  }

static void
test_iterators_and_access()
  {
    alloc_state::reset();

    {
      test_vector vec({ 1, 2, 3, 4 }, test_alloc(1));
      const test_vector& cvec = vec;

      size_t i = 0;
      for(auto it = cvec.begin();  it != cvec.end();  ++ it) {
        ASTERIA_TEST_CHECK(*it == static_cast<int>(i + 1));
        ASTERIA_TEST_CHECK(it[0] == static_cast<int>(i + 1));
        i ++;
      }
      ASTERIA_TEST_CHECK(i == 4);

      test_vector reversed;
      for(auto it = cvec.rbegin();  it != cvec.rend();  ++ it)
        reversed.push_back(*it);
      static constexpr int expected_rev[] = { 4, 3, 2, 1 };
      check_contents(reversed, expected_rev, 4);

      auto b = cvec.begin();
      auto e = cvec.end();
      ASTERIA_TEST_CHECK(e - b == 4);
      ASTERIA_TEST_CHECK(b + 2 < e);
      ASTERIA_TEST_CHECK(b[2] == 3);
      ASTERIA_TEST_CHECK(*(e - 1) == 4);
      ASTERIA_TEST_CHECK((2 + b) == b + 2);
      ASTERIA_TEST_CHECK(b != e);
      ASTERIA_TEST_CHECK(b <= e);
      ASTERIA_TEST_CHECK(e >= b);
      ASTERIA_TEST_CHECK(e > b);

      // Mutable iterators.
      for(auto it = vec.mut_begin();  it != vec.mut_end();  ++ it)
        *it = *it * 10;
      static constexpr int expected_mut[] = { 10, 20, 30, 40 };
      check_contents(vec, expected_mut, 4);

      auto rb = vec.mut_rbegin();
      auto re = vec.mut_rend();
      while(rb != re) {
        *rb += 1;
        ++ rb;
      }
      static constexpr int expected_mut2[] = { 11, 21, 31, 41 };
      check_contents(vec, expected_mut2, 4);

      // Reversed iteration is in reverse order.
      test_vector slice;
      for(auto it = cvec.rbegin();  it != cvec.rend();  ++ it)
        slice.push_back(*it);
      static constexpr int expected_slice[] = { 41, 31, 21, 11 };
      check_contents(slice, expected_slice, 4);

      // Move iterators.
      test_vector moved;
      for(auto it = vec.move_begin();  it != vec.move_end();  ++ it)
        moved.push_back(*it);
      check_contents(moved, expected_mut2, 4);

      // Element access.
      ASTERIA_TEST_CHECK(vec[1] == 21);
      ASTERIA_TEST_CHECK(vec.at(2) == 31);
      ASTERIA_TEST_CHECK(vec.front() == 11);
      ASTERIA_TEST_CHECK(vec.back() == 41);
      ASTERIA_TEST_CHECK(*vec.mut_ptr(0) == 11);
      ASTERIA_TEST_CHECK(vec.mut_ptr(4) == nullptr);
      vec.mut(0) = 5;
      *vec.mut_ptr(1) = 6;
      vec.mut_front() = 7;
      vec.mut_back() = 8;
      static constexpr int expected_mut3[] = { 7, 6, 31, 8 };
      check_contents(vec, expected_mut3, 4);

      ASTERIA_TEST_CHECK_CATCH(vec.at(4));
      ASTERIA_TEST_CHECK_CATCH(vec.at(static_cast<test_vector::size_type>(-1)));
    }

    {
      // Copy-on-write.
      test_vector orig({ 1, 2, 3 }, test_alloc(2));
      test_vector copy(orig);
      ASTERIA_TEST_CHECK(orig.use_count() == 2);
      ASTERIA_TEST_CHECK(copy.data() == orig.data());

      copy.mut(1) = 20;
      ASTERIA_TEST_CHECK(copy.unique());
      ASTERIA_TEST_CHECK(orig.unique());
      ASTERIA_TEST_CHECK(copy.data() != orig.data());
      static constexpr int expected_orig[] = { 1, 2, 3 };
      static constexpr int expected_copy[] = { 1, 20, 3 };
      check_contents(orig, expected_orig, 3);
      check_contents(copy, expected_copy, 3);

      int* ptr = copy.mut_data();
      ASTERIA_TEST_CHECK(ptr == copy.mut_ptr(0));
      ptr[0] = 10;
      static constexpr int expected_copy2[] = { 10, 20, 3 };
      check_contents(copy, expected_copy2, 3);

      test_vector shared({ 4, 5 }, test_alloc(3));
      test_vector shared2(shared);
      ASTERIA_TEST_CHECK(shared2.mut_ptr(0) != nullptr);
      ASTERIA_TEST_CHECK(shared2.unique());
      ASTERIA_TEST_CHECK(shared.unique());
      static constexpr int expected_shared[] = { 4, 5 };
      check_contents(shared, expected_shared, 2);
      check_contents(shared2, expected_shared, 2);
    }

    check_no_leaks();
  }

static void
test_capacity()
  {
    alloc_state::reset();

    {
      test_vector vec({ 1, 2, 3 }, test_alloc(1));
      static constexpr int expected[] = { 1, 2, 3 };
      check_contents(vec, expected, 3);
      ASTERIA_TEST_CHECK(vec.unique());
      ASTERIA_TEST_CHECK(vec.use_count() == 1);

      vec.resize(5, 9);
      static constexpr int expected2[] = { 1, 2, 3, 9, 9 };
      check_contents(vec, expected2, 5);

      vec.resize(2);
      check_contents(vec, expected, 2);

      vec.resize(0);
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.capacity() >= 3);

      vec.assign(expected, expected + 3);
      check_contents(vec, expected, 3);

      vec.assign_n(size_t(3), 5);
      static constexpr int fives[] = { 5, 5, 5 };
      check_contents(vec, fives, 3);

      vec.resize(5);
      static constexpr int fives_zeros[] = { 5, 5, 5, 0, 0 };
      check_contents(vec, fives_zeros, 5);

      vec.assign(expected, expected + 3);
      check_contents(vec, expected, 3);

      vec.reserve(100);
      ASTERIA_TEST_CHECK(vec.capacity() >= 100);
      check_contents(vec, expected, 3);

      auto cap = vec.capacity();
      vec.reserve(10);
      ASTERIA_TEST_CHECK(vec.capacity() == cap);
      check_contents(vec, expected, 3);

      vec.shrink_to_fit();
      ASTERIA_TEST_CHECK(vec.capacity() >= vec.size());
      ASTERIA_TEST_CHECK(vec.capacity() < cap);
      check_contents(vec, expected, 3);

      vec.reserve(100);
      cap = vec.capacity();
      vec.reserve(0);
      ASTERIA_TEST_CHECK(vec.capacity() < cap);
      check_contents(vec, expected, 3);

      // Clear preserves allocation when unique.
      cap = vec.capacity();
      vec.clear();
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.size() == 0);
      ASTERIA_TEST_CHECK(vec.capacity() == cap);
      ASTERIA_TEST_CHECK(vec.use_count() == 1);

      vec.shrink_to_fit();
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.capacity() == 0);

      // Clearing a shared vector detaches and releases storage.
      test_vector base({ 1, 2 }, test_alloc(2));
      test_vector copy(base);
      copy.clear();
      ASTERIA_TEST_CHECK(copy.empty());
      ASTERIA_TEST_CHECK(copy.capacity() == 0);
      ASTERIA_TEST_CHECK(base.unique());
      static constexpr int expected3[] = { 1, 2 };
      check_contents(base, expected3, 2);

      // The minimum capacity is rounded up to whole storage blocks. If the
      // rounded capacity equals the current capacity, `shrink_to_fit()` shall
      // not reallocate even if `size() < capacity()`.
      test_vector granular(size_t(2), test_alloc(3));
      ASTERIA_TEST_CHECK(granular.size() == 2);
      ASTERIA_TEST_CHECK(granular.capacity() > granular.size());
      auto granular_cap = granular.capacity();
      const int* granular_data = granular.data();
      auto granular_allocs = alloc_total_allocs;
      granular.shrink_to_fit();
      ASTERIA_TEST_CHECK(granular.capacity() == granular_cap);
      ASTERIA_TEST_CHECK(granular.data() == granular_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == granular_allocs);
      static constexpr int granular_expected[] = { 0, 0 };
      check_contents(granular, granular_expected, 2);

      granular.reserve(0);
      ASTERIA_TEST_CHECK(granular.capacity() == granular_cap);
      ASTERIA_TEST_CHECK(granular.data() == granular_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == granular_allocs);
      check_contents(granular, granular_expected, 2);
    }

    check_no_leaks();
  }

static void
test_front_gap()
  {
    alloc_state::reset();

    {
      // `pop_front()` moves `data()` forward, leaving a gap before the first
      // element.
      test_vector vec({ 1, 2, 3, 4, 5 }, test_alloc(1));
      static constexpr int expected[] = { 1, 2, 3, 4, 5 };
      check_contents(vec, expected, 5);
      ASTERIA_TEST_CHECK(vec.unique());

      const int* p0 = vec.data();
      auto cap0 = vec.capacity();
      auto allocs = alloc_total_allocs;

      vec.pop_front_n(0);
      check_contents(vec, expected, 5);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.pop_front();
      static constexpr int expected2[] = { 2, 3, 4, 5 };
      check_contents(vec, expected2, 4);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 1);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 1);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.pop_front_n(3);
      static constexpr int expected3[] = { 5 };
      check_contents(vec, expected3, 1);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 4);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 4);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
    }

    {
      // Popping all elements leaves the whole allocation as a gap. Insertion
      // into the empty vector starts at the end of the gap, as the
      // front-insertion path is only used by non-empty vectors.
      test_vector vec({ 1, 2, 3 }, test_alloc(2));
      const int* p0 = vec.data();
      auto cap0 = vec.capacity();
      auto allocs = alloc_total_allocs;

      vec.pop_front_n(3);
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.data() == p0 + 3);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 3);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.pop_front_n(0);
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.data() == p0 + 3);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 3);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.insert(0, 9);
      static constexpr int expected[] = { 9 };
      check_contents(vec, expected, 1);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 3);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 3);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
    }

    {
      // `pop_front()` detaches shared storage instead of modifying it in place.
      test_vector base({ 1, 2, 3 }, test_alloc(3));
      test_vector copy(base);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);

      const int* base_data = base.data();
      auto allocs = alloc_total_allocs;
      copy.pop_front();
      ASTERIA_TEST_CHECK(copy.use_count() == 1);
      ASTERIA_TEST_CHECK(base.use_count() == 1);
      ASTERIA_TEST_CHECK(base.data() == base_data);
      ASTERIA_TEST_CHECK(copy.data() != base_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);

      static constexpr int base_expected[] = { 1, 2, 3 };
      check_contents(base, base_expected, 3);
      static constexpr int copy_expected[] = { 2, 3 };
      check_contents(copy, copy_expected, 2);
    }

    {
      // Inserting a single element at the beginning consumes the gap in place.
      test_vector vec({ 1, 2, 3, 4, 5 }, test_alloc(4));
      const int* p0 = vec.data();
      auto cap0 = vec.capacity();
      auto allocs = alloc_total_allocs;

      vec.pop_front_n(2);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 2);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 2);

      int lvalue = 9;
      vec.insert(0, lvalue);
      static constexpr int expected[] = { 9, 3, 4, 5 };
      check_contents(vec, expected, 4);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 1);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 1);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      int rvalue = 8;
      vec.insert(0, move(rvalue));
      static constexpr int expected2[] = { 8, 9, 3, 4, 5 };
      check_contents(vec, expected2, 5);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      // The gap is exhausted; the next insertion has to reallocate.
      vec.insert(0, 7);
      static constexpr int expected3[] = { 7, 8, 9, 3, 4, 5 };
      check_contents(vec, expected3, 6);
      ASTERIA_TEST_CHECK(vec.data() != p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
    }

    {
      // Repeated elements and initializer lists reuse the gap as well.
      test_vector vec({ 1, 2, 3, 4, 5 }, test_alloc(5));
      const int* p0 = vec.data();
      auto cap0 = vec.capacity();
      auto allocs = alloc_total_allocs;

      vec.pop_front_n(3);
      static constexpr int expected[] = { 4, 5 };
      check_contents(vec, expected, 2);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 3);

      vec.insert_n(0, size_t(2), 7);
      static constexpr int expected2[] = { 7, 7, 4, 5 };
      check_contents(vec, expected2, 4);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 1);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0 - 1);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.insert(0, { 8 });
      static constexpr int expected3[] = { 8, 7, 7, 4, 5 };
      check_contents(vec, expected3, 5);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
    }

    {
      // The iterator-based overloads reuse the gap and return an iterator to
      // the first inserted element.
      test_vector vec({ 1, 2, 3, 4, 5 }, test_alloc(6));
      const int* p0 = vec.data();
      auto cap0 = vec.capacity();
      auto allocs = alloc_total_allocs;

      vec.pop_front_n(4);
      static constexpr int expected[] = { 5 };
      check_contents(vec, expected, 1);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 4);

      auto it = vec.insert(vec.begin(), 9);
      ASTERIA_TEST_CHECK(it == vec.begin());
      ASTERIA_TEST_CHECK(*it == 9);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 3);

      it = vec.insert_n(vec.begin(), size_t(2), 8);
      ASTERIA_TEST_CHECK(it == vec.begin());
      ASTERIA_TEST_CHECK(*it == 8);
      ASTERIA_TEST_CHECK(vec.data() == p0 + 1);

      it = vec.insert(vec.begin(), { 7 });
      ASTERIA_TEST_CHECK(it == vec.begin());
      ASTERIA_TEST_CHECK(*it == 7);
      ASTERIA_TEST_CHECK(vec.data() == p0);

      static constexpr int expected2[] = { 7, 8, 8, 9, 5 };
      check_contents(vec, expected2, 5);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
    }

    {
      // Range overloads reuse the gap as well.
      test_vector vec({ 1, 2, 3, 4, 5 }, test_alloc(7));
      static constexpr int range[] = { 6, 7 };
      const int* p0 = vec.data();
      auto cap0 = vec.capacity();
      auto allocs = alloc_total_allocs;

      vec.pop_front_n(2);
      vec.insert(0, range, range + 2);
      static constexpr int expected[] = { 6, 7, 3, 4, 5 };
      check_contents(vec, expected, 5);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(vec.capacity() == cap0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.pop_front_n(2);
      auto it = vec.insert(vec.begin(), range, range + 2);
      ASTERIA_TEST_CHECK(it == vec.begin());
      ASTERIA_TEST_CHECK(*it == 6);
      check_contents(vec, expected, 5);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
    }

    {
      // Inserting at the beginning of a shared vector detaches the storage
      // rather than modifying the shared gap in place.
      test_vector base({ 1, 2, 3, 4, 5 }, test_alloc(8));
      base.pop_front_n(2);
      const int* base_data = base.data();
      test_vector copy(base);
      ASTERIA_TEST_CHECK(copy.data() == base_data);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);

      auto allocs = alloc_total_allocs;
      copy.insert(0, 9);
      ASTERIA_TEST_CHECK(copy.unique());
      ASTERIA_TEST_CHECK(base.unique());
      ASTERIA_TEST_CHECK(copy.data() != base_data);
      ASTERIA_TEST_CHECK(base.data() == base_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);

      static constexpr int base_expected[] = { 3, 4, 5 };
      check_contents(base, base_expected, 3);
      static constexpr int copy_expected[] = { 9, 3, 4, 5 };
      check_contents(copy, copy_expected, 4);
    }

    {
      // Reallocating at the front grows the gap exponentially, while keeping
      // the free space after the last element unchanged.
      test_vector vec({ 1, 2, 3, 4 }, test_alloc(9));
      auto cap = vec.capacity();
      auto tail = vec.capacity() - vec.size();
      const int* old_data = vec.data();
      auto allocs = alloc_total_allocs;

      vec.insert(0, 0);
      ASTERIA_TEST_CHECK(vec.data() != old_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
      ASTERIA_TEST_CHECK((vec.capacity() - vec.size()) >= tail);

      // The gap has `(17 | cap / 2) - 1` slots, all of which are consumed
      // in place before the next reallocation takes place.
      auto gap = (size_t(17) | (cap / 2)) - 1;
      ASTERIA_TEST_CHECK(gap != 0);
      const int* dp = vec.data();
      for(size_t k = 0;  k != gap;  ++ k) {
        vec.insert(0, static_cast<int>(k));
        ASTERIA_TEST_CHECK(vec.data() == dp - 1);
        dp = vec.data();
      }
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);

      vec.insert(0, 0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 2);
    }

    {
      // Same for repeated elements and ranges.
      test_vector vec({ 1, 2, 3, 4 }, test_alloc(10));
      auto cap = vec.capacity();
      auto tail = vec.capacity() - vec.size();

      vec.insert_n(0, size_t(2), 5);
      ASTERIA_TEST_CHECK((vec.capacity() - vec.size()) >= tail);
      auto gap = (size_t(2) | (cap / 2)) - 2;
      ASTERIA_TEST_CHECK(gap != 0);

      auto allocs = alloc_total_allocs;
      const int* dp = vec.data();
      for(size_t k = 0;  k != gap;  ++ k) {
        vec.insert(0, static_cast<int>(k));
        ASTERIA_TEST_CHECK(vec.data() == dp - 1);
        dp = vec.data();
      }
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.insert(0, 0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
    }

    {
      // The same applies to ranges.
      test_vector vec({ 1, 2, 3, 4 }, test_alloc(11));
      static constexpr int range[] = { 5, 6 };
      auto cap = vec.capacity();
      auto tail = vec.capacity() - vec.size();

      vec.insert(0, range, range + 2);
      ASTERIA_TEST_CHECK((vec.capacity() - vec.size()) >= tail);
      auto gap = (size_t(2) | (cap / 2)) - 2;
      ASTERIA_TEST_CHECK(gap != 0);

      auto allocs = alloc_total_allocs;
      const int* dp = vec.data();
      for(size_t k = 0;  k != gap;  ++ k) {
        vec.insert(0, static_cast<int>(k));
        ASTERIA_TEST_CHECK(vec.data() == dp - 1);
        dp = vec.data();
      }
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      vec.insert(0, 0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
    }

    {
      // `reserve()` shall not reallocate if the requested capacity does not
      // exceed the current one, even if the latter is not a whole number of
      // storage blocks owing to the gap before the first element.
      test_vector vec({ 1, 2, 3, 4, 5 }, test_alloc(12));
      vec.pop_front_n(2);
      static constexpr int expected[] = { 3, 4, 5 };
      check_contents(vec, expected, 3);

      auto cap = vec.capacity();
      const int* p0 = vec.data();
      auto allocs = alloc_total_allocs;

      vec.reserve(cap);
      ASTERIA_TEST_CHECK(vec.capacity() == cap);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
      check_contents(vec, expected, 3);

      vec.reserve(cap + 1);
      ASTERIA_TEST_CHECK(vec.capacity() >= cap + 1);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
      check_contents(vec, expected, 3);

      // `shrink_to_fit()` shall not reallocate if the capacity of the new
      // allocation would not be smaller.
      auto cap2 = vec.capacity();
      const int* p1 = vec.data();
      auto allocs2 = alloc_total_allocs;
      vec.shrink_to_fit();
      ASTERIA_TEST_CHECK(vec.capacity() == cap2);
      ASTERIA_TEST_CHECK(vec.data() == p1);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs2);
      check_contents(vec, expected, 3);
    }

    {
      // `shrink_to_fit()` and `reserve(0)` shall reclaim the space left behind
      // after elements are popped from the front, even if `capacity()` has
      // become tight already.
      test_vector vec({ 7 }, test_alloc(13));
      vec.reserve(100);
      auto cap = vec.capacity();
      ASTERIA_TEST_CHECK(cap > 100);

      // Fill the entire allocation, then pop all but the last element from the
      // front, leaving a large gap before it.
      vec.insert_n(vec.end(), cap - 1, 7);
      vec.pop_front_n(cap - 1);
      static constexpr int expected[] = { 7 };
      check_contents(vec, expected, 1);
      ASTERIA_TEST_CHECK(vec.capacity() == 1);

      auto allocs = alloc_total_allocs;
      vec.reserve(0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
      ASTERIA_TEST_CHECK(vec.capacity() == 1);
      check_contents(vec, expected, 1);
    }

    check_no_leaks();
  }

static void
test_modifiers()
  {
    alloc_state::reset();

    {
      test_vector vec(test_alloc(1));
      vec.append_n(size_t(3));
      static constexpr int expected[] = { 0, 0, 0 };
      check_contents(vec, expected, 3);

      vec.append_n(size_t(2), 5);
      static constexpr int expected2[] = { 0, 0, 0, 5, 5 };
      check_contents(vec, expected2, 5);

      vec.append({ 7, 8 });
      static constexpr int expected3[] = { 0, 0, 0, 5, 5, 7, 8 };
      check_contents(vec, expected3, 7);

      static constexpr int extra[] = { 9, 10 };
      vec.append(extra, extra + 2);
      static constexpr int expected4[] = { 0, 0, 0, 5, 5, 7, 8, 9, 10 };
      check_contents(vec, expected4, 9);

      vec.emplace_back(11);
      vec.push_back(12);
      int lvalue = 13;
      vec.push_back(lvalue);
      int rvalue = 14;
      vec.push_back(move(rvalue));
      static constexpr int expected5[] = { 0, 0, 0, 5, 5, 7, 8, 9, 10, 11, 12, 13, 14 };
      check_contents(vec, expected5, 13);
    }

    {
      // Appending to an empty vector with spare room at the end shall not
      // reallocate, and repeated `clear()`/`append()` cycles shall neither
      // reallocate nor grow the allocation.
      test_vector vec(test_alloc(4));
      vec.reserve(100);
      auto cap = vec.capacity();
      auto allocs = alloc_total_allocs;

      static constexpr int extra[] = { 4, 5 };
      for(int k = 0;  k != 10;  ++ k) {
        vec.append_n(size_t(1), k);
        vec.clear();
        vec.append({ k });
        vec.clear();
        vec.append(extra, extra + 1);
        vec.clear();
      }
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.capacity() == cap);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
    }

    {
      // No-op operations shall not detach shared storage.
      test_vector base({ 1, 2, 3 }, test_alloc(5));
      test_vector copy(base);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);

      static constexpr int extra[] = { 4 };
      initializer_list<int> blank = { };
      auto allocs = alloc_total_allocs;
      const int* p0 = copy.data();

      copy.append_n(size_t(0));
      copy.append_n(size_t(0), 9);
      copy.append(blank);
      copy.append(extra, extra);
      copy.insert_n(test_vector::size_type(0), size_t(0), 9);
      copy.insert(test_vector::size_type(0), blank);
      copy.insert(test_vector::size_type(0), extra, extra);
      copy.pop_front_n(0);
      copy.pop_back_n(0);
      copy.erase(0, 0);
      copy.erase(copy.size(), 0);
      copy.resize(copy.size());
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      ASTERIA_TEST_CHECK(copy.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
      static constexpr int expected[] = { 1, 2, 3 };
      check_contents(copy, expected, 3);
      check_contents(base, expected, 3);
    }

    {
      // Empty iterator-based insertions shall not touch unique storage.
      test_vector vec({ 1, 2, 3 }, test_alloc(6));
      static constexpr int extra[] = { 4 };
      initializer_list<int> blank = { };
      auto allocs = alloc_total_allocs;
      const int* p0 = vec.data();

      auto it = vec.insert(vec.begin() + 1, input_iterator<int>(extra),
                                                 input_iterator<int>(extra));
      ASTERIA_TEST_CHECK(it == vec.begin() + 1);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      it = vec.insert(vec.begin() + 2, blank);
      ASTERIA_TEST_CHECK(it == vec.begin() + 2);
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      it = vec.insert_n(vec.begin(), size_t(0), 9);
      ASTERIA_TEST_CHECK(it == vec.begin());
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      it = vec.insert(vec.end(), input_iterator<int>(extra),
                                    input_iterator<int>(extra));
      ASTERIA_TEST_CHECK(it == vec.end());
      ASTERIA_TEST_CHECK(vec.data() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      static constexpr int expected2[] = { 1, 2, 3 };
      check_contents(vec, expected2, 3);
    }

    {
      test_vector vec({ 1, 2, 3, 4 }, test_alloc(2));

      vec.insert(2, 9);
      static constexpr int expected[] = { 1, 2, 9, 3, 4 };
      check_contents(vec, expected, 5);

      int lvalue = 8;
      vec.insert(1, lvalue);
      static constexpr int expected2[] = { 1, 8, 2, 9, 3, 4 };
      check_contents(vec, expected2, 6);

      vec.insert(0, 7);
      static constexpr int expected3[] = { 7, 1, 8, 2, 9, 3, 4 };
      check_contents(vec, expected3, 7);

      vec.insert_n(2, size_t(2), 6);
      static constexpr int expected4[] = { 7, 1, 6, 6, 8, 2, 9, 3, 4 };
      check_contents(vec, expected4, 9);

      vec.insert(1, { 4, 5 });
      static constexpr int expected5[] = { 7, 4, 5, 1, 6, 6, 8, 2, 9, 3, 4 };
      check_contents(vec, expected5, 11);

      static constexpr int range[] = { 1, 1 };
      vec.insert(0, range, range + 2);
      static constexpr int expected6[] = { 1, 1, 7, 4, 5, 1, 6, 6, 8, 2, 9, 3, 4 };
      check_contents(vec, expected6, 13);

      // Iterator-based insertions.
      static constexpr int base_values[] = { 1, 2, 3 };
      vec.assign(base_values, base_values + 3);
      auto it = vec.insert(vec.begin() + 1, 9);
      static constexpr int expected7[] = { 1, 9, 2, 3 };
      check_contents(vec, expected7, 4);
      ASTERIA_TEST_CHECK(*it == 9);

      int value = 8;
      it = vec.insert(vec.begin() + 2, value);
      static constexpr int expected8[] = { 1, 9, 8, 2, 3 };
      check_contents(vec, expected8, 5);
      ASTERIA_TEST_CHECK(*it == 8);

      it = vec.insert(vec.begin(), move(value));
      static constexpr int expected9[] = { 8, 1, 9, 8, 2, 3 };
      check_contents(vec, expected9, 6);
      ASTERIA_TEST_CHECK(*it == 8);

      it = vec.insert_n(vec.begin() + 1, size_t(2), 6);
      static constexpr int expected10[] = { 8, 6, 6, 1, 9, 8, 2, 3 };
      check_contents(vec, expected10, 8);
      ASTERIA_TEST_CHECK(*it == 6);

      it = vec.insert(vec.end(), { 4, 5 });
      static constexpr int expected11[] = { 8, 6, 6, 1, 9, 8, 2, 3, 4, 5 };
      check_contents(vec, expected11, 10);
      ASTERIA_TEST_CHECK(*it == 4);

      it = vec.insert(vec.begin(), range, range + 2);
      static constexpr int expected12[] = { 1, 1, 8, 6, 6, 1, 9, 8, 2, 3, 4, 5 };
      check_contents(vec, expected12, 12);
      ASTERIA_TEST_CHECK(*it == 1);

      // `erase`.
      vec.erase(1, 2);
      static constexpr int expected13[] = { 1, 6, 6, 1, 9, 8, 2, 3, 4, 5 };
      check_contents(vec, expected13, 10);

      it = vec.erase(vec.begin() + 1);
      static constexpr int expected14[] = { 1, 6, 1, 9, 8, 2, 3, 4, 5 };
      check_contents(vec, expected14, 9);
      ASTERIA_TEST_CHECK(*it == 6);

      it = vec.erase(vec.begin() + 1, vec.begin() + 3);
      static constexpr int expected15[] = { 1, 9, 8, 2, 3, 4, 5 };
      check_contents(vec, expected15, 7);
      ASTERIA_TEST_CHECK(*it == 9);

      vec.erase(vec.size());
      check_contents(vec, expected15, 7);

      vec.pop_back_n(2);
      static constexpr int expected16[] = { 1, 9, 8, 2, 3 };
      check_contents(vec, expected16, 5);

      vec.pop_back();
      static constexpr int expected17[] = { 1, 9, 8, 2 };
      check_contents(vec, expected17, 4);

      // `subvec`.
      test_vector sub = vec.subvec(1, 2);
      static constexpr int expected18[] = { 9, 8 };
      check_contents(sub, expected18, 2);

      test_vector sub2 = vec.subvec(2);
      static constexpr int expected19[] = { 8, 2 };
      check_contents(sub2, expected19, 2);

      test_vector sub3 = vec.subvec(vec.size());
      ASTERIA_TEST_CHECK(sub3.empty());

      test_vector rest({ 1, 2, 3, 4 }, test_alloc(3));
      rest.erase(1);
      static constexpr int expected_rest[] = { 1 };
      check_contents(rest, expected_rest, 1);

      test_vector empty;
      empty.erase(0);
      empty.pop_front_n(0);
      empty.pop_back_n(0);
      ASTERIA_TEST_CHECK(empty.empty());

      ASTERIA_TEST_CHECK_CATCH(vec.at(vec.size()));
      ASTERIA_TEST_CHECK_CATCH(vec.subvec(vec.size() + 1));
      ASTERIA_TEST_CHECK_CATCH(vec.erase(vec.size() + 1, 1));
    }

    check_no_leaks();
  }

static void
test_input_iterator_insert()
  {
    alloc_state::reset();

    {
      static constexpr int src[] = { 10, 20, 30 };

      test_vector vec({ 1, 2, 3, 4 }, test_alloc(1));
      vec.insert(2, input_iterator<int>(src), input_iterator<int>(src + 3));
      static constexpr int expected[] = { 1, 2, 10, 20, 30, 3, 4 };
      check_contents(vec, expected, 7);
      ASTERIA_TEST_CHECK(vec.unique());

      // Insert at the end.
      vec.insert(vec.size(), input_iterator<int>(src), input_iterator<int>(src + 2));
      static constexpr int expected2[] = { 1, 2, 10, 20, 30, 3, 4, 10, 20 };
      check_contents(vec, expected2, 9);

      // Iterator-based insertion returns an iterator to the first inserted element.
      test_vector vec2({ 1, 2 }, test_alloc(1));
      auto it = vec2.insert(vec2.begin() + 1,
                            input_iterator<int>(src), input_iterator<int>(src + 3));
      static constexpr int expected3[] = { 1, 10, 20, 30, 2 };
      check_contents(vec2, expected3, 5);
      ASTERIA_TEST_CHECK(*it == 10);
      ASTERIA_TEST_CHECK(it - vec2.begin() == 1);
    }

    {
      // Empty input range.
      static constexpr int src[] = { 1, 2, 3 };
      test_vector vec({ 1, 2 }, test_alloc(2));
      vec.insert(1, input_iterator<int>(src), input_iterator<int>(src));
      static constexpr int expected[] = { 1, 2 };
      check_contents(vec, expected, 2);
      auto it = vec.insert(vec.begin(), input_iterator<int>(src), input_iterator<int>(src));
      check_contents(vec, expected, 2);
      ASTERIA_TEST_CHECK(it == vec.begin());
    }

    {
      // A large range exercises repeated growth in the unknown-length path.
      int large[large_size];
      for(int k = 0;  k != static_cast<int>(large_size);  ++ k)
        large[k] = k;

      test_vector vec({ 100, 200 }, test_alloc(3));
      auto it = vec.insert(vec.begin() + 1,
                           input_iterator<int>(large),
                           input_iterator<int>(large + large_size));
      ASTERIA_TEST_CHECK(vec.size() == large_size + 2);
      ASTERIA_TEST_CHECK(vec[0] == 100);
      ASTERIA_TEST_CHECK(vec[1] == 0);
      ASTERIA_TEST_CHECK(vec[large_size] == static_cast<int>(large_size) - 1);
      ASTERIA_TEST_CHECK(vec[large_size + 1] == 200);
      ASTERIA_TEST_CHECK(*it == 0);
      ASTERIA_TEST_CHECK(it - vec.begin() == 1);
    }

    {
      // An exception thrown by the input iterator leaves the vector valid.
      static constexpr int src[] = { 10, 20, 30 };
      test_vector vec({ 1, 2, 3 }, test_alloc(5));
      static constexpr int expected[] = { 1, 2, 3 };
      auto live_before = alloc_live_allocs;
      auto objects_before = alloc_live_objects;
      bool thrown = false;
      try {
        vec.insert(1, throwing_input_iterator<int>(src, src + 1),
                      throwing_input_iterator<int>(src + 3));
      }
      catch(::std::runtime_error&) {
        thrown = true;
      }
      ASTERIA_TEST_CHECK(thrown);
      check_contents(vec, expected, 3);
      ASTERIA_TEST_CHECK(alloc_live_allocs == live_before);
      ASTERIA_TEST_CHECK(alloc_live_objects == objects_before);

      thrown = false;
      try {
        vec.insert(vec.begin() + 1, throwing_input_iterator<int>(src, src + 1),
                                      throwing_input_iterator<int>(src + 3));
      }
      catch(::std::runtime_error&) {
        thrown = true;
      }
      ASTERIA_TEST_CHECK(thrown);
      check_contents(vec, expected, 3);
      ASTERIA_TEST_CHECK(alloc_live_allocs == live_before);
      ASTERIA_TEST_CHECK(alloc_live_objects == objects_before);

      // The vector remains usable afterwards.
      vec.insert(1, input_iterator<int>(src), input_iterator<int>(src + 3));
      static constexpr int expected2[] = { 1, 10, 20, 30, 2, 3 };
      check_contents(vec, expected2, 6);
    }

    {
      // Allocation failure during input-iterator insertion leaves the vector valid.
      int large[large_size];
      for(int k = 0;  k != static_cast<int>(large_size);  ++ k)
        large[k] = 7;
      for(size_t n = 0;  n != 16;  ++ n) {
        test_vector vec({ 1, 2, 3 }, test_alloc(4));
        alloc_state::fail_after(n);
        try {
          vec.insert(1, input_iterator<int>(large),
                        input_iterator<int>(large + large_size));
          alloc_state::dont_fail();
          ASTERIA_TEST_CHECK(vec.size() == large_size + 3);
        }
        catch(::std::bad_alloc&) {
          alloc_state::dont_fail();
          static constexpr int expected[] = { 1, 2, 3 };
          check_contents(vec, expected, 3);
        }
        alloc_state::dont_fail();
      }
    }

    {
      // Small element types have lots of slack in every storage block. Growth
      // in the unknown-length path shall account for the elements inserted so
      // far instead of assuming that the block is tightly packed.
      using char_vector = cow_vector<char, test_allocator<char>>;
      static char large_char[large_size];
      for(size_t k = 0;  k != large_size;  ++ k)
        large_char[k] = static_cast<char>(k % 251);

      {
        // Insert at the beginning, using size-based insertion.
        char_vector vec;
        vec.insert(0, input_iterator<char>(large_char),
                      input_iterator<char>(large_char + large_size));
        ASTERIA_TEST_CHECK(vec.size() == large_size);
        ASTERIA_TEST_CHECK(::std::memcmp(vec.data(), large_char, large_size) == 0);
      }

      {
        // Insert in the middle, using iterator-based insertion.
        static constexpr char base[] = { 'a', 'b', 'c' };
        char_vector vec(base, base + sizeof(base), test_allocator<char>(1));
        auto it = vec.insert(vec.begin() + 1,
                             input_iterator<char>(large_char),
                             input_iterator<char>(large_char + large_size));
        ASTERIA_TEST_CHECK(vec.size() == large_size + sizeof(base));
        ASTERIA_TEST_CHECK(vec.front() == 'a');
        ASTERIA_TEST_CHECK(vec.back() == 'c');
        ASTERIA_TEST_CHECK(::std::memcmp(vec.data() + 1, large_char,
                                         large_size) == 0);
        ASTERIA_TEST_CHECK(*it == large_char[0]);
        ASTERIA_TEST_CHECK(it - vec.begin() == 1);
      }

      {
        // Insert at the end.
        char_vector vec;
        vec.insert(0, input_iterator<char>(large_char),
                      input_iterator<char>(large_char + 2));
        vec.insert(vec.end(), input_iterator<char>(large_char),
                               input_iterator<char>(large_char + large_size));
        ASTERIA_TEST_CHECK(vec.size() == large_size + 2);
        ASTERIA_TEST_CHECK(vec[0] == large_char[0]);
        ASTERIA_TEST_CHECK(vec[1] == large_char[1]);
        ASTERIA_TEST_CHECK(vec[2] == large_char[0]);
        ASTERIA_TEST_CHECK(vec[large_size + 1] == large_char[large_size - 1]);
      }
    }

    check_no_leaks();
  }

static void
test_input_iterator_self_insert()
  {
    alloc_state::reset();

    {
      // Inserting a vector into itself grows the temporary buffer while it
      // still refers to the original storage.
      ::std::vector<int> src;
      for(int k = 0;  k != static_cast<int>(large_size);  ++ k)
        src.push_back(k);

      ::std::vector<int> expected = src;
      expected.insert(expected.begin() + 10, src.begin(), src.end());

      test_vector vec(src.begin(), src.end(), test_alloc(1));
      const int* base = vec.data();
      const size_t len = vec.size();
      vec.insert(10, input_iterator<int>(base), input_iterator<int>(base + len));
      ASTERIA_TEST_CHECK(vec.size() == expected.size());
      ASTERIA_TEST_CHECK(::std::memcmp(vec.data(), expected.data(),
                                       sizeof(int) * expected.size()) == 0);
    }

    {
      ::std::vector<int> text;
      for(int k = 0;  k != static_cast<int>(large_size);  ++ k)
        text.push_back(k * 2 + 1);

      ::std::vector<int> piece(text.begin() + 2, text.end() - 3);
      ::std::vector<int> expected = text;
      expected.insert(expected.begin() + 3, piece.begin(), piece.end());

      test_vector vec(text.begin(), text.end(), test_alloc(2));
      const int* base = vec.data();
      auto it = vec.insert(vec.begin() + 3,
                           input_iterator<int>(base + 2),
                           input_iterator<int>(base + (text.size() - 3)));
      ASTERIA_TEST_CHECK(vec.size() == expected.size());
      ASTERIA_TEST_CHECK(::std::memcmp(vec.data(), expected.data(),
                                       sizeof(int) * expected.size()) == 0);
      ASTERIA_TEST_CHECK(*it == piece[0]);
      ASTERIA_TEST_CHECK(it - vec.begin() == 3);
    }

    check_no_leaks();
  }

static void
test_exception_safety()
  {
    alloc_state::reset();

    // Allocation failure during `push_back`/`append`.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_vector vec({ 1, 2, 3 }, test_alloc(1));
      alloc_state::fail_after(n);
      try {
        for(int k = 0;  k != 100;  ++ k)
          vec.push_back(k);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(vec.size() == 103);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(vec.size() >= 3);
      }
      alloc_state::dont_fail();
    }

    // Allocation failure during `reserve`.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_vector vec({ 1, 2, 3 }, test_alloc(2));
      alloc_state::fail_after(n);
      try {
        vec.reserve(1000);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(vec.capacity() >= 1000);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      static constexpr int expected[] = { 1, 2, 3 };
      check_contents(vec, expected, 3);
    }

    // Allocation failure during copy-on-write detach.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_vector vec({ 1, 2, 3 }, test_alloc(3));
      test_vector copy(vec);
      alloc_state::fail_after(n);
      try {
        copy.mut(0) = 9;
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(copy.at(0) == 9);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        static constexpr int expected[] = { 1, 2, 3 };
        check_contents(vec, expected, 3);
        check_contents(copy, expected, 3);
      }
      alloc_state::dont_fail();
      ASTERIA_TEST_CHECK(vec.use_count() == 1 || vec.use_count() == 2);
    }

    // Allocation failure during `subvec`.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_vector vec({ 1, 2, 3 }, test_alloc(4));
      alloc_state::fail_after(n);
      try {
        test_vector sub = vec.subvec(1, 2);
        alloc_state::dont_fail();
        static constexpr int expected[] = { 2, 3 };
        check_contents(sub, expected, 2);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      static constexpr int expected2[] = { 1, 2, 3 };
      check_contents(vec, expected2, 3);
    }

    check_no_leaks();

    // Element copy/move constructors throwing during copy-on-write detach.
    for(size_t n = 0;  n != 5;  ++ n) {
      cow_vector<test_value, test_allocator<test_value>> vec{ test_value(1), test_value(2), test_value(3) };
      cow_vector<test_value, test_allocator<test_value>> copy(vec);
      ASTERIA_TEST_CHECK(vec.use_count() == 2);

      tv_fail_after(n);
      try {
        copy.mut(0).value = 99;
        tv_dont_throw();
        ASTERIA_TEST_CHECK(copy.at(0).value == 99);
      }
      catch(::std::exception&) {
        tv_dont_throw();
        ASTERIA_TEST_CHECK(vec.size() == 3);
        ASTERIA_TEST_CHECK(copy.size() == 3);
        ASTERIA_TEST_CHECK(vec.at(0).value == 1);
        ASTERIA_TEST_CHECK(copy.at(0).value == 1);
      }
      tv_dont_throw();
    }

    ASTERIA_TEST_CHECK(tv_live == 0);
    ASTERIA_TEST_CHECK(tv_constructed == tv_destroyed);
    check_no_leaks();

    // Element move constructor throwing when reallocating unique storage.
    for(size_t n = 0;  n != 5;  ++ n) {
      cow_vector<test_value, test_allocator<test_value>> vec;
      vec.reserve(2);
      vec.emplace_back(1);
      vec.emplace_back(2);
      ASTERIA_TEST_CHECK(vec.unique());

      tv_fail_after(n);
      try {
        vec.emplace_back(3);
        tv_dont_throw();
        ASTERIA_TEST_CHECK(vec.size() == 3);
      }
      catch(::std::exception&) {
        tv_dont_throw();
        ASTERIA_TEST_CHECK(vec.size() == 2);
        ASTERIA_TEST_CHECK(vec.at(0).value == 1);
        ASTERIA_TEST_CHECK(vec.at(1).value == 2);
      }
      tv_dont_throw();
      ASTERIA_TEST_CHECK(vec.size() >= 2);
    }

    ASTERIA_TEST_CHECK(tv_live == 0);
    ASTERIA_TEST_CHECK(tv_constructed == tv_destroyed);
    check_no_leaks();
  }

static void
test_non_copyable()
  {
    alloc_state::reset();

    {
      // Reallocating a shared vector of non-copyable elements shall not throw
      // if there is no element to copy.
      using value_vector = cow_vector<move_only_value, test_allocator<move_only_value>>;
      value_vector vec;
      vec.emplace_back(42);
      ASTERIA_TEST_CHECK(vec.size() == 1);
      ASTERIA_TEST_CHECK(vec.at(0).value == 42);

      // Empty the vector while keeping its storage.
      vec.pop_back();
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.unique());
      auto cap = vec.capacity();
      ASTERIA_TEST_CHECK(cap != 0);

      // Detaching a shared empty storage shall not throw.
      value_vector copy(vec);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      copy.mut_data();
      ASTERIA_TEST_CHECK(copy.unique());
      ASTERIA_TEST_CHECK(copy.empty());
      ASTERIA_TEST_CHECK(copy.capacity() == cap);
      ASTERIA_TEST_CHECK(vec.unique());

      // Reallocating a shared empty storage shall not throw, either.
      value_vector copy2(vec);
      ASTERIA_TEST_CHECK(copy2.use_count() == 2);
      copy2.reserve(cap + 1);
      ASTERIA_TEST_CHECK(copy2.unique());
      ASTERIA_TEST_CHECK(copy2.empty());
      ASTERIA_TEST_CHECK(copy2.capacity() >= cap + 1);
      ASTERIA_TEST_CHECK(vec.unique());

      // Copying is still rejected if there are elements to copy.
      value_vector vec2;
      vec2.emplace_back(1);
      ASTERIA_TEST_CHECK(vec2.size() == 1);
      value_vector shared(vec2);
      ASTERIA_TEST_CHECK(shared.use_count() == 2);
      ASTERIA_TEST_CHECK_CATCH(shared.reserve(shared.capacity() + 1));
      ASTERIA_TEST_CHECK(shared.use_count() == 2);
      ASTERIA_TEST_CHECK(shared.size() == 1);
      ASTERIA_TEST_CHECK(shared.at(0).value == 1);
      ASTERIA_TEST_CHECK(vec2.size() == 1);
      ASTERIA_TEST_CHECK(vec2.at(0).value == 1);
    }

    {
      // Reallocating an empty vector of non-movable elements shall not throw
      // either.
      using fixed_vector = cow_vector<non_movable_value,
                           test_allocator<non_movable_value>>;
      non_movable_value sample(7);
      fixed_vector vec;
      vec.emplace_back(sample);
      ASTERIA_TEST_CHECK(vec.size() == 1);
      ASTERIA_TEST_CHECK(vec.at(0).value == 7);

      // Empty the vector while keeping its storage.
      vec.clear();
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.unique());
      auto cap = vec.capacity();
      ASTERIA_TEST_CHECK(cap != 0);

      vec.reserve(cap + 1);
      ASTERIA_TEST_CHECK(vec.empty());
      ASTERIA_TEST_CHECK(vec.capacity() >= cap + 1);

      // Moving is still rejected if there are elements to move.
      vec.emplace_back(sample);
      ASTERIA_TEST_CHECK(vec.size() == 1);
      ASTERIA_TEST_CHECK_CATCH(vec.reserve(vec.capacity() + 1));
      ASTERIA_TEST_CHECK(vec.size() == 1);
      ASTERIA_TEST_CHECK(vec.at(0).value == 7);
    }

    check_no_leaks();
  }

}  // namespace

int
main()
  {
    test_construction();
    test_iterators_and_access();
    test_capacity();
    test_front_gap();
    test_modifiers();
    test_input_iterator_insert();
    test_input_iterator_self_insert();
    test_exception_safety();
    test_non_copyable();
  }
