// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "cow_allocator.hpp"
#include "input_iterator.hpp"
#include "../asteria/rocket/cow_hashmap.hpp"
#include <stdexcept>
using namespace ::asteria;
using namespace ::cow_test;

namespace {

struct test_hash
  {
    constexpr size_t
    operator()(int key) const noexcept
      {
        uint32_t u = static_cast<uint32_t>(key);
        return static_cast<size_t>(u * 2654435761U);
      }
  };

struct constant_hash
  {
    constexpr size_t
    operator()(int /*key*/) const noexcept
      {
        return 0;
      }
  };

using test_map = cow_hashmap<int, int, test_hash, equal,
                             test_allocator<pair<const int, int>>>;
using test_alloc = test_allocator<pair<const int, int>>;

constexpr int large_size = 10000;

using colliding_map = cow_hashmap<int, int, constant_hash, equal,
                                  test_allocator<pair<const int, int>>>;

// Counters for `tracked_value` objects.
size_t hm_live = 0;
size_t hm_constructed = 0;
size_t hm_destroyed = 0;
size_t hm_throw_remaining = static_cast<size_t>(-1);

static void
hm_maybe_throw()
  {
    if(hm_throw_remaining == 0) {
      hm_throw_remaining = static_cast<size_t>(-1);
      throw ::std::runtime_error("tracked_value: injected failure");
    }
    if(hm_throw_remaining != static_cast<size_t>(-1))
      hm_throw_remaining -= 1;
  }

static void
hm_dont_throw() noexcept
  {
    hm_throw_remaining = static_cast<size_t>(-1);
  }

static void
hm_fail_after(size_t n) noexcept
  {
    hm_throw_remaining = n;
  }

struct tracked_value
  {
    int value = 0;

    tracked_value()
      {
        hm_maybe_throw();
        hm_live += 1;
        hm_constructed += 1;
      }

    explicit tracked_value(int v)
      :
        value(v)
      {
        hm_maybe_throw();
        hm_live += 1;
        hm_constructed += 1;
      }

    tracked_value(const tracked_value& other)
      :
        value(other.value)
      {
        hm_maybe_throw();
        hm_live += 1;
        hm_constructed += 1;
      }

    tracked_value(tracked_value&& other)
      :
        value(other.value)
      {
        hm_maybe_throw();
        hm_live += 1;
        hm_constructed += 1;
      }

    tracked_value&
    operator=(const tracked_value& other) noexcept
      {
        this->value = other.value;
        return *this;
      }

    tracked_value&
    operator=(tracked_value&& other) noexcept
      {
        this->value = other.value;
        return *this;
      }

    ~tracked_value()
      {
        hm_live -= 1;
        hm_destroyed += 1;
      }
  };

using tracked_map = cow_hashmap<int, tracked_value, test_hash, equal,
                                test_allocator<pair<const int, tracked_value>>>;

// A mapped type that is movable but not copyable.
struct move_only_mapped
  {
    int value = 0;

    move_only_mapped() = default;

    explicit move_only_mapped(int v)
      :
        value(v)
      {
      }

    move_only_mapped(const move_only_mapped&) = delete;
    move_only_mapped& operator=(const move_only_mapped&) = delete;

    move_only_mapped(move_only_mapped&& other) noexcept
      :
        value(other.value)
      {
        other.value = -1;
      }

