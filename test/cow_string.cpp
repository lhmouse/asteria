// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "cow_allocator.hpp"
#include "input_iterator.hpp"
#include "../asteria/rocket/cow_string.hpp"
#include <cstring>
#include <iterator>
#include <string>
using namespace ::asteria;
using namespace ::cow_test;

namespace {

using test_string = basic_cow_string<char, test_allocator<char>>;
using test_alloc = test_allocator<char>;

constexpr size_t large_size = 10000;

static void
check_no_leaks()
  {
    ASTERIA_TEST_CHECK(alloc_live_allocs == 0);
    ASTERIA_TEST_CHECK(alloc_total_allocs == alloc_total_deallocs);
    ASTERIA_TEST_CHECK(alloc_live_objects == 0);
    ASTERIA_TEST_CHECK(alloc_total_constructs == alloc_total_destroys);
  }

static void
check_contents(const test_string& str, const char* expected)
  {
    size_t n = ::std::strlen(expected);
    ASTERIA_TEST_CHECK(str.size() == n);
    ASTERIA_TEST_CHECK(str.length() == n);
    ASTERIA_TEST_CHECK(str.ssize() == static_cast<test_string::difference_type>(n));
    ASTERIA_TEST_CHECK(str.c_str()[n] == 0);
    ASTERIA_TEST_CHECK(str.equals(expected));
    if(n != 0) {
      ASTERIA_TEST_CHECK(str.front() == expected[0]);
      ASTERIA_TEST_CHECK(str.back() == expected[n - 1]);
      ASTERIA_TEST_CHECK(str.at(0) == expected[0]);
      ASTERIA_TEST_CHECK(str.at(n - 1) == expected[n - 1]);
    }
  }

static void
test_construction()
  {
    alloc_state::reset();

    {
      test_string str;
      ASTERIA_TEST_CHECK(str.empty());
      ASTERIA_TEST_CHECK(str.size() == 0);
      ASTERIA_TEST_CHECK(str.capacity() == 0);
      ASTERIA_TEST_CHECK(!str.unique());
      ASTERIA_TEST_CHECK(str.use_count() == 0);
      ASTERIA_TEST_CHECK(str.max_size() > 0);
      ASTERIA_TEST_CHECK(str.data() != nullptr);
      ASTERIA_TEST_CHECK(str.c_str()[0] == 0);
      check_contents(str, "");
      check_contents(str, "");
    }

    {
      test_string str(test_alloc(7));
      ASTERIA_TEST_CHECK(str.get_allocator().id() == 7);
      const test_string& cstr = str;
      ASTERIA_TEST_CHECK(cstr.get_allocator().id() == 7);
      ASTERIA_TEST_CHECK(str.empty());
    }

    {
      static constexpr char lit[] = "shallow";
      test_string str(sref(lit));
      ASTERIA_TEST_CHECK(str.c_str() == lit);
      ASTERIA_TEST_CHECK(str.size() == 7);
      ASTERIA_TEST_CHECK(!str.unique());
      ASTERIA_TEST_CHECK(str.use_count() == 0);
      check_contents(str, "shallow");

      test_string str2(sref(lit), test_alloc(9));
      ASTERIA_TEST_CHECK(str2.get_allocator().id() == 9);
      ASTERIA_TEST_CHECK(str2.c_str() == lit);
      check_contents(str2, "shallow");

      // Mutating a shallow string shall allocate.
      str.push_back('!');
      ASTERIA_TEST_CHECK(str.unique());
      ASTERIA_TEST_CHECK(str.use_count() == 1);
      ASTERIA_TEST_CHECK(str.c_str() != lit);
      check_contents(str, "shallow!");
    }

    {
      static constexpr char lit[] = "literal";
      test_string str(&lit);
      check_contents(str, "literal");

      test_string str2(&lit, test_alloc(11));
      ASTERIA_TEST_CHECK(str2.get_allocator().id() == 11);
      check_contents(str2, "literal");
    }

    {
      test_string str("cstr");
      check_contents(str, "cstr");
      test_string str2("abcdef", 3, test_alloc(13));
      ASTERIA_TEST_CHECK(str2.get_allocator().id() == 13);
      check_contents(str2, "abc");
      test_string str3(size_t(4), 'x', test_alloc(14));
      ASTERIA_TEST_CHECK(str3.get_allocator().id() == 14);
      check_contents(str3, "xxxx");
    }

    {
      test_string str({ 'a', 'b', 'c' }, test_alloc(15));
      ASTERIA_TEST_CHECK(str.get_allocator().id() == 15);
      check_contents(str, "abc");

      static constexpr char src[] = "iterator";
      test_string str2(src, src + 5, test_alloc(16));
      ASTERIA_TEST_CHECK(str2.get_allocator().id() == 16);
      check_contents(str2, "itera");
    }

    {
      test_string base("content", test_alloc(17));
      test_string copy(base);
      ASTERIA_TEST_CHECK(copy.get_allocator().id() == 17);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      ASTERIA_TEST_CHECK(base.use_count() == 2);
      ASTERIA_TEST_CHECK(copy.c_str() == base.c_str());
      check_contents(copy, "content");

      test_string copy2(base, test_alloc(18));
      ASTERIA_TEST_CHECK(copy2.get_allocator().id() == 18);
      ASTERIA_TEST_CHECK(copy2.use_count() == 3);
      ASTERIA_TEST_CHECK(copy2.c_str() == base.c_str());
      check_contents(copy2, "content");

      test_string sub(base, 2, 3, test_alloc(19));
      ASTERIA_TEST_CHECK(sub.get_allocator().id() == 19);
      check_contents(sub, "nte");

      // Moving leaves the source empty.
      const char* old_ptr = base.c_str();
      test_string moved(move(base));
      ASTERIA_TEST_CHECK(moved.c_str() == old_ptr);
      check_contents(moved, "content");
      ASTERIA_TEST_CHECK(base.empty());
      ASTERIA_TEST_CHECK(base.capacity() == 0);
      ASTERIA_TEST_CHECK(base.use_count() == 0);

      test_string moved2(move(moved), test_alloc(20));
      ASTERIA_TEST_CHECK(moved2.get_allocator().id() == 20);
      check_contents(moved2, "content");
      ASTERIA_TEST_CHECK(moved.empty());
      ASTERIA_TEST_CHECK(moved.capacity() == 0);
    }

    {
      test_string lhs("left");
      test_string rhs("right");

      // Copy assignment shares storage and does not change the allocator.
      lhs = rhs;
      ASTERIA_TEST_CHECK(lhs.get_allocator().id() == 0);
      ASTERIA_TEST_CHECK(lhs.use_count() == 2);
      ASTERIA_TEST_CHECK(lhs.c_str() == rhs.c_str());
      check_contents(lhs, "right");

      // Move assignment transfers storage.
      test_string other("other");
      const char* old_ptr = other.c_str();
      test_string target("target");
      target = move(other);
      ASTERIA_TEST_CHECK(target.c_str() == old_ptr);
      check_contents(target, "other");
      ASTERIA_TEST_CHECK(other.empty());

      // Shallow and array assignments leave storage owned by `m_sth`.
      lhs = sref("shallow2");
      check_contents(lhs, "shallow2");
      ASTERIA_TEST_CHECK(lhs.use_count() == 2);

      static constexpr char lit[] = "array";
      lhs = &lit;
      check_contents(lhs, "array");

      // Initializer-list assignment.
      lhs = { 'x', 'y' };
      check_contents(lhs, "xy");

      // Swap.
      test_string a("aaa", test_alloc(1));
      test_string b("bbbb", test_alloc(1));
      a.swap(b);
      check_contents(a, "bbbb");
      check_contents(b, "aaa");
      ASTERIA_TEST_CHECK(a.get_allocator().id() == 1);
      ASTERIA_TEST_CHECK(b.get_allocator().id() == 1);
      swap(a, b);
      check_contents(a, "aaa");
      check_contents(b, "bbbb");
    }

    check_no_leaks();
  }

static void
test_iterators_and_access()
  {
    alloc_state::reset();

    {
      test_string str("hello");
      const test_string& cstr = str;

      size_t i = 0;
      for(auto it = cstr.begin();  it != cstr.end();  ++ it) {
        ASTERIA_TEST_CHECK(*it == "hello"[i]);
        ASTERIA_TEST_CHECK(it[0] == "hello"[i]);
        i ++;
      }
      ASTERIA_TEST_CHECK(i == 5);

      test_string reversed;
      for(auto it = cstr.rbegin();  it != cstr.rend();  ++ it)
        reversed.push_back(*it);
      check_contents(reversed, "olleh");

      // Random-access operations.
      auto b = cstr.begin();
      auto e = cstr.end();
      ASTERIA_TEST_CHECK(e - b == 5);
      ASTERIA_TEST_CHECK(b + 2 < e);
      ASTERIA_TEST_CHECK(b[1] == 'e');
      ASTERIA_TEST_CHECK(*(b + 4) == 'o');
      ASTERIA_TEST_CHECK((2 + b) == b + 2);
      ASTERIA_TEST_CHECK(b != e);
      ASTERIA_TEST_CHECK(b <= e);
      ASTERIA_TEST_CHECK(e >= b);
      ASTERIA_TEST_CHECK(e > b);
      ASTERIA_TEST_CHECK(*(e - 1) == 'o');

      // Mutable iterators.
      size_t k = 0;
      for(auto it = str.mut_begin();  it != str.mut_end();  ++ it)
        *it = static_cast<char>('A' + k ++);
      check_contents(str, "ABCDE");

      auto rb = str.mut_rbegin();
      auto re = str.mut_rend();
      while(rb != re) {
        *rb = static_cast<char>(*rb + 1);
        ++ rb;
      }
      check_contents(str, "BCDEF");

      // Move iterators.
      test_string moved;
      for(auto it = str.move_begin();  it != str.move_end();  ++ it)
        moved.push_back(*it);
      check_contents(moved, "BCDEF");

      test_string moved_r;
      for(auto it = str.move_rbegin();  it != str.move_rend();  ++ it)
        moved_r.push_back(*it);
      check_contents(moved_r, "FEDCB");

      ASTERIA_TEST_CHECK(str.safe_c_str() == str.c_str());

      // Element access.
      ASTERIA_TEST_CHECK(str[0] == 'B');
      ASTERIA_TEST_CHECK(str[str.size()] == 0);
      ASTERIA_TEST_CHECK(str.ptr(0) == str.data());
      ASTERIA_TEST_CHECK(*str.ptr(str.size()) == 0);
      ASTERIA_TEST_CHECK(str.ptr(str.size() + 1) == nullptr);
      ASTERIA_TEST_CHECK(str.at(2) == 'D');
      ASTERIA_TEST_CHECK(str.front() == 'B');
      ASTERIA_TEST_CHECK(str.back() == 'F');

      str.mut(0) = 'X';
      ASTERIA_TEST_CHECK(str.mut_ptr(1) != nullptr);
      ASTERIA_TEST_CHECK(*str.mut_ptr(str.size()) == 0);
      ASTERIA_TEST_CHECK(str.mut_ptr(str.size() + 1) == nullptr);
      *str.mut_ptr(1) = 'Y';
      str.mut_front() = 'Z';
      str.mut_back() = 'W';
      check_contents(str, "ZYDEW");

      ASTERIA_TEST_CHECK_CATCH(str.at(str.size()));
      ASTERIA_TEST_CHECK_CATCH(str.at(test_string::npos));
    }

    {
      // Copy-on-write behavior.
      test_string orig("abcdef");
      test_string copy(orig);
      ASTERIA_TEST_CHECK(orig.use_count() == 2);
      ASTERIA_TEST_CHECK(copy.c_str() == orig.c_str());

      copy.mut(1) = 'X';
      ASTERIA_TEST_CHECK(copy.unique());
      ASTERIA_TEST_CHECK(orig.unique());
      ASTERIA_TEST_CHECK(copy.c_str() != orig.c_str());
      check_contents(orig, "abcdef");
      check_contents(copy, "aXcdef");

      char* ptr = copy.mut_data();
      ASTERIA_TEST_CHECK(ptr == copy.mut_ptr(0));
      ptr[0] = 'Q';
      check_contents(copy, "QXcdef");

      // `mut_ptr` and `mut_data` detach shared strings.
      test_string shared("shared");
      test_string shared2(shared);
      ASTERIA_TEST_CHECK(shared2.mut_ptr(0) != nullptr);
      ASTERIA_TEST_CHECK(shared2.unique());
      ASTERIA_TEST_CHECK(shared.unique());
      check_contents(shared, "shared");
      check_contents(shared2, "shared");
    }

    {
      // Embedded null characters.
      test_string str("a\0b", 3);
      ASTERIA_TEST_CHECK(str.size() == 3);
      ASTERIA_TEST_CHECK(str.at(1) == 0);
      ASTERIA_TEST_CHECK(std::strcmp(str.c_str(), "a") == 0);
      ASTERIA_TEST_CHECK_CATCH(str.safe_c_str());
    }

    check_no_leaks();
  }

static void
test_capacity()
  {
    alloc_state::reset();

    {
      test_string str("hello");
      check_contents(str, "hello");
      ASTERIA_TEST_CHECK(!str.empty());
      ASTERIA_TEST_CHECK(str.unique());
      ASTERIA_TEST_CHECK(str.use_count() == 1);

      str.resize(8, '!');
      check_contents(str, "hello!!!");
      str.resize(2);
      check_contents(str, "he");
      str.resize(0);
      ASTERIA_TEST_CHECK(str.empty());

      str.assign("abcdef");
      check_contents(str, "abcdef");

      str.reserve(100);
      ASTERIA_TEST_CHECK(str.capacity() >= 100);
      check_contents(str, "abcdef");

      // Reserving less than the current capacity is a no-op when unique.
      auto cap = str.capacity();
      str.reserve(10);
      ASTERIA_TEST_CHECK(str.capacity() == cap);
      check_contents(str, "abcdef");

      str.shrink_to_fit();
      ASTERIA_TEST_CHECK(str.capacity() >= str.size());
      ASTERIA_TEST_CHECK(str.capacity() < cap);
      check_contents(str, "abcdef");

      // `reserve(0)` requests shrinking.
      str.reserve(100);
      cap = str.capacity();
      str.reserve(0);
      ASTERIA_TEST_CHECK(str.capacity() < cap);
      check_contents(str, "abcdef");

      // Clear preserves the allocation if this string is unique.
      cap = str.capacity();
      str.clear();
      ASTERIA_TEST_CHECK(str.empty());
      ASTERIA_TEST_CHECK(str.size() == 0);
      ASTERIA_TEST_CHECK(str.capacity() == cap);
      ASTERIA_TEST_CHECK(str.use_count() == 1);

      // An empty string releases its storage on `shrink_to_fit()`.
      str.shrink_to_fit();
      ASTERIA_TEST_CHECK(str.empty());
      ASTERIA_TEST_CHECK(str.capacity() == 0);

      // Clearing a shared string leaves the other copy intact. `clear()`
      // itself does not release storage; `shrink_to_fit()` does.
      test_string base("shared");
      test_string copy(base);
      copy.clear();
      ASTERIA_TEST_CHECK(copy.empty());
      check_contents(base, "shared");
      ASTERIA_TEST_CHECK(base.use_count() == 2);
      copy.shrink_to_fit();
      ASTERIA_TEST_CHECK(copy.capacity() == 0);
      ASTERIA_TEST_CHECK(base.unique());

      // The minimum capacity is rounded up to whole storage blocks. If the
      // rounded capacity equals the current capacity, `shrink_to_fit()` shall
      // not reallocate even if `size() < capacity()`.
      test_string granular("abc", test_alloc(3));
      ASTERIA_TEST_CHECK(granular.size() == 3);
      ASTERIA_TEST_CHECK(granular.capacity() > granular.size());
      auto granular_cap = granular.capacity();
      const char* granular_data = granular.data();
      auto granular_allocs = alloc_total_allocs;
      granular.shrink_to_fit();
      ASTERIA_TEST_CHECK(granular.capacity() == granular_cap);
      ASTERIA_TEST_CHECK(granular.data() == granular_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == granular_allocs);
      check_contents(granular, "abc");

      granular.reserve(0);
      ASTERIA_TEST_CHECK(granular.capacity() == granular_cap);
      ASTERIA_TEST_CHECK(granular.data() == granular_data);
      ASTERIA_TEST_CHECK(alloc_total_allocs == granular_allocs);
      check_contents(granular, "abc");
    }

    check_no_leaks();
  }

static void
test_modifiers()
  {
    alloc_state::reset();

    {
      test_string str("abc");
      str.append(test_string("def"));
      check_contents(str, "abcdef");
      str.append(test_string("XYZ"), 1, 2);
      check_contents(str, "abcdefYZ");
      str.append("!!");
      check_contents(str, "abcdefYZ!!");
      str.append("12345", 3);
      check_contents(str, "abcdefYZ!!123");
      str.append_n(size_t(2), 'q');
      check_contents(str, "abcdefYZ!!123qq");

      static constexpr char extra[] = "++";
      str.append(extra, extra + 2);
      check_contents(str, "abcdefYZ!!123qq++");

      str.push_back('+');
      check_contents(str, "abcdefYZ!!123qq+++");

      str += test_string("A");
      str += "B";
      str += 'C';
      check_contents(str, "abcdefYZ!!123qq+++ABC");

      str << test_string("D");
      str << "E";
      str << 'F';
      check_contents(str, "abcdefYZ!!123qq+++ABCDEF");

      test_string rvalue_str("r");
      (move(rvalue_str) << test_string("s")).push_back('t');
      check_contents(rvalue_str, "rst");

      test_string cut("12345");
      cut >> 2;
      check_contents(cut, "123");
      (move(cut) >> 1);
      check_contents(cut, "12");
    }

    {
      // `replace` overloads.
      test_string str("abcdef");
      str.replace(1, 2, test_string("XYZ"));
      check_contents(str, "aXYZdef");

      str.assign("abcdef");
      str.replace(1, 2, test_string("XYZ"), 1, 1);
      check_contents(str, "aYdef");

      str.assign("abcdef");
      str.replace(1, 2, test_string("XYZ"), 1);
      check_contents(str, "aYZdef");

      str.assign("abcdef");
      str.replace(1, test_string("XYZ"));
      check_contents(str, "aXYZ");

      str.assign("abcdef");
      str.replace(1, 2, "XYZ");
      check_contents(str, "aXYZdef");

      str.assign("abcdef");
      str.replace(1, "XYZ");
      check_contents(str, "aXYZ");

      str.assign("abcdef");
      str.replace(1, 2, "XYZ123", 4);
      check_contents(str, "aXYZ1def");

      str.assign("abcdef");
      str.replace(1, "XYZ123", 4);
      check_contents(str, "aXYZ1");

      str.assign("abcdef");
      str.replace_n(1, 2, size_t(3), 'q');
      check_contents(str, "aqqqdef");

      str.assign("abcdef");
      str.replace_n(1, size_t(3), 'q');
      check_contents(str, "aqqq");

      static constexpr char range[] = "123";
      str.assign("abcdef");
      str.replace(1, 2, range, range + 2);
      check_contents(str, "a12def");

      str.assign("abcdef");
      str.replace(1, range, range + 2);
      check_contents(str, "a12");

      // Iterator-based `replace`.
      str.assign("abcdef");
      auto it = str.replace(str.begin() + 1, str.begin() + 3, "XYZ");
      check_contents(str, "aXYZdef");
      ASTERIA_TEST_CHECK(*it == 'X');

      str.assign("abcdef");
      it = str.replace(str.begin() + 1, str.begin() + 3, test_string("QQ"));
      check_contents(str, "aQQdef");
      ASTERIA_TEST_CHECK(*it == 'Q');

      str.assign("abcdef");
      it = str.replace(str.begin() + 1, str.begin() + 3, test_string("WXYZ"), 1, 2);
      check_contents(str, "aXYdef");
      ASTERIA_TEST_CHECK(*it == 'X');

      str.assign("abcdef");
      it = str.replace(str.begin() + 1, str.begin() + 3, "XYZ", 2);
      check_contents(str, "aXYdef");
      ASTERIA_TEST_CHECK(*it == 'X');

      str.assign("abcdef");
      it = str.replace_n(str.begin() + 1, str.begin() + 3, size_t(2), 'z');
      check_contents(str, "azzdef");
      ASTERIA_TEST_CHECK(*it == 'z');

      str.assign("abcdef");
      it = str.replace(str.begin() + 1, str.begin() + 3, range, range + 2);
      check_contents(str, "a12def");
      ASTERIA_TEST_CHECK(*it == '1');

      // Replacement at the end (boundary).
      str.assign("abc");
      str.replace(3, 0, "XYZ");
      check_contents(str, "abcXYZ");
    }

    {
      // `insert` overloads.
      test_string str("abcdef");
      str.insert(2, test_string("XY"));
      check_contents(str, "abXYcdef");

      str.assign("abcdef");
      str.insert(2, test_string("WXYZ"), 1, 2);
      check_contents(str, "abXYcdef");

      str.assign("abcdef");
      str.insert(2, "PQ");
      check_contents(str, "abPQcdef");

      str.assign("abcdef");
      str.insert(2, "PQRST", 2);
      check_contents(str, "abPQcdef");

      str.assign("abcdef");
      str.insert_n(2, size_t(2), 'm');
      check_contents(str, "abmmcdef");

      static constexpr char range[] = "uvw";
      str.assign("abcdef");
      str.insert(2, range, range + 2);
      check_contents(str, "abuvcdef");

      // Iterator-based insertions.
      str.assign("abcdef");
      auto it = str.insert(str.begin() + 1, test_string("QQ"));
      check_contents(str, "aQQbcdef");
      ASTERIA_TEST_CHECK(*it == 'Q');

      str.assign("abcdef");
      it = str.insert(str.begin() + 1, test_string("XYZ"), 1, 1);
      check_contents(str, "aYbcdef");
      ASTERIA_TEST_CHECK(*it == 'Y');

      str.assign("abcdef");
      it = str.insert(str.begin() + 1, "ZZ");
      check_contents(str, "aZZbcdef");
      ASTERIA_TEST_CHECK(*it == 'Z');

      str.assign("abcdef");
      it = str.insert(str.begin() + 1, "XYZ", 2);
      check_contents(str, "aXYbcdef");
      ASTERIA_TEST_CHECK(*it == 'X');

      str.assign("abcdef");
      it = str.insert_n(str.begin() + 1, size_t(2), 'k');
      check_contents(str, "akkbcdef");
      ASTERIA_TEST_CHECK(*it == 'k');

      str.assign("abcdef");
      it = str.insert(str.begin() + 1, range, range + 2);
      check_contents(str, "auvbcdef");
      ASTERIA_TEST_CHECK(*it == 'u');
    }

    {
      // `erase` and `pop_back`.
      test_string str("abcdef");
      str.erase(1, 2);
      check_contents(str, "adef");

      str.assign("abcdef");
      auto it = str.erase(str.begin() + 1);
      check_contents(str, "acdef");
      ASTERIA_TEST_CHECK(*it == 'c');

      str.assign("abcdef");
      it = str.erase(str.begin() + 1, str.begin() + 3);
      check_contents(str, "adef");
      ASTERIA_TEST_CHECK(*it == 'd');

      str.erase(str.size());
      check_contents(str, "adef");

      str.pop_back_n(2);
      check_contents(str, "ad");
      str.pop_back();
      check_contents(str, "a");

      // Empty operations.
      test_string empty;
      empty.erase(0);
      empty.pop_back_n(0);
      empty.append("");
      empty.append("", 0);
      empty.append_n(size_t(0), 'x');
      empty.insert(0, "");
      empty.replace(0, 0, "");
      ASTERIA_TEST_CHECK(empty.empty());
    }

    {
      // Self-append and `substr` sharing.
      test_string str("abc");
      str.append(str);
      check_contents(str, "abcabc");

      test_string base("abcdef");
      test_string tail = base.substr(3);
      check_contents(tail, "def");
      ASTERIA_TEST_CHECK(tail.use_count() == 2);
      ASTERIA_TEST_CHECK(tail.c_str() == base.c_str() + 3);

      test_string mid = base.substr(1, 3);
      check_contents(mid, "bcd");
      ASTERIA_TEST_CHECK(mid.use_count() == 1);
      ASTERIA_TEST_CHECK(mid.unique());

      test_string end = base.substr(base.size());
      ASTERIA_TEST_CHECK(end.empty());

      // `copy`.
      char buf[16] = { };
      size_t copied = base.copy(1, buf, 3);
      ASTERIA_TEST_CHECK(copied == 3);
      ASTERIA_TEST_CHECK(::std::memcmp(buf, "bcd", 3) == 0);
      copied = base.copy(buf, 4);
      ASTERIA_TEST_CHECK(copied == 4);
      ASTERIA_TEST_CHECK(::std::memcmp(buf, "abcd", 4) == 0);

      // Assign overloads.
      test_string other("xyz");
      other.assign(base, 1, 2);
      check_contents(other, "bc");
      other.assign("hello");
      check_contents(other, "hello");
      other.assign("abcdef", 3);
      check_contents(other, "abc");
      other.assign_n(size_t(3), 'm');
      check_contents(other, "mmm");
      static constexpr char assign_range[] = "uv";
      other.assign(assign_range, assign_range + 2);
      check_contents(other, "uv");
    }

    {
      // No-op operations shall not detach shared storage.
      test_string base("abc");
      base.append("!");
      test_string copy(base);
      ASTERIA_TEST_CHECK(copy.use_count() == 2);

      auto allocs = alloc_total_allocs;
      const char* p0 = copy.c_str();
      copy.insert(0, "", size_t(0));
      copy.insert_n(0, size_t(0), 'x');
      copy.replace(0, 0, "", size_t(0));
      copy.replace_n(0, 0, size_t(0), 'x');
      copy.erase(0, 0);
      copy.erase(copy.size(), 0);
      copy.pop_back_n(0);
      copy.resize(copy.size());
      ASTERIA_TEST_CHECK(copy.use_count() == 2);
      ASTERIA_TEST_CHECK(copy.c_str() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
      check_contents(copy, "abc!");
      check_contents(base, "abc!");

      // Assigning nothing shall not detach shared storage either.
      test_string empty_str("abcd");
      empty_str.erase(0);
      ASTERIA_TEST_CHECK(empty_str.empty());
      ASTERIA_TEST_CHECK(empty_str.unique());
      test_string empty_copy(empty_str);
      ASTERIA_TEST_CHECK(empty_copy.use_count() == 2);

      allocs = alloc_total_allocs;
      p0 = empty_copy.c_str();
      empty_copy.assign("", size_t(0));
      ASTERIA_TEST_CHECK(empty_copy.use_count() == 2);
      ASTERIA_TEST_CHECK(empty_copy.c_str() == p0);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
      check_contents(empty_copy, "");
    }

    check_no_leaks();
  }

static void
test_search_and_compare()
  {
    alloc_state::reset();

    {
      test_string str("abcabcabc");
      test_string pat("abc");
      test_string missing("xyz");

      ASTERIA_TEST_CHECK(str.find(0, pat) == 0);
      ASTERIA_TEST_CHECK(str.find(pat) == 0);
      ASTERIA_TEST_CHECK(str.find(1, pat) == 3);
      ASTERIA_TEST_CHECK(str.find(3, pat, 0, 2) == 3);
      ASTERIA_TEST_CHECK(str.find(pat, 0, 2) == 0);
      ASTERIA_TEST_CHECK(str.find(0, "abc") == 0);
      ASTERIA_TEST_CHECK(str.find("abc") == 0);
      ASTERIA_TEST_CHECK(str.find(2, "abc", 3) == 3);
      ASTERIA_TEST_CHECK(str.find("abc", 3) == 0);
      ASTERIA_TEST_CHECK(str.find('b') == 1);
      ASTERIA_TEST_CHECK(str.find(4, 'b') == 4);
      ASTERIA_TEST_CHECK(str.find(1, "") == 1);
      ASTERIA_TEST_CHECK(str.find("") == 0);
      ASTERIA_TEST_CHECK(str.find(str.size() + 1, pat) == test_string::npos);
      ASTERIA_TEST_CHECK(str.find(str.size() + 1, "abc") == test_string::npos);
      ASTERIA_TEST_CHECK(str.find(missing) == test_string::npos);

      ASTERIA_TEST_CHECK(str.rfind(test_string::npos, pat) == 6);
      ASTERIA_TEST_CHECK(str.rfind(pat) == 6);
      ASTERIA_TEST_CHECK(str.rfind(5, pat) == 3);
      ASTERIA_TEST_CHECK(str.rfind(3, pat, 0, 2) == 3);
      ASTERIA_TEST_CHECK(str.rfind(pat, 0, 2) == 6);
      ASTERIA_TEST_CHECK(str.rfind("abc") == 6);
      ASTERIA_TEST_CHECK(str.rfind(5, "abc") == 3);
      ASTERIA_TEST_CHECK(str.rfind(5, "abc", 3) == 3);
      ASTERIA_TEST_CHECK(str.rfind('b') == 7);
      ASTERIA_TEST_CHECK(str.rfind(4, 'b') == 4);
      ASTERIA_TEST_CHECK(str.rfind(1, "") == 1);
      ASTERIA_TEST_CHECK(str.rfind("") == str.size());
      ASTERIA_TEST_CHECK(str.rfind(missing) == test_string::npos);

      ASTERIA_TEST_CHECK(str.find_of(0, pat) == 0);
      ASTERIA_TEST_CHECK(str.find_of(pat) == 0);
      ASTERIA_TEST_CHECK(str.find_of(1, pat, 0, 1) == 3);
      ASTERIA_TEST_CHECK(str.find_of(pat, 0, 1) == 0);
      ASTERIA_TEST_CHECK(str.find_of(0, "abc") == 0);
      ASTERIA_TEST_CHECK(str.find_of("abc") == 0);
      ASTERIA_TEST_CHECK(str.find_of(2, "abc", 3) == 2);
      ASTERIA_TEST_CHECK(str.find_of("abc", 3) == 0);
      ASTERIA_TEST_CHECK(str.find_of(0, 'b') == 1);
      ASTERIA_TEST_CHECK(str.find_of('b') == 1);
      ASTERIA_TEST_CHECK(str.find_of(str.size(), 'b') == test_string::npos);
      ASTERIA_TEST_CHECK(str.find_of(str.size() + 1, pat) == test_string::npos);

      ASTERIA_TEST_CHECK(str.rfind_of(test_string::npos, pat) == 8);
      ASTERIA_TEST_CHECK(str.rfind_of(pat) == 8);
      ASTERIA_TEST_CHECK(str.rfind_of(4, pat, 0, 2) == 4);
      ASTERIA_TEST_CHECK(str.rfind_of(pat, 0, 2) == 7);
      ASTERIA_TEST_CHECK(str.rfind_of("abc") == 8);
      ASTERIA_TEST_CHECK(str.rfind_of(4, "abc") == 4);
      ASTERIA_TEST_CHECK(str.rfind_of(4, "abc", 3) == 4);
      ASTERIA_TEST_CHECK(str.rfind_of('b') == 7);
      ASTERIA_TEST_CHECK(str.rfind_of('z') == test_string::npos);
      ASTERIA_TEST_CHECK(str.rfind_of(test_string::npos, "") == test_string::npos);

      test_string other("abd");
      ASTERIA_TEST_CHECK(str.find_not_of(0, other) == 2);
      ASTERIA_TEST_CHECK(str.find_not_of(other) == 2);
      ASTERIA_TEST_CHECK(str.find_not_of(0, other, 0, 2) == 2);
      ASTERIA_TEST_CHECK(str.find_not_of(other, 0, 2) == 2);
      ASTERIA_TEST_CHECK(str.find_not_of(0, "abd") == 2);
      ASTERIA_TEST_CHECK(str.find_not_of("abd") == 2);
      ASTERIA_TEST_CHECK(str.find_not_of(2, "abc", 3) == test_string::npos);
      ASTERIA_TEST_CHECK(str.find_not_of("abc", 3) == test_string::npos);
      ASTERIA_TEST_CHECK(str.find_not_of(0, 'a') == 1);
      ASTERIA_TEST_CHECK(str.find_not_of('a') == 1);
      ASTERIA_TEST_CHECK(str.find_not_of(str.size(), 'a') == test_string::npos);

      ASTERIA_TEST_CHECK(str.rfind_not_of(test_string::npos, other) == 8);
      ASTERIA_TEST_CHECK(str.rfind_not_of(other) == 8);
      ASTERIA_TEST_CHECK(str.rfind_not_of(4, other, 0, 2) == 2);
      ASTERIA_TEST_CHECK(str.rfind_not_of(other, 0, 2) == 8);
      ASTERIA_TEST_CHECK(str.rfind_not_of("abd") == 8);
      ASTERIA_TEST_CHECK(str.rfind_not_of(4, "abd") == 2);
      ASTERIA_TEST_CHECK(str.rfind_not_of(4, "abc", 3) == test_string::npos);
      ASTERIA_TEST_CHECK(str.rfind_not_of('c') == 7);
      ASTERIA_TEST_CHECK(str.rfind_not_of('a') == 8);
      ASTERIA_TEST_CHECK(str.rfind_not_of(test_string::npos, "") == 8);
    }

    {
      test_string str("hello");
      test_string other("help");
      test_string prefix("hel");
      test_string suffix("llo");

      ASTERIA_TEST_CHECK(str.equals(other) == false);
      ASTERIA_TEST_CHECK(str.equals("hello"));
      ASTERIA_TEST_CHECK(str.equals("hello", 5));
      ASTERIA_TEST_CHECK(str.equals(other, 0, 3) == false);
      ASTERIA_TEST_CHECK(str.equals(other, 0, 2) == false);
      ASTERIA_TEST_CHECK(str.equals("help", 4) == false);

      ASTERIA_TEST_CHECK(str.substr_equals(0, 5, "hello"));
      ASTERIA_TEST_CHECK(str.substr_equals(1, 3, "ell"));
      ASTERIA_TEST_CHECK(str.substr_equals(1, "ello"));
      ASTERIA_TEST_CHECK(str.substr_equals(0, 5, other) == false);
      ASTERIA_TEST_CHECK(str.substr_equals(0, other, 0, 3) == false);
      ASTERIA_TEST_CHECK(str.substr_equals(0, "hello", 5));
      ASTERIA_TEST_CHECK(str.substr_equals(5, "") );

      ASTERIA_TEST_CHECK(str.compare("hello") == 0);
      ASTERIA_TEST_CHECK(str.compare("hellp") < 0);
      ASTERIA_TEST_CHECK(str.compare("hella") > 0);
      ASTERIA_TEST_CHECK(str.compare(other) < 0);
      ASTERIA_TEST_CHECK(str.compare(test_string("hello"), 0) == 0);
      ASTERIA_TEST_CHECK(str.compare(other, 0, 3) > 0);
      ASTERIA_TEST_CHECK(str.compare("hello", 3) > 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, 3, "hel") == 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, 3, "heo") < 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, 3, other, 0, 3) == 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, other) < 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, 3, "hel", 3) == 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, "hel") > 0);
      ASTERIA_TEST_CHECK(str.substr_compare(0, "hel", 3) > 0);

      ASTERIA_TEST_CHECK(str.starts_with(prefix));
      ASTERIA_TEST_CHECK(str.starts_with("hello"));
      ASTERIA_TEST_CHECK(str.starts_with(prefix, 0, 2));
      ASTERIA_TEST_CHECK(str.starts_with(prefix, 1, 2) == false);
      ASTERIA_TEST_CHECK(str.starts_with(prefix, 0, 3));
      ASTERIA_TEST_CHECK(str.starts_with("he", 2));
      ASTERIA_TEST_CHECK(str.starts_with("hellox") == false);
      ASTERIA_TEST_CHECK(str.ends_with(suffix));
      ASTERIA_TEST_CHECK(str.ends_with("llo"));
      ASTERIA_TEST_CHECK(str.ends_with(suffix, 1, 2));
      ASTERIA_TEST_CHECK(str.ends_with("lo", 2));
      ASTERIA_TEST_CHECK(str.ends_with("xhello") == false);

      ASTERIA_TEST_CHECK(str == test_string("hello"));
      ASTERIA_TEST_CHECK(str == sref("hello"));
      ASTERIA_TEST_CHECK(str == "hello");
      ASTERIA_TEST_CHECK("hello" == str);
      ASTERIA_TEST_CHECK(sref("hello") == str);
      ASTERIA_TEST_CHECK(str != other);
      ASTERIA_TEST_CHECK(str != "help");
      ASTERIA_TEST_CHECK(str < test_string("help"));
      ASTERIA_TEST_CHECK(str > test_string("hella"));
      ASTERIA_TEST_CHECK(str <= str);
      ASTERIA_TEST_CHECK(str >= str);

      using hasher = test_string::hasher;
      hasher hf;
      ASTERIA_TEST_CHECK(hf("hello", 5) == hf(str));

      // Operators returning new strings.
      test_string lhs("foo");
      test_string rhs("bar");
      check_contents(lhs + rhs, "foobar");
      check_contents(lhs + "bar", "foobar");
      check_contents("foo" + rhs, "foobar");
      check_contents(lhs + '!', "foo!");
      check_contents('!' + lhs, "!foo");
      check_contents(lhs + sref("bar"), "foobar");
      check_contents(sref("foo") + rhs, "foobar");
      test_string tmp("foo");
      check_contents(move(tmp) + rhs, "foobar");
    }

    check_no_leaks();
  }

