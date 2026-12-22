// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "cow_allocator.hpp"
#include "../asteria/rocket/linear_buffer.hpp"
#include <cstring>
#include <new>
using namespace ::asteria;
using namespace ::cow_test;

namespace {

using test_buffer = basic_linear_buffer<char, test_allocator<char>>;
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
check_contents(const test_buffer& buf, const char* expected, size_t n)
  {
    ASTERIA_TEST_CHECK(buf.size() == n);
    ASTERIA_TEST_CHECK(buf.ssize() == static_cast<test_buffer::difference_type>(n));
    ASTERIA_TEST_CHECK(buf.empty() == (n == 0));
    ASTERIA_TEST_CHECK(buf.data() == buf.begin());
    if(n == 0) {
      ASTERIA_TEST_CHECK(buf.begin() == buf.end());
      ASTERIA_TEST_CHECK(buf.peekc() == -1);
    }
    else {
      ASTERIA_TEST_CHECK(buf.end() - buf.begin() == static_cast<test_buffer::difference_type>(n));
      ASTERIA_TEST_CHECK(::std::memcmp(buf.begin(), expected, n) == 0);
      ASTERIA_TEST_CHECK(buf.peekc()
                         == static_cast<int>(static_cast<unsigned char>(expected[0])));
    }
  }

static void
test_construction_and_assignment()
  {
    alloc_state::reset();

    {
      test_buffer buf;
      ASTERIA_TEST_CHECK(buf.empty());
      ASTERIA_TEST_CHECK(buf.size() == 0);
      ASTERIA_TEST_CHECK(buf.ssize() == 0);
      ASTERIA_TEST_CHECK(buf.max_size() > 0);
      ASTERIA_TEST_CHECK(buf.capacity_after_end() == 0);
      ASTERIA_TEST_CHECK(buf.begin() == buf.end());
      ASTERIA_TEST_CHECK(buf.data() == buf.begin());
      ASTERIA_TEST_CHECK(buf.mut_begin() == buf.mut_end());
      ASTERIA_TEST_CHECK(buf.mut_data() == buf.mut_begin());
      ASTERIA_TEST_CHECK(buf.get_allocator().id() == 0);
      const test_buffer& cbuf = buf;
      ASTERIA_TEST_CHECK(cbuf.get_allocator().id() == 0);
      ASTERIA_TEST_CHECK(buf.peekc() == -1);
      ASTERIA_TEST_CHECK(buf.getc() == -1);
      ASTERIA_TEST_CHECK(buf.peekn(nullptr, 0) == 0);
      ASTERIA_TEST_CHECK(buf.getn(nullptr, 0) == 0);
      check_contents(buf, "", 0);
    }

    {
      test_buffer buf(test_alloc(5));
      ASTERIA_TEST_CHECK(buf.get_allocator().id() == 5);
      buf.puts("hello");
      check_contents(buf, "hello", 5);

      // Copy construction.
      test_buffer copy(buf);
      ASTERIA_TEST_CHECK(copy.get_allocator().id() == 5);
      check_contents(copy, "hello", 5);
      ASTERIA_TEST_CHECK(copy.data() != buf.data());
      copy.mut_data()[0] = 'H';
      check_contents(copy, "Hello", 5);
      check_contents(buf, "hello", 5);

      // Copy construction with a specific allocator.
      test_buffer copy2(buf, test_alloc(6));
      ASTERIA_TEST_CHECK(copy2.get_allocator().id() == 6);
      check_contents(copy2, "hello", 5);
      copy2.mut_data()[1] = 'E';
      check_contents(copy2, "hEllo", 5);
      check_contents(buf, "hello", 5);

      // Move construction.
      test_buffer moved(move(buf));
      ASTERIA_TEST_CHECK(moved.get_allocator().id() == 5);
      check_contents(moved, "hello", 5);
      ASTERIA_TEST_CHECK(buf.empty());
      ASTERIA_TEST_CHECK(buf.size() == 0);
      ASTERIA_TEST_CHECK(buf.capacity_after_end() == 0);

      // Move construction with an equal allocator.
      test_buffer moved_same(move(moved), test_alloc(5));
      ASTERIA_TEST_CHECK(moved_same.get_allocator().id() == 5);
      check_contents(moved_same, "hello", 5);
      ASTERIA_TEST_CHECK(moved.empty());

      // Move construction with an unequal allocator copies contents.
      test_buffer source(test_alloc(7));
      source.puts("source");
      test_buffer moved_diff(move(source), test_alloc(8));
      ASTERIA_TEST_CHECK(moved_diff.get_allocator().id() == 8);
      check_contents(moved_diff, "source", 6);
      check_contents(source, "source", 6);
      ASTERIA_TEST_CHECK(source.get_allocator().id() == 7);
      moved_diff.mut_data()[0] = 'S';
      check_contents(moved_diff, "Source", 6);
      check_contents(source, "source", 6);
    }

    {
      // Copy assignment with equal allocators.
      test_buffer lhs(test_alloc(1));
      lhs.puts("old!");
      test_buffer rhs(test_alloc(1));
      rhs.puts("rhs");
      lhs = rhs;
      ASTERIA_TEST_CHECK(lhs.get_allocator().id() == 1);
      check_contents(lhs, "rhs", 3);
      check_contents(rhs, "rhs", 3);

      // Self assignment.
      lhs = lhs;
      check_contents(lhs, "rhs", 3);

      // Copy assignment with unequal allocators does not propagate the allocator.
      test_buffer lhs2(test_alloc(2));
      lhs2.puts("keep-capacity");
      test_buffer rhs2(test_alloc(3));
      rhs2.puts("new-content");
      lhs2 = rhs2;
      ASTERIA_TEST_CHECK(lhs2.get_allocator().id() == 2);
      check_contents(lhs2, "new-content", 11);
      check_contents(rhs2, "new-content", 11);

      // Move assignment with equal allocators exchanges buffers.
      test_buffer a(test_alloc(4));
      a.puts("aaa");
      test_buffer b(test_alloc(4));
      b.puts("bbbb");
      a = move(b);
      ASTERIA_TEST_CHECK(a.get_allocator().id() == 4);
      check_contents(a, "bbbb", 4);
      check_contents(b, "aaa", 3);
      ASTERIA_TEST_CHECK(b.get_allocator().id() == 4);

      // Move assignment with unequal allocators copies contents.
      test_buffer c(test_alloc(5));
      c.puts("ccc");
      test_buffer d(test_alloc(6));
      d.puts("dddd");
      c = move(d);
      ASTERIA_TEST_CHECK(c.get_allocator().id() == 5);
      check_contents(c, "dddd", 4);
      check_contents(d, "dddd", 4);
      ASTERIA_TEST_CHECK(d.get_allocator().id() == 6);

      // Swap.
      test_buffer s1(test_alloc(7));
      s1.puts("one");
      test_buffer s2(test_alloc(7));
      s2.puts("two");
      s1.swap(s2);
      check_contents(s1, "two", 3);
      check_contents(s2, "one", 3);
      swap(s1, s2);
      check_contents(s1, "one", 3);
      check_contents(s2, "two", 3);
      ASTERIA_TEST_CHECK(s1.get_allocator().id() == 7);
      ASTERIA_TEST_CHECK(s2.get_allocator().id() == 7);
    }

    check_no_leaks();
  }

static void
test_capacity_and_io()
  {
    alloc_state::reset();

    {
      test_buffer buf(test_alloc(1));

      buf.putc('a');
      ASTERIA_TEST_CHECK(buf.size() == 1);
      buf.puts("bc");
      ASTERIA_TEST_CHECK(buf.size() == 3);
      buf.putn(size_t(2), 'x');
      ASTERIA_TEST_CHECK(buf.size() == 5);
      static constexpr char tail[] = "YZ";
      buf.putn(tail, 2);
      check_contents(buf, "abcxxYZ", 7);

      // Zero-length writes.
      buf.putn("", 0);
      buf.putn(size_t(0), 'q');
      buf.puts("");
      check_contents(buf, "abcxxYZ", 7);

      // Capacity and reserve.
      auto cap_after = buf.capacity_after_end();
      ASTERIA_TEST_CHECK(cap_after > 0);
      auto allocs = alloc_total_allocs;
      auto ret = buf.reserve_after_end(0);
      ASTERIA_TEST_CHECK(ret == cap_after);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
      ret = buf.reserve_after_end(cap_after / 2);
      ASTERIA_TEST_CHECK(ret == cap_after);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);

      ret = buf.reserve_after_end(cap_after + 100);
      ASTERIA_TEST_CHECK(ret >= cap_after + 100);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
      check_contents(buf, "abcxxYZ", 7);

      // Mutable pointers.
      ASTERIA_TEST_CHECK(buf.mut_data() == buf.mut_begin());
      ASTERIA_TEST_CHECK(buf.mut_end() - buf.mut_begin()
                         == static_cast<test_buffer::difference_type>(buf.size()));
      buf.mut_data()[0] = 'A';
      buf.mut_begin()[3] = 'W';
      buf.mut_end()[0] = '!';
      ASTERIA_TEST_CHECK(buf.size() == 7);
      buf.accept(1);
      check_contents(buf, "AbcWxYZ!", 8);
      buf.unaccept(1);
      check_contents(buf, "AbcWxYZ", 7);
      buf.unaccept(0);
      buf.accept(0);
      check_contents(buf, "AbcWxYZ", 7);

      // Reserve, write and accept.
      buf.reserve_after_end(3);
      char* ptr = buf.mut_end();
      ptr[0] = '1';
      ptr[1] = '2';
      ptr[2] = '3';
      buf.accept(3);
      check_contents(buf, "AbcWxYZ123", 10);
      buf.unaccept(3);
      check_contents(buf, "AbcWxYZ", 7);

      // Discard.
      buf.discard(2);
      check_contents(buf, "cWxYZ", 5);
      ASTERIA_TEST_CHECK(buf.data() == buf.begin());
      buf.discard(0);
      check_contents(buf, "cWxYZ", 5);
      buf.discard(5);
      ASTERIA_TEST_CHECK(buf.empty());
      ASTERIA_TEST_CHECK(buf.size() == 0);
      ASTERIA_TEST_CHECK(buf.begin() == buf.end());
      buf.puts("new");
      check_contents(buf, "new", 3);

      // Clear.
      auto cap_before_clear = buf.capacity_after_end();
      buf.clear();
      ASTERIA_TEST_CHECK(buf.empty());
      ASTERIA_TEST_CHECK(buf.size() == 0);
      ASTERIA_TEST_CHECK(buf.capacity_after_end() >= cap_before_clear);
      check_contents(buf, "", 0);
      buf.puts("again");
      check_contents(buf, "again", 5);
    }