    move_only_mapped&
    operator=(move_only_mapped&& other) noexcept
      {
        this->value = other.value;
        other.value = -1;
        return *this;
      }
  };

using move_only_map = cow_hashmap<int, move_only_mapped, test_hash, equal,
                                 test_allocator<pair<const int, move_only_mapped>>>;

static void
check_no_leaks()
  {
    ASTERIA_TEST_CHECK(alloc_live_allocs == 0);
    ASTERIA_TEST_CHECK(alloc_total_allocs == alloc_total_deallocs);
    ASTERIA_TEST_CHECK(alloc_live_objects == 0);
    ASTERIA_TEST_CHECK(alloc_total_constructs == alloc_total_destroys);
    ASTERIA_TEST_CHECK(hm_live == 0);
    ASTERIA_TEST_CHECK(hm_constructed == hm_destroyed);
  }

template<typename mapT>
static void
check_entries(const mapT& map, const int* keys, const int* values, size_t n)
  {
    ASTERIA_TEST_CHECK(map.size() == n);
    ASTERIA_TEST_CHECK(map.ssize() == static_cast<typename mapT::difference_type>(n));
    ASTERIA_TEST_CHECK(map.empty() == (n == 0));

    bool ok = true;
    for(size_t i = 0;  i != n;  ++ i) {
      auto it = map.find(keys[i]);
      ok = ok && (it != map.end());
      ok = ok && (it->first == keys[i]);
      ok = ok && (it->second == values[i]);
      ok = ok && map.count(keys[i]);
    }
    ASTERIA_TEST_CHECK(ok);

    size_t count = 0;
    bool iter_ok = true;
    for(auto it = map.begin();  it != map.end();  ++ it) {
      iter_ok = iter_ok && (map.find(it->first) != map.end());
      iter_ok = iter_ok && (map.at(it->first) == it->second);
      count += 1;
    }
    ASTERIA_TEST_CHECK(iter_ok);
    ASTERIA_TEST_CHECK(count == n);
  }

static void
test_construction()
  {
    alloc_state::reset();

    {
      test_map map;
      ASTERIA_TEST_CHECK(map.empty());
      ASTERIA_TEST_CHECK(map.size() == 0);
      ASTERIA_TEST_CHECK(map.capacity() == 0);
      ASTERIA_TEST_CHECK(map.bucket_count() == 0);
      ASTERIA_TEST_CHECK(!map.unique());
      ASTERIA_TEST_CHECK(map.use_count() == 0);
      ASTERIA_TEST_CHECK(map.max_size() > 0);
      ASTERIA_TEST_CHECK(map.max_load_factor() == 0.5);
      ASTERIA_TEST_CHECK(map.begin() == map.end());
      ASTERIA_TEST_CHECK(map.rbegin() == map.rend());
      ASTERIA_TEST_CHECK(map.find(1) == map.end());
      ASTERIA_TEST_CHECK(!map.count(1));
      ASTERIA_TEST_CHECK(!map.erase(1));
      ASTERIA_TEST_CHECK(map.ptr(1) == nullptr);
    }

    {
      test_map map(test_alloc(7));
      ASTERIA_TEST_CHECK(map.get_allocator().id() == 7);
      const test_map& cmap = map;
      ASTERIA_TEST_CHECK(cmap.get_allocator().id() == 7);
      ASTERIA_TEST_CHECK(cmap.hash_function()(42) == test_hash()(42));
      ASTERIA_TEST_CHECK(map.hash_function()(42) == test_hash()(42));
      ASTERIA_TEST_CHECK(cmap.key_eq()(5, 5));
      ASTERIA_TEST_CHECK(cmap.key_eq()(5, 6) == false);
      ASTERIA_TEST_CHECK(map.key_eq()(5, 5));

      test_map map2(test_alloc(8), test_hash(), equal());
      ASTERIA_TEST_CHECK(map2.get_allocator().id() == 8);
    }

    {
      test_map map(size_t(8), test_hash(), equal(), test_alloc(9));
      ASTERIA_TEST_CHECK(map.get_allocator().id() == 9);
      ASTERIA_TEST_CHECK(map.capacity() >= 8);
      ASTERIA_TEST_CHECK(map.empty());

      test_map map2(size_t(6), test_hash(), test_alloc(10));
      ASTERIA_TEST_CHECK(map2.get_allocator().id() == 10);
      ASTERIA_TEST_CHECK(map2.capacity() >= 6);

      test_map map3(size_t(4), test_alloc(11));
      ASTERIA_TEST_CHECK(map3.get_allocator().id() == 11);
      ASTERIA_TEST_CHECK(map3.capacity() >= 4);

      static const test_map::value_type init[] = { { 1, 10 }, { 2, 20 }, { 3, 30 } };
      test_map map4(init, init + 3, size_t(8), test_hash(), equal(), test_alloc(12));
      ASTERIA_TEST_CHECK(map4.get_allocator().id() == 12);
      static constexpr int keys[] = { 1, 2, 3 };
      static constexpr int vals[] = { 10, 20, 30 };
      check_entries(map4, keys, vals, 3);

      test_map map5(init, init + 3, size_t(4), test_alloc(13));
      ASTERIA_TEST_CHECK(map5.get_allocator().id() == 13);
      check_entries(map5, keys, vals, 3);

      test_map map5b(init, init + 3);
      check_entries(map5b, keys, vals, 3);

      test_map map6({ { 4, 40 }, { 5, 50 } }, size_t(4), test_hash(), equal(), test_alloc(14));
      ASTERIA_TEST_CHECK(map6.get_allocator().id() == 14);
      static constexpr int keys2[] = { 4, 5 };
      static constexpr int vals2[] = { 40, 50 };
      check_entries(map6, keys2, vals2, 2);
    }

    {
      static constexpr int keys[] = { 1, 2, 3 };
      static constexpr int vals[] = { 10, 20, 30 };
      test_map base({ { 1, 10 }, { 2, 20 }, { 3, 30 } }, size_t(8), test_hash(), equal(), test_alloc(15));

      test_map copy(base);
      ASTERIA_TEST_CHECK(copy.get_allocator().id() == 15);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      ASTERIA_TEST_CHECK(base.use_count() == 2);
      check_entries(copy, keys, vals, 3);

      test_map copy2(base, test_alloc(16));
      ASTERIA_TEST_CHECK(copy2.get_allocator().id() == 16);
      ASTERIA_TEST_CHECK(copy2.use_count() == 3);
      check_entries(copy2, keys, vals, 3);

      test_map moved(move(base));
      check_entries(moved, keys, vals, 3);
      ASTERIA_TEST_CHECK(base.empty());
      ASTERIA_TEST_CHECK(base.capacity() == 0);
      ASTERIA_TEST_CHECK(base.use_count() == 0);

      test_map moved2(move(moved), test_alloc(17));
      ASTERIA_TEST_CHECK(moved2.get_allocator().id() == 17);
      check_entries(moved2, keys, vals, 3);
      ASTERIA_TEST_CHECK(moved.empty());
      ASTERIA_TEST_CHECK(moved.capacity() == 0);
    }

    {
      static constexpr int keys[] = { 1, 2 };
      static constexpr int vals[] = { 10, 20 };
      test_map lhs({ { 9, 90 } }, size_t(4), test_hash(), equal(), test_alloc(1));
      test_map rhs({ { 1, 10 }, { 2, 20 } }, size_t(8), test_hash(), equal(), test_alloc(2));

      lhs = rhs;
      ASTERIA_TEST_CHECK(lhs.get_allocator().id() == 1);
      ASTERIA_TEST_CHECK(lhs.use_count() == 2);
      check_entries(lhs, keys, vals, 2);

      test_map other({ { 3, 30 }, { 4, 40 } }, size_t(8), test_hash(), equal(), test_alloc(3));
      test_map target({ { 5, 50 } }, size_t(4), test_hash(), equal(), test_alloc(4));
      target = move(other);
      ASTERIA_TEST_CHECK(target.get_allocator().id() == 4);
      static constexpr int keys2[] = { 3, 4 };
      static constexpr int vals2[] = { 30, 40 };
      check_entries(target, keys2, vals2, 2);
      // The source obtains the previous storage of the destination.
      static constexpr int old_keys[] = { 5 };
      static constexpr int old_vals[] = { 50 };
      check_entries(other, old_keys, old_vals, 1);
      ASTERIA_TEST_CHECK(other.get_allocator().id() == 3);

      target = { { 6, 60 }, { 7, 70 } };
      static constexpr int keys3[] = { 6, 7 };
      static constexpr int vals3[] = { 60, 70 };
      check_entries(target, keys3, vals3, 2);

      target = target;
      check_entries(target, keys3, vals3, 2);

      test_map a({ { 1, 10 } }, size_t(4), test_hash(), equal(), test_alloc(5));
      test_map b({ { 2, 20 }, { 3, 30 } }, size_t(8), test_hash(), equal(), test_alloc(5));
      a.swap(b);
      static constexpr int keys_b[] = { 2, 3 };
      static constexpr int vals_b[] = { 20, 30 };
      check_entries(a, keys_b, vals_b, 2);
      static constexpr int keys_a[] = { 1 };
      static constexpr int vals_a[] = { 10 };
      check_entries(b, keys_a, vals_a, 1);
      swap(a, b);
      check_entries(a, keys_a, vals_a, 1);
      check_entries(b, keys_b, vals_b, 2);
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
      test_map map({ { 1, 10 }, { 2, 20 }, { 3, 30 } }, size_t(8), test_hash(), equal(), test_alloc(1));
      const test_map& cmap = map;

      size_t count = 0;
      int sum_keys = 0;
      int sum_vals = 0;
      for(auto it = cmap.begin();  it != cmap.end();  ++ it) {
        count += 1;
        sum_keys += it->first;
        sum_vals += it->second;
        ASTERIA_TEST_CHECK(it->second == cmap.at(it->first));
      }
      ASTERIA_TEST_CHECK(count == 3);
      ASTERIA_TEST_CHECK(sum_keys == 6);
      ASTERIA_TEST_CHECK(sum_vals == 60);

      count = 0;
      for(auto it = cmap.rbegin();  it != cmap.rend();  ++ it)
        count += 1;
      ASTERIA_TEST_CHECK(count == 3);

      // Mutable iterators.
      for(auto it = map.mut_begin();  it != map.mut_end();  ++ it)
        it->second *= 2;
      static constexpr int keys[] = { 1, 2, 3 };
      static constexpr int vals[] = { 20, 40, 60 };
      check_entries(map, keys, vals, 3);

      auto rb = map.mut_rbegin();
      auto re = map.mut_rend();
      while(rb != re) {
        rb->second += 1;
        ++ rb;
      }
      static constexpr int vals2[] = { 21, 41, 61 };
      check_entries(map, keys, vals2, 3);

      count = 0;
      for(auto it = map.move_begin();  it != map.move_end();  ++ it)
        count += 1;
      ASTERIA_TEST_CHECK(count == 3);

      ASTERIA_TEST_CHECK(map.count(1));
      ASTERIA_TEST_CHECK(!map.count(99));
      ASTERIA_TEST_CHECK(map.at(1) == 21);
      ASTERIA_TEST_CHECK(*map.ptr(2) == 41);
      ASTERIA_TEST_CHECK(map.ptr(99) == nullptr);
      ASTERIA_TEST_CHECK_CATCH(map.at(99));

      map.mut(1) = 100;
      *map.mut_ptr(2) = 200;
      ASTERIA_TEST_CHECK(map.mut_ptr(99) == nullptr);
      ASTERIA_TEST_CHECK(map.at(1) == 100);
      ASTERIA_TEST_CHECK(map.at(2) == 200);

      auto mit = map.mut_find(3);
      ASTERIA_TEST_CHECK(mit != map.mut_end());
      ASTERIA_TEST_CHECK(mit->second == 61);
      ASTERIA_TEST_CHECK(map.mut_find(99) == map.mut_end());

      ASTERIA_TEST_CHECK(map.get_or(1, -1) == 100);
      ASTERIA_TEST_CHECK(map.get_or(99, -1) == -1);

      int copied = 0;
      ASTERIA_TEST_CHECK(map.find_and_copy(copied, 1));
      ASTERIA_TEST_CHECK(copied == 100);
      ASTERIA_TEST_CHECK(!map.find_and_copy(copied, 99));

      ASTERIA_TEST_CHECK(map.find_and_assign(1, 555));
      ASTERIA_TEST_CHECK(!map.find_and_assign(99, 555));
      ASTERIA_TEST_CHECK(map.at(1) == 555);

      int moved_out = 0;
      ASTERIA_TEST_CHECK(map.find_and_erase(moved_out, 1));
      ASTERIA_TEST_CHECK(moved_out == 555);
      ASTERIA_TEST_CHECK(!map.find_and_erase(moved_out, 1));
      ASTERIA_TEST_CHECK(!map.count(1));

      ASTERIA_TEST_CHECK_CATCH(map.mut(99));
    }

    {
      // Copy-on-write detach via mutable iteration.
      test_map orig({ { 1, 10 }, { 2, 20 } }, size_t(8), test_hash(), equal(), test_alloc(2));
      test_map copy(orig);
      ASTERIA_TEST_CHECK(orig.use_count() == 2);

      copy.mut(1) = 11;
      ASTERIA_TEST_CHECK(copy.unique());
      ASTERIA_TEST_CHECK(orig.unique());
      static constexpr int keys[] = { 1, 2 };
      static constexpr int orig_vals[] = { 10, 20 };
      static constexpr int copy_vals[] = { 11, 20 };
      check_entries(orig, keys, orig_vals, 2);
      check_entries(copy, keys, copy_vals, 2);

      test_map shared({ { 3, 30 } }, size_t(4), test_hash(), equal(), test_alloc(3));
      test_map shared2(shared);
      auto it = shared2.mut_find(3);
      ASTERIA_TEST_CHECK(shared2.unique());
      ASTERIA_TEST_CHECK(shared.unique());
      ASTERIA_TEST_CHECK(it->second == 30);
      it->second = 31;
      static constexpr int key3[] = { 3 };
      static constexpr int val3[] = { 30 };
      static constexpr int val3b[] = { 31 };
      check_entries(shared, key3, val3, 1);
      check_entries(shared2, key3, val3b, 1);
    }

    check_no_leaks();
  }

static void
test_capacity_and_modifiers()
  {
    alloc_state::reset();

    {
      test_map map(test_alloc(1));
      auto r = map.try_emplace(1, 10);
      ASTERIA_TEST_CHECK(r.second);
      ASTERIA_TEST_CHECK(r.first->first == 1);
      ASTERIA_TEST_CHECK(r.first->second == 10);

      r = map.try_emplace(1, 99);
      ASTERIA_TEST_CHECK(!r.second);
      ASTERIA_TEST_CHECK(r.first->second == 10);

      auto hint_it = map.try_emplace(map.begin(), 2, 20);
      ASTERIA_TEST_CHECK(hint_it->first == 2);
      ASTERIA_TEST_CHECK(hint_it->second == 20);

      map[3] = 30;
      ASTERIA_TEST_CHECK(map.at(3) == 30);
      map.open(4) = 40;
      ASTERIA_TEST_CHECK(map.at(4) == 40);

      map.insert(pair<int, int>(5, 50));
      ASTERIA_TEST_CHECK(map.at(5) == 50);
      pair<int, int> p6(6, 60);
      map.insert(p6);
      ASTERIA_TEST_CHECK(map.at(6) == 60);
      pair<int, int> p7(7, 70);
      map.insert(map.end(), p7);
      ASTERIA_TEST_CHECK(map.at(7) == 70);
      map.insert(map.end(), pair<int, int>(8, 80));
      ASTERIA_TEST_CHECK(map.at(8) == 80);

      map.insert({ { 9, 90 }, { 10, 100 } });
      ASTERIA_TEST_CHECK(map.at(9) == 90);
      ASTERIA_TEST_CHECK(map.at(10) == 100);

      static const pair<int, int> range[] = { { 11, 110 }, { 12, 120 } };
      map.insert(range, range + 2);
      ASTERIA_TEST_CHECK(map.at(11) == 110);
      ASTERIA_TEST_CHECK(map.at(12) == 120);

      map.insert_or_assign(13, 130);
      ASTERIA_TEST_CHECK(map.at(13) == 130);
      map.insert_or_assign(13, 131);
      ASTERIA_TEST_CHECK(map.at(13) == 131);
      map.insert_or_assign(map.end(), 14, 140);
      ASTERIA_TEST_CHECK(map.at(14) == 140);
      int lval = 15;
      map.insert_or_assign(15, lval);
      ASTERIA_TEST_CHECK(map.at(15) == 15);
      int mval = 16;
      map.insert_or_assign(16, move(mval));
      ASTERIA_TEST_CHECK(map.at(16) == 16);

      ASTERIA_TEST_CHECK(map.erase(16));
      ASTERIA_TEST_CHECK(!map.erase(16));
      auto pit = map.find(15);
      ASTERIA_TEST_CHECK(pit != map.end());
      auto next = map.erase(pit);
      ASTERIA_TEST_CHECK(!map.count(15));
      ASTERIA_TEST_CHECK(next != map.end() || next == map.end());

      // Erase a range.
      test_map range_map({ { 1, 1 }, { 2, 2 }, { 3, 3 } }, size_t(8), test_hash(), equal(), test_alloc(2));
      auto first = range_map.find(1);
      auto last = range_map.find(1);
      ++ last;
      range_map.erase(first, last);
      ASTERIA_TEST_CHECK(!range_map.count(1));
      ASTERIA_TEST_CHECK(range_map.count(2));
      ASTERIA_TEST_CHECK(range_map.count(3));

      // Assign from a range.
      static const pair<int, int> assigned[] = { { 20, 200 }, { 21, 210 } };
      range_map.assign(assigned, assigned + 2);
      ASTERIA_TEST_CHECK(range_map.size() == 2);
      ASTERIA_TEST_CHECK(range_map.at(20) == 200);
      ASTERIA_TEST_CHECK(range_map.at(21) == 210);

      // Move-or.
      tracked_map moved_map;
      moved_map.try_emplace(1, 5);
      auto moved = moved_map.move_or(1, tracked_value(0));
      ASTERIA_TEST_CHECK(moved.value == 5);
      auto missing = moved_map.move_or(2, tracked_value(7));
      ASTERIA_TEST_CHECK(missing.value == 7);
    }

    {
      // Capacity and bucket management.
      test_map map({ { 1, 10 }, { 2, 20 } }, size_t(8), test_hash(), equal(), test_alloc(3));
      ASTERIA_TEST_CHECK(map.capacity() >= 2);
      ASTERIA_TEST_CHECK(map.bucket_count() >= 4);
      ASTERIA_TEST_CHECK(map.load_factor()
                         == static_cast<double>(map.size())
                            / static_cast<double>(map.bucket_count()));

      auto cap = map.capacity();
      map.reserve(100);
      ASTERIA_TEST_CHECK(map.capacity() >= 100);
      static constexpr int keys[] = { 1, 2 };
      static constexpr int vals[] = { 10, 20 };
      check_entries(map, keys, vals, 2);

      map.rehash(50);
      ASTERIA_TEST_CHECK(map.capacity() >= 50);
      check_entries(map, keys, vals, 2);

      map.shrink_to_fit();
      ASTERIA_TEST_CHECK(map.capacity() >= map.size());
      ASTERIA_TEST_CHECK(map.capacity() < 100);
      check_entries(map, keys, vals, 2);

      // Clear preserves storage when unique.
      cap = map.capacity();
      map.clear();
      ASTERIA_TEST_CHECK(map.empty());
      ASTERIA_TEST_CHECK(map.size() == 0);
      ASTERIA_TEST_CHECK(map.capacity() == cap);
      ASTERIA_TEST_CHECK(map.unique());

      // Empty map releases storage on `shrink_to_fit()`.
      map.shrink_to_fit();
      ASTERIA_TEST_CHECK(map.empty());
      ASTERIA_TEST_CHECK(map.capacity() == 0);
      ASTERIA_TEST_CHECK(map.bucket_count() == 0);

      // Clearing a shared map releases this object's storage.
      test_map base({ { 1, 10 } }, size_t(4), test_hash(), equal(), test_alloc(4));
      test_map copy(base);
      copy.clear();
      ASTERIA_TEST_CHECK(copy.empty());
      ASTERIA_TEST_CHECK(copy.capacity() == 0);
      ASTERIA_TEST_CHECK(base.unique());
      static constexpr int key1[] = { 1 };
      static constexpr int val1[] = { 10 };
      check_entries(base, key1, val1, 1);
    }

    {
      // Heavy collisions exercise linear probing and erasure relocation.
      colliding_map map;
      map.reserve(32);
      for(int k = 0;  k != 20;  ++ k)
        map.try_emplace(k, k * 10);

      ASTERIA_TEST_CHECK(map.size() == 20);
      for(int k = 0;  k != 20;  ++ k) {
        ASTERIA_TEST_CHECK(map.count(k));
        ASTERIA_TEST_CHECK(map.at(k) == k * 10);
      }

      for(int k = 0;  k != 20;  k += 2)
        ASTERIA_TEST_CHECK(map.erase(k));

      ASTERIA_TEST_CHECK(map.size() == 10);
      for(int k = 0;  k != 20;  ++ k) {
        if(k % 2 == 0)
          ASTERIA_TEST_CHECK(!map.count(k));
        else
          ASTERIA_TEST_CHECK(map.at(k) == k * 10);
      }
    }

    check_no_leaks();
  }

static void
test_input_iterator_insert()
  {
    alloc_state::reset();

    {
      static const test_map::value_type src[] = { { 1, 10 }, { 2, 20 }, { 3, 30 } };
      test_map map(test_alloc(1));
      map.try_emplace(9, 90);
      map.insert(input_iterator<test_map::value_type>(src),
                 input_iterator<test_map::value_type>(src + 3));
      static constexpr int keys[] = { 9, 1, 2, 3 };
      static constexpr int vals[] = { 90, 10, 20, 30 };
      check_entries(map, keys, vals, 4);

      // Inserting the same range again does not change the map.
      map.insert(input_iterator<test_map::value_type>(src),
                 input_iterator<test_map::value_type>(src + 3));
      check_entries(map, keys, vals, 4);
    }

    {
      // Duplicated keys within the input range keep the first occurrence.
      static const pair<int, int> src[] = { { 1, 10 }, { 1, 11 }, { 2, 20 } };
      test_map map(test_alloc(2));
      map.insert(input_iterator<pair<int, int>>(src),
                 input_iterator<pair<int, int>>(src + 3));
      static constexpr int keys[] = { 1, 2 };
      static constexpr int vals[] = { 10, 20 };
      check_entries(map, keys, vals, 2);
    }

    {
      // A large range exercises repeated rehashing in the unknown-length path.
      pair<int, int> large[large_size];
      for(int k = 0;  k != large_size;  ++ k)
        large[k] = pair<int, int>(k, k * 10);

      test_map map(test_alloc(3));
      map.insert(input_iterator<pair<int, int>>(large),
                 input_iterator<pair<int, int>>(large + large_size));
      ASTERIA_TEST_CHECK(map.size() == static_cast<size_t>(large_size));
      bool ok = true;
      for(int k = 0;  k != large_size;  ++ k)
        ok = ok && map.count(k) && (map.at(k) == k * 10);
      ASTERIA_TEST_CHECK(ok);
    }

    {
      // An exception thrown by the input iterator leaves the map valid.
      static const pair<int, int> src[] = { { 10, 100 }, { 20, 200 }, { 30, 300 } };
      test_map map({ { 1, 10 } }, size_t(4), test_hash(), equal(), test_alloc(5));
      static constexpr int keys[] = { 1 };
      static constexpr int vals[] = { 10 };
      auto live_before = alloc_live_allocs;
      auto objects_before = alloc_live_objects;
      bool thrown = false;
      try {
        map.insert(throwing_input_iterator<pair<int, int>>(src, src + 1),
                   throwing_input_iterator<pair<int, int>>(src + 3));
      }
      catch(::std::runtime_error&) {
        thrown = true;
      }
      ASTERIA_TEST_CHECK(thrown);
      check_entries(map, keys, vals, 1);
      ASTERIA_TEST_CHECK(alloc_live_allocs == live_before);
      ASTERIA_TEST_CHECK(alloc_live_objects == objects_before);

      // The map remains usable afterwards.
      map.insert(input_iterator<pair<int, int>>(src),
                 input_iterator<pair<int, int>>(src + 3));
      static constexpr int keys2[] = { 1, 10, 20, 30 };
      static constexpr int vals2[] = { 10, 100, 200, 300 };
      check_entries(map, keys2, vals2, 4);
    }

    {
      // Allocation failure during input-iterator insertion leaves the map valid.
      pair<int, int> large[large_size];
      for(int k = 0;  k != large_size;  ++ k)
        large[k] = pair<int, int>(k, k * 10);

      for(size_t n = 0;  n != 16;  ++ n) {
        test_map map({ { 9, 90 } }, size_t(4), test_hash(), equal(), test_alloc(4));
        alloc_state::fail_after(n);
        try {
          map.insert(input_iterator<pair<int, int>>(large),
                     input_iterator<pair<int, int>>(large + large_size));
          alloc_state::dont_fail();
          ASTERIA_TEST_CHECK(map.size() == static_cast<size_t>(large_size) + 1);
        }
        catch(::std::bad_alloc&) {
          alloc_state::dont_fail();
          static constexpr int keys[] = { 9 };
          static constexpr int vals[] = { 90 };
          check_entries(map, keys, vals, 1);
        }
        alloc_state::dont_fail();
      }
    }

    check_no_leaks();
  }

static void
test_input_iterator_self_insert()
  {
    alloc_state::reset();

    {
      // Inserting a map range referring to itself leaves all elements intact.
      test_map map(test_alloc(1));
      for(int k = 0;  k != large_size;  ++ k)
        map.try_emplace(k, k * 10);
      ASTERIA_TEST_CHECK(map.size() == static_cast<size_t>(large_size));

      const int* old_ptr = map.ptr(5);
      ASTERIA_TEST_CHECK(old_ptr != nullptr);
      map.insert(input_iterator_adapter<test_map::const_iterator>(map.begin()),
                 input_iterator_adapter<test_map::const_iterator>(map.end()));
      ASTERIA_TEST_CHECK(map.size() == static_cast<size_t>(large_size));
      bool ok = true;
      for(int k = 0;  k != large_size;  ++ k)
        ok = ok && map.count(k) && (map.at(k) == k * 10);
      ASTERIA_TEST_CHECK(ok);
      ASTERIA_TEST_CHECK(map.ptr(5) == old_ptr);
    }

    check_no_leaks();
  }

static void
test_exception_safety()
  {
    alloc_state::reset();

    // Allocation failure during `try_emplace` on a unique map.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_map map({ { 1, 10 } }, size_t(4), test_hash(), equal(), test_alloc(1));
      alloc_state::fail_after(n);
      try {
        auto r = map.try_emplace(2, 20);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(r.second);
        ASTERIA_TEST_CHECK(map.at(2) == 20);
        static constexpr int keys2[] = { 1, 2 };
        static constexpr int vals2[] = { 10, 20 };
        check_entries(map, keys2, vals2, 2);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(!map.count(2));
        static constexpr int keys[] = { 1 };
        static constexpr int vals[] = { 10 };
        check_entries(map, keys, vals, 1);
      }
      alloc_state::dont_fail();
    }