static void
test_input_iterator_insert()
  {
    alloc_state::reset();

    {
      static constexpr char src[] = "XYZ";

      test_string str("abcdef", test_alloc(1));
      str.insert(2, input_iterator<char>(src), input_iterator<char>(src + 3));
      check_contents(str, "abXYZcdef");
      ASTERIA_TEST_CHECK(str.unique());

      // Insert at the end.
      str.insert(str.size(), input_iterator<char>(src), input_iterator<char>(src + 3));
      check_contents(str, "abXYZcdefXYZ");

      // Iterator-based insertion returns an iterator to the first inserted character.
      test_string str2("abc", test_alloc(1));
      auto it = str2.insert(str2.begin() + 1,
                            input_iterator<char>(src), input_iterator<char>(src + 3));
      check_contents(str2, "aXYZbc");
      ASTERIA_TEST_CHECK(*it == 'X');
      ASTERIA_TEST_CHECK(it - str2.begin() == 1);
    }

    {
      // Empty input range.
      static constexpr char src[] = "XYZ";
      test_string str("abc", test_alloc(2));
      str.insert(1, input_iterator<char>(src), input_iterator<char>(src));
      check_contents(str, "abc");
      auto it = str.insert(str.begin(), input_iterator<char>(src), input_iterator<char>(src));
      check_contents(str, "abc");
      ASTERIA_TEST_CHECK(it == str.begin());
    }

    {
      // A large range exercises repeated growth in the unknown-length path.
      char large[large_size];
      for(size_t k = 0;  k != sizeof(large);  ++ k)
        large[k] = static_cast<char>('a' + (k % 26));

      test_string str("01", test_alloc(3));
      auto it = str.insert(str.begin() + 1,
                           input_iterator<char>(large),
                           input_iterator<char>(large + sizeof(large)));
      ASTERIA_TEST_CHECK(str.size() == sizeof(large) + 2);
      ASTERIA_TEST_CHECK(str[0] == '0');
      ASTERIA_TEST_CHECK(str[1] == large[0]);
      ASTERIA_TEST_CHECK(str[large_size] == large[large_size - 1]);
      ASTERIA_TEST_CHECK(str[large_size + 1] == '1');
      ASTERIA_TEST_CHECK(*it == large[0]);
      ASTERIA_TEST_CHECK(it - str.begin() == 1);
    }

    {
      // An exception thrown by the input iterator leaves the string valid.
      static constexpr char src[] = "XYZ";
      test_string str("abcdef", test_alloc(5));
      auto live_before = alloc_live_allocs;
      auto objects_before = alloc_live_objects;
      bool thrown = false;
      try {
        str.insert(2,
                   throwing_input_iterator<char>(src, src + 1),
                   throwing_input_iterator<char>(src + 3));
      }
      catch(::std::runtime_error&) {
        thrown = true;
      }
      ASTERIA_TEST_CHECK(thrown);
      check_contents(str, "abcdef");
      ASTERIA_TEST_CHECK(alloc_live_allocs == live_before);
      ASTERIA_TEST_CHECK(alloc_live_objects == objects_before);

      thrown = false;
      try {
        str.insert(str.begin() + 2,
                   throwing_input_iterator<char>(src, src + 1),
                   throwing_input_iterator<char>(src + 3));
      }
      catch(::std::runtime_error&) {
        thrown = true;
      }
      ASTERIA_TEST_CHECK(thrown);
      check_contents(str, "abcdef");
      ASTERIA_TEST_CHECK(alloc_live_allocs == live_before);
      ASTERIA_TEST_CHECK(alloc_live_objects == objects_before);

      // The string remains usable afterwards.
      str.insert(1, input_iterator<char>(src), input_iterator<char>(src + 3));
      check_contents(str, "aXYZbcdef");
    }

    {
      // Allocation failure during input-iterator insertion leaves the string valid.
      char large[large_size];
      ::std::memset(large, 'x', sizeof(large));
      for(size_t n = 0;  n != 16;  ++ n) {
        test_string str("abc", test_alloc(4));
        alloc_state::fail_after(n);
        try {
          str.insert(1, input_iterator<char>(large), input_iterator<char>(large + sizeof(large)));
          alloc_state::dont_fail();
          ASTERIA_TEST_CHECK(str.size() == sizeof(large) + 3);
        }
        catch(::std::bad_alloc&) {
          alloc_state::dont_fail();
          check_contents(str, "abc");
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
      // Inserting a string into itself grows the temporary buffer while it
      // still refers to the original storage.
      ::std::string text;
      for(size_t k = 0;  k != large_size;  ++ k)
        text.push_back(static_cast<char>('a' + (k % 26)));

      ::std::string src = text;
      ::std::string expected = text;
      expected.insert(10, src);

      test_string str(text.c_str(), text.size(), test_alloc(1));
      const char* base = str.data();
      const size_t len = str.size();
      str.insert(10, input_iterator<char>(base), input_iterator<char>(base + len));
      ASTERIA_TEST_CHECK(str.size() == expected.size());
      ASTERIA_TEST_CHECK(str.equals(expected.c_str(), expected.size()));
    }

    {
      ::std::string text;
      for(size_t k = 0;  k != large_size;  ++ k)
        text.push_back(static_cast<char>('A' + (k % 26)));

      ::std::string piece = text.substr(2, text.size() - 5);
      ::std::string expected = text;
      expected.insert(expected.begin() + 3, piece.begin(), piece.end());

      test_string str(text.c_str(), text.size(), test_alloc(2));
      const char* base = str.data();
      auto it = str.insert(str.begin() + 3,
                           input_iterator<char>(base + 2),
                           input_iterator<char>(base + (text.size() - 3)));
      ASTERIA_TEST_CHECK(str.size() == expected.size());
      ASTERIA_TEST_CHECK(str.equals(expected.c_str(), expected.size()));
      ASTERIA_TEST_CHECK(*it == piece[0]);
      ASTERIA_TEST_CHECK(it - str.begin() == 3);
    }

    check_no_leaks();
  }

static void
test_exception_safety()
  {
    alloc_state::reset();

    // Allocation failure in `append()` shall leave the string valid.
    char big[1000];
    ::std::memset(big, 'w', sizeof(big));
    for(size_t n = 0;  n != 8;  ++ n) {
      test_string str("hello", test_alloc(1));
      test_string other = str;  // share storage

      alloc_state::fail_after(n);
      try {
        str.append(big, sizeof(big));
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(str.size() == 1005);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        check_contents(str, "hello");
        check_contents(other, "hello");
        ASTERIA_TEST_CHECK(str.use_count() == 2);
      }
      alloc_state::dont_fail();
    }

    // Allocation failure in `mut_data()` on a shared string.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_string str("hello", test_alloc(2));
      test_string other = str;
      alloc_state::fail_after(n);
      try {
        str.mut_data()[0] = 'X';
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(str.at(0) == 'X');
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        check_contents(str, "hello");
        check_contents(other, "hello");
      }
      alloc_state::dont_fail();
    }

    // Allocation failure in `substr()`.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_string str("hello", test_alloc(3));
      alloc_state::fail_after(n);
      bool thrown = false;
      try {
        test_string sub = str.substr(1, 2);
        alloc_state::dont_fail();
        check_contents(sub, "el");
      }
      catch(::std::bad_alloc&) {
        thrown = true;
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      check_contents(str, "hello");
      (void) thrown;
    }

    // Allocation failure in `insert()`/`replace()`/`reserve()`.
    for(size_t n = 0;  n != 4;  ++ n) {
      test_string str("abcdef", test_alloc(4));
      alloc_state::fail_after(n);
      try {
        str.insert(2, "XYZ", 3);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(str.size() == 9);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(str.size() >= 6);
      }
      alloc_state::dont_fail();
    }

    for(size_t n = 0;  n != 4;  ++ n) {
      test_string str("abcdef", test_alloc(5));
      alloc_state::fail_after(n);
      try {
        str.reserve(1000);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(str.capacity() >= 1000);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      check_contents(str, "abcdef");
    }

    {
      // Invalid subscript exceptions are the documented exception types.
      test_string str("abc");
      ASTERIA_TEST_CHECK_CATCH(str.at(3));
      ASTERIA_TEST_CHECK_CATCH(str.replace(4, 0, "x"));
      ASTERIA_TEST_CHECK_CATCH(str.insert(4, "x"));
      ASTERIA_TEST_CHECK_CATCH(str.erase(4, 1));
      ASTERIA_TEST_CHECK_CATCH(str.substr(4));

      // Save an embedded null and make sure `safe_c_str()` throws.
      test_string bad("a\0b", 3);
      ASTERIA_TEST_CHECK_CATCH(bad.safe_c_str());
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
    test_modifiers();
    test_search_and_compare();
    test_input_iterator_insert();
    test_input_iterator_self_insert();
    test_exception_safety();
  }
