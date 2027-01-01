// This file is part of Asteria.
// Copyright (C) 2018-2027 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/simple_script.hpp"
#include <cstdio>
#include <unistd.h>
using namespace ::asteria;

static
cow_string
do_read_file(const char* path)
  {
    cow_string data;
    ::FILE* fp = ::fopen(path, "rb");
    if(!fp)
      return data;

    char buf[4096];
    size_t n;
    while((n = ::fread(buf, 1, sizeof(buf), fp)) != 0)
      data.append(buf, n);

    ::fclose(fp);
    return data;
  }

static
void
do_write_file(const char* path, const char* text)
  {
    ::FILE* fp = ::fopen(path, "wb");
    ASTERIA_TEST_CHECK(fp != nullptr);
    ::fputs(text, fp);
    ::fclose(fp);
  }

int main()
  {
    char base[64];
    ::sprintf(base, ".io-test_%ld", static_cast<long>(::getpid()));

    char in1[80], in2[80], out1[80], out2[80];
    ::sprintf(in1, "%s.in1", base);
    ::sprintf(in2, "%s.in2", base);
    ::sprintf(out1, "%s.out1", base);
    ::sprintf(out2, "%s.out2", base);

    do_write_file(in1, "Hello\nworld\n");
    do_write_file(in2, "abcdef");

    const int saved_stdout = ::dup(STDOUT_FILENO);
    ASTERIA_TEST_CHECK(saved_stdout >= 0);

    // Wide-oriented input.
    ASTERIA_TEST_CHECK(::freopen(in1, "rb", stdin) != nullptr);
    {
      Simple_Script code;
      code.reload_string(
        &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        assert std.io.getc() == 72;
        assert std.io.getln() == "ello";
        assert std.io.getln() == "world";
        assert std.io.getln() == null;
        assert std.io.getc() == null;

///////////////////////////////////////////////////////////////////////////////
        )__");
      code.execute();
    }

    // Narrow-oriented input.
    ASTERIA_TEST_CHECK(::freopen(in2, "rb", stdin) != nullptr);
    {
      Simple_Script code;
      code.reload_string(
        &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        assert std.io.read(3) == "abc";
        assert std.io.read() == "def";
        assert std.io.read() == null;
        assert std.io.read(100) == null;

///////////////////////////////////////////////////////////////////////////////
        )__");
      code.execute();
    }

    // Wide-oriented output.
    ASTERIA_TEST_CHECK(::freopen(out1, "wb", stdout) != nullptr);
    {
      Simple_Script code;
      code.reload_string(
        &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        assert std.io.putc(65) == 1;
        assert std.io.putc("AB") == 2;
        assert std.io.putc("") == 0;
        assert std.io.putln("xy") == 3;
        assert std.io.putf("$1-$2", "a", 12) == 4;
        assert std.io.putfln("$1", "z") == 2;
        std.io.flush();
        assert catch( std.io.putc(-1) ) != null;
        assert catch( std.io.putc(0x110000) ) != null;
        assert catch( std.io.putc(0xD800) ) != null;
        assert catch( std.io.putc("\xFF") ) != null;
        assert catch( std.io.putln("\xFF") ) != null;
        assert catch( std.io.putf("$") ) != null;
        assert catch( std.io.putfln("${") ) != null;

///////////////////////////////////////////////////////////////////////////////
        )__");
      code.execute();
    }
    ::fflush(stdout);
    ASTERIA_TEST_CHECK(do_read_file(out1) == cow_string("AABxy\na-12z\n"));

    // Narrow-oriented output.
    ASTERIA_TEST_CHECK(::freopen(out2, "wb", stdout) != nullptr);
    {
      Simple_Script code;
      code.reload_string(
        &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        std.io.write("hello");
        std.io.write("");
        std.io.write("\x00binary\xFF");
        std.io.flush();
        assert catch( std.io.write(42) ) != null;

///////////////////////////////////////////////////////////////////////////////
        )__");
      code.execute();
    }
    ::fflush(stdout);
    ASTERIA_TEST_CHECK(do_read_file(out2) == cow_string("hello\0binary\xFF", 13));

    // Restore stdout.
    ::fflush(stdout);
    ::dup2(saved_stdout, STDOUT_FILENO);
    ::close(saved_stdout);

    // Clean up.
    ::unlink(in1);
    ::unlink(in2);
    ::unlink(out1);
    ::unlink(out2);
  }