    // Allocation failure during `reserve`/`rehash`.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_map map({ { 1, 10 }, { 2, 20 } }, size_t(4), test_hash(), equal(), test_alloc(2));
      alloc_state::fail_after(n);
      try {
        map.reserve(1000);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(map.capacity() >= 1000);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      static constexpr int keys[] = { 1, 2 };
      static constexpr int vals[] = { 10, 20 };
      check_entries(map, keys, vals, 2);
    }

    // Allocation failure during copy-on-write rehash.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_map map({ { 1, 10 }, { 2, 20 } }, size_t(4), test_hash(), equal(), test_alloc(3));
      test_map copy(map);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      alloc_state::fail_after(n);
      try {
        copy.try_emplace(3, 30);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(copy.at(3) == 30);
        ASTERIA_TEST_CHECK(!map.count(3));
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        static constexpr int keys[] = { 1, 2 };
        static constexpr int vals[] = { 10, 20 };
        check_entries(map, keys, vals, 2);
        check_entries(copy, keys, vals, 2);
      }
      alloc_state::dont_fail();
    }

    check_no_leaks();

    // Mapped object throwing during `try_emplace`.
    for(size_t n = 0;  n != 4;  ++ n) {
      tracked_map map;
      map.try_emplace(1, tracked_value(10));
      ASTERIA_TEST_CHECK(map.size() == 1);

      hm_fail_after(n);
      try {
        auto r = map.try_emplace(2, 20);
        hm_dont_throw();
        ASTERIA_TEST_CHECK(r.second);
        ASTERIA_TEST_CHECK(map.at(2).value == 20);
      }
      catch(::std::exception&) {
        hm_dont_throw();
        ASTERIA_TEST_CHECK(map.size() == 1);
        ASTERIA_TEST_CHECK(map.at(1).value == 10);
        ASTERIA_TEST_CHECK(!map.count(2));
      }
      hm_dont_throw();
    }

    ASTERIA_TEST_CHECK(hm_live == 0);
    ASTERIA_TEST_CHECK(hm_constructed == hm_destroyed);
    check_no_leaks();

    // Mapped copy constructor throwing during copy-on-write rehash.
    for(size_t n = 0;  n != 6;  ++ n) {
      tracked_map map;
      map.try_emplace(1, 10);
      map.try_emplace(2, 20);
      map.try_emplace(3, 30);
      tracked_map copy(map);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);

      hm_fail_after(n);
      try {
        copy.try_emplace(4, 40);
        hm_dont_throw();
        ASTERIA_TEST_CHECK(copy.size() == 4);
        ASTERIA_TEST_CHECK(map.size() == 3);
      }
      catch(::std::exception&) {
        hm_dont_throw();
        ASTERIA_TEST_CHECK(map.size() == 3);
        ASTERIA_TEST_CHECK(copy.size() == 3);
        ASTERIA_TEST_CHECK(map.at(1).value == 10);
        ASTERIA_TEST_CHECK(copy.at(1).value == 10);
        ASTERIA_TEST_CHECK(!copy.count(4));
      }
      hm_dont_throw();
    }

    ASTERIA_TEST_CHECK(hm_live == 0);
    ASTERIA_TEST_CHECK(hm_constructed == hm_destroyed);
    check_no_leaks();

    // Mapped copy constructor throwing during copy-on-write detach.
    for(size_t n = 0;  n != 6;  ++ n) {
      tracked_map map;
      map.try_emplace(1, 10);
      map.try_emplace(2, 20);
      tracked_map copy(map);

      hm_fail_after(n);
      try {
        copy.mut(1).value = 99;
        hm_dont_throw();
        ASTERIA_TEST_CHECK(copy.at(1).value == 99);
      }
      catch(::std::exception&) {
        hm_dont_throw();
        ASTERIA_TEST_CHECK(map.size() == 2);
        ASTERIA_TEST_CHECK(copy.size() == 2);
        ASTERIA_TEST_CHECK(map.at(1).value == 10);
        ASTERIA_TEST_CHECK(copy.at(1).value == 10);
      }
      hm_dont_throw();
    }

    ASTERIA_TEST_CHECK(hm_live == 0);
    ASTERIA_TEST_CHECK(hm_constructed == hm_destroyed);
    check_no_leaks();

    {
      // Exceptions from element access.
      test_map map({ { 1, 10 } }, size_t(4), test_hash(), equal(), test_alloc(4));
      ASTERIA_TEST_CHECK_CATCH(map.at(99));
      ASTERIA_TEST_CHECK_CATCH(map.mut(99));
      ASTERIA_TEST_CHECK(map.ptr(99) == nullptr);
      ASTERIA_TEST_CHECK(map.mut_ptr(99) == nullptr);
    }

    check_no_leaks();
  }