    {
      // Compaction without reallocation.
      test_buffer buf(test_alloc(2));
      buf.puts("abcdef");
      buf.discard(2);
      check_contents(buf, "cdef", 4);

      const char* old_data = buf.data();
      auto cap_after = buf.capacity_after_end();
      auto allocs = alloc_total_allocs;
      auto nbump = cap_after + 1;
      auto ret = buf.reserve_after_end(nbump);
      ASTERIA_TEST_CHECK(ret >= nbump);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs);
      check_contents(buf, "cdef", 4);
      ASTERIA_TEST_CHECK(buf.data() + 2 == old_data);

      // Reallocation.
      cap_after = buf.capacity_after_end();
      allocs = alloc_total_allocs;
      nbump = cap_after + 1;
      ret = buf.reserve_after_end(nbump);
      ASTERIA_TEST_CHECK(ret >= nbump);
      ASTERIA_TEST_CHECK(alloc_total_allocs == allocs + 1);
      check_contents(buf, "cdef", 4);
    }

    {
      // Peek and get.
      test_buffer buf(test_alloc(3));
      buf.puts("0123456789");

      char dest[16] = { };
      ASTERIA_TEST_CHECK(buf.peekn(dest, 4) == 4);
      ASTERIA_TEST_CHECK(::std::memcmp(dest, "0123", 4) == 0);
      ASTERIA_TEST_CHECK(buf.size() == 10);
      ASTERIA_TEST_CHECK(buf.peekn(dest, 16) == 10);
      ASTERIA_TEST_CHECK(::std::memcmp(dest, "0123456789", 10) == 0);
      ASTERIA_TEST_CHECK(buf.peekn(dest, 0) == 0);
      ASTERIA_TEST_CHECK(buf.peekn(nullptr, 0) == 0);

      ASTERIA_TEST_CHECK(buf.getn(dest, 4) == 4);
      ASTERIA_TEST_CHECK(::std::memcmp(dest, "0123", 4) == 0);
      check_contents(buf, "456789", 6);
      ASTERIA_TEST_CHECK(buf.getn(dest, 16) == 6);
      ASTERIA_TEST_CHECK(::std::memcmp(dest, "456789", 6) == 0);
      ASTERIA_TEST_CHECK(buf.empty());
      ASTERIA_TEST_CHECK(buf.getn(dest, 1) == 0);
      ASTERIA_TEST_CHECK(buf.getn(nullptr, 0) == 0);

      // Peek/get characters, including a high-bit byte.
      buf.puts("A");
      buf.putc(static_cast<char>(0xFF));
      buf.puts("Z");
      ASTERIA_TEST_CHECK(buf.peekc() == 'A');
      ASTERIA_TEST_CHECK(buf.getc() == 'A');
      ASTERIA_TEST_CHECK(buf.peekc() == 0xFF);
      ASTERIA_TEST_CHECK(buf.getc() == 0xFF);
      ASTERIA_TEST_CHECK(buf.peekc() == 'Z');
      ASTERIA_TEST_CHECK(buf.getc() == 'Z');
      ASTERIA_TEST_CHECK(buf.peekc() == -1);
      ASTERIA_TEST_CHECK(buf.getc() == -1);
    }

    check_no_leaks();
  }

