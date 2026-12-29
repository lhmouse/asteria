// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/simple_script.hpp"
using namespace ::asteria;

int main()
  {
    Simple_Script code;
    code.reload_string(
      &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        const trailer = "\x00\x00\xff\xff";

        // https://datatracker.ietf.org/doc/html/rfc7692#section-7.2.3.2
        // 7.2.3.2.  Sharing LZ77 Sliding Window
        var defl = std.zlib.Deflator("raw");
        var infl = std.zlib.Inflator("raw");

        defl.update("Hello");
        defl.flush();
        assert defl.output == "\xf2\x48\xcd\xc9\xc9\x07\x00" + trailer;
        infl.update(defl.output);
        infl.flush();
        assert infl.output == "Hello";

        defl.output = "";
        defl.update("Hello");
        defl.flush();
        assert defl.output == "\xf2\x00\x11\x00\x00" + trailer;
        infl.update(defl.output);
        infl.flush();
        assert infl.output == "HelloHello";

        // https://datatracker.ietf.org/doc/html/rfc7692#section-7.2.3.3
        // 7.2.3.3.  Using a DEFLATE Block with No Compression
        var defl = std.zlib.Deflator("raw", 0);
        var infl = std.zlib.Inflator("raw");

        defl.update("Hello");
        defl.flush();
        assert defl.output == "\x00\x05\x00\xfa\xff\x48\x65\x6c\x6c\x6f\x00" + trailer;
        infl.update(defl.output);
        infl.flush();
        assert infl.output == "Hello";

        // https://datatracker.ietf.org/doc/html/rfc7692#section-7.2.3.5
        // 7.2.3.5.  Two DEFLATE Blocks in One Message
        var defl = std.zlib.Deflator("raw");
        var infl = std.zlib.Inflator("raw");

        defl.update("He");
        defl.flush();
        defl.update("llo");
        defl.flush();
        assert defl.output == "\xf2\x48\x05\x00\x00\x00\xff\xff\xca\xc9\xc9\x07\x00" + trailer;
        infl.update(defl.output);
        infl.flush();
        assert infl.output == "Hello";

        assert std.zlib.inflate(std.zlib.deflate("hello hello hello")) == "hello hello hello";
        assert std.zlib.inflate(std.zlib.deflate("")) == "";
        assert std.zlib.inflate(std.zlib.deflate("abc", 0)) == "abc";
        assert std.zlib.inflate(std.zlib.deflate("abc", 9)) == "abc";
        assert std.zlib.inflate(std.zlib.deflate("abc", 99)) == "abc";
        assert std.string.hex_encode(std.string.slice(std.zlib.gzip("x"), 0, 2)) == "1F8B";
        assert std.zlib.gunzip(std.zlib.gzip("hello")) == "hello";
        assert std.zlib.gunzip(std.zlib.gzip("")) == "";
        assert std.zlib.gunzip(std.zlib.gzip("hello", 0)) == "hello";
        assert std.zlib.gunzip(std.zlib.gzip("hello", 9)) == "hello";
        assert catch( std.zlib.deflate("x", -1) ) != null;
        assert catch( std.zlib.gzip("x", -1) ) != null;
        assert catch( std.zlib.inflate("\xFF\xFF") ) != null;
        assert catch( std.zlib.inflate(std.zlib.gzip("x")) ) != null;
        assert catch( std.zlib.gunzip(std.zlib.deflate("x")) ) != null;
        assert catch( std.zlib.Deflator("bogus") ) != null;
        assert catch( std.zlib.Inflator("bogus") ) != null;
        assert catch( std.zlib.Deflator("deflate", -1) ) != null;

        var dl = std.zlib.Deflator("deflate");
        dl.update("hi");
        var done = dl.finish();
        assert dl.output == done;
        var il = std.zlib.Inflator("deflate");
        il.update(done);
        il.flush();
        assert il.output == "hi";
        dl.output = "";
        dl.clear();
        dl.update("bye");
        var done2 = dl.finish();
        il.output = "";
        il.clear();
        il.update(done2);
        il.finish();
        assert il.output == "bye";

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