static void
test_non_copyable()
  {
    alloc_state::reset();

    {
      move_only_map map;
      map.try_emplace(1, 42);
      ASTERIA_TEST_CHECK(map.size() == 1);
      ASTERIA_TEST_CHECK(map.at(1).value == 42);

      // Empty the map while keeping its storage.
      ASTERIA_TEST_CHECK(map.erase(1));
      ASTERIA_TEST_CHECK(map.empty());
      ASTERIA_TEST_CHECK(map.unique());
      auto nblk = map.bucket_count();
      ASTERIA_TEST_CHECK(nblk != 0);

      // Cloning a shared empty storage shall not throw.
      move_only_map copy(map);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      copy.mut_begin();
      ASTERIA_TEST_CHECK(copy.unique());
      ASTERIA_TEST_CHECK(copy.empty());
      ASTERIA_TEST_CHECK(copy.bucket_count() == nblk);
      ASTERIA_TEST_CHECK(map.unique());

      // Transferring a shared empty storage shall not throw, either.
      move_only_map copy2(map);
      ASTERIA_TEST_CHECK(copy2.use_count() == 2);
      copy2.try_emplace(2, 43);
      ASTERIA_TEST_CHECK(copy2.unique());
      ASTERIA_TEST_CHECK(copy2.size() == 1);
      ASTERIA_TEST_CHECK(copy2.at(2).value == 43);
      ASTERIA_TEST_CHECK(map.unique());
      ASTERIA_TEST_CHECK(map.empty());

      // Reallocating a shared empty storage shall not throw, either.
      move_only_map copy3(map);
      ASTERIA_TEST_CHECK(copy3.use_count() == 2);
      auto cap = copy3.capacity();
      copy3.reserve(cap + 1);
      ASTERIA_TEST_CHECK(copy3.unique());
      ASTERIA_TEST_CHECK(copy3.empty());
      ASTERIA_TEST_CHECK(copy3.capacity() >= cap + 1);
      ASTERIA_TEST_CHECK(map.unique());

      // Copying is still rejected if there are elements to copy.
      map.try_emplace(3, 5);
      move_only_map copy4(map);
      ASTERIA_TEST_CHECK(copy4.use_count() == 2);
      ASTERIA_TEST_CHECK_CATCH(copy4.mut_begin());
      ASTERIA_TEST_CHECK(copy4.use_count() == 2);
      ASTERIA_TEST_CHECK(map.size() == 1);
      ASTERIA_TEST_CHECK(map.at(3).value == 5);
    }

    check_no_leaks();
  }

}  // namespace

int
main()
  {
    test_construction();
    test_iterators_and_access();
    test_capacity_and_modifiers();
    test_input_iterator_insert();
    test_input_iterator_self_insert();
    test_exception_safety();
    test_non_copyable();
  }