static void
test_exception_safety()
  {
    alloc_state::reset();

    // Allocation failure on an empty buffer.
    for(size_t n = 0;  n != 3;  ++ n) {
      test_buffer buf(test_alloc(1));
      alloc_state::fail_after(n);
      bool succeeded = false;
      try {
        buf.putc('x');
        alloc_state::dont_fail();
        succeeded = true;
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      if(succeeded)
        check_contents(buf, "x", 1);
      else
        ASTERIA_TEST_CHECK(buf.empty());
    }

    // Allocation failure when growing a non-empty buffer.
    char big[large_size];
    ::std::memset(big, 'z', sizeof(big));
    for(size_t n = 0;  n != 3;  ++ n) {
      test_buffer buf(test_alloc(2));
      buf.puts("hello");
      alloc_state::fail_after(n);
      try {
        buf.putn(big, sizeof(big));
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(buf.size() == sizeof(big) + 5);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        check_contents(buf, "hello", 5);
      }
      alloc_state::dont_fail();
    }

    // Allocation failure during copy construction.
    for(size_t n = 0;  n != 2;  ++ n) {
      test_buffer src(test_alloc(3));
      src.puts("copy-source");
      alloc_state::fail_after(n);
      try {
        test_buffer copy(src);
        alloc_state::dont_fail();
        check_contents(copy, "copy-source", 11);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      check_contents(src, "copy-source", 11);
    }

    // Allocation failure during move construction with an unequal allocator.
    for(size_t n = 0;  n != 2;  ++ n) {
      test_buffer src(test_alloc(4));
      src.puts("move-source");
      alloc_state::fail_after(n);
      try {
        test_buffer dst(move(src), test_alloc(5));
        alloc_state::dont_fail();
        check_contents(dst, "move-source", 11);
        check_contents(src, "move-source", 11);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        check_contents(src, "move-source", 11);
      }
      alloc_state::dont_fail();
    }

    // Allocation failure during copy assignment with unequal allocators.
    char big2[large_size];
    ::std::memset(big2, 'q', sizeof(big2));
    for(size_t n = 0;  n != 2;  ++ n) {
      test_buffer src(test_alloc(6));
      src.putn(big2, sizeof(big2));
      test_buffer dst(test_alloc(7));
      dst.puts("old");
      alloc_state::fail_after(n);
      try {
        dst = src;
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(dst.size() == sizeof(big2));
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(dst.empty());
      }
      alloc_state::dont_fail();
      ASTERIA_TEST_CHECK(dst.get_allocator().id() == 7);
      ASTERIA_TEST_CHECK(src.size() == sizeof(big2));
    }

    // Allocation failure during explicit reserve.
    for(size_t n = 0;  n != 2;  ++ n) {
      test_buffer buf(test_alloc(8));
      buf.puts("stable");
      auto cap_after = buf.capacity_after_end();
      alloc_state::fail_after(n);
      try {
        buf.reserve_after_end(cap_after + large_size);
        alloc_state::dont_fail();
        ASTERIA_TEST_CHECK(buf.capacity_after_end() >= large_size);
      }
      catch(::std::bad_alloc&) {
        alloc_state::dont_fail();
      }
      alloc_state::dont_fail();
      check_contents(buf, "stable", 6);
    }

    // Arithmetic overflow is reported as `length_error`.
    {
      test_buffer buf;
      buf.putc('x');
      ASTERIA_TEST_CHECK_CATCH(
          buf.reserve_after_end(static_cast<test_buffer::size_type>(-1)));
      check_contents(buf, "x", 1);
    }

    check_no_leaks();
  }

}  // namespace

int
main()
  {
    test_construction_and_assignment();
    test_capacity_and_io();
    test_exception_safety();
  }
