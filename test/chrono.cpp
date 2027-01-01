// This file is part of Asteria.
// Copyright (C) 2018-2027 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/simple_script.hpp"
using namespace ::asteria;

int main()
  {
    Simple_Script code;
    code.reload_string(
      &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        assert std.chrono.format(std.numeric.integer_min) == "0000-01-01 00:00:00 UTC";  // min
        assert std.chrono.format(std.numeric.integer_max) == "9999-01-01 00:00:00 UTC";  // max
        assert std.chrono.format(0, 0) == "1970-01-01 00:00:00 UTC";

        assert std.chrono.format_ms(std.numeric.integer_min) == "0000-01-01 00:00:00.000 UTC";  // min
        assert std.chrono.format_ms(std.numeric.integer_max) == "9999-01-01 00:00:00.000 UTC";  // max
        assert std.chrono.format_ms(0, 0) == "1970-01-01 00:00:00.000 UTC";

        assert std.chrono.parse("0000-01-01 00:00:00 UTC") == std.numeric.integer_min;
        assert std.chrono.parse("9999-01-01 00:00:00 UTC") == std.numeric.integer_max;

        var now = std.chrono.now();
        assert now > 0;
        std.io.putfln("now ---> $1", now);

        var now_str_utc = std.chrono.format_ms(now, 0);
        std.io.putfln("now_str_utc ---> $1", now_str_utc);
        assert std.chrono.parse(now_str_utc) == now;

        var now_str_local = std.chrono.format_ms(now);
        std.io.putfln("now_str_local ---> $1", now_str_local);
        assert std.chrono.parse(now_str_local) == now;

        var utc_off = std.chrono.parse(now_str_utc >> 4) - now;  // remove " UTC"
        std.io.putfln("utc_off ---> $1", utc_off);

        var t = 631152000000;  // 1990-01-01 00:00:00 UTC
        for(var i = 0;  i < 365 * 500;  ++i) {
          t += 86345`678;
          assert std.chrono.parse(std.chrono.format_ms(t)) == t;
        }

        assert std.chrono.format(0, 480) == "1970-01-01 08:00:00 +0800";
        assert std.chrono.format(0, -300) == "1969-12-31 19:00:00 -0500";
        assert std.chrono.format_ms(0, 480) == "1970-01-01 08:00:00.000 +0800";
        assert std.chrono.format_ms(123, 0) == "1970-01-01 00:00:00.123 UTC";
        assert std.chrono.format(123, 0) == "1970-01-01 00:00:00 UTC";
        assert std.chrono.format(-1, 0) == "0000-01-01 00:00:00 UTC";
        assert std.chrono.format_ms(-1, 0) == "0000-01-01 00:00:00.000 UTC";
        assert catch( std.chrono.format(0, 1440) ) != null;
        assert catch( std.chrono.format(0, -1440) ) != null;
        assert catch( std.chrono.format_ms(0, 1440) ) != null;
        assert catch( std.chrono.format_ms(0, -1440) ) != null;

        assert std.chrono.parse(" 1970-01-01 00:00:00 UTC ") == 0;
        assert std.chrono.parse("1970-01-01 00:00:00 GMT") == 0;
        assert std.chrono.parse("1970-01-01 08:00:00 +0800") == 0;
        assert std.chrono.parse("1970-01-01 00:00:00 -0500") == 18000000;
        assert std.chrono.parse("1970-01-01 00:00:00.5 UTC") == 500;
        assert std.chrono.parse("1970-01-01 00:00:00.05 UTC") == 50;
        assert std.chrono.parse("1970-01-01 00:00:00.005 UTC") == 5;
        assert std.chrono.parse("1970-01-01 00:00:00.123456 UTC") == 123;
        assert catch( std.chrono.parse("") ) != null;
        assert catch( std.chrono.parse("1970-1-1 00:00:00 UTC") ) != null;
        assert catch( std.chrono.parse("1970-01-01 00:00:00 XYZ") ) != null;

        var hires1 = std.chrono.hires_now();
        var hires2 = std.chrono.hires_now();
        assert typeof hires1 == "real";
        assert hires1 > 0;
        assert hires2 >= hires1;
        var steady1 = std.chrono.steady_now();
        var steady2 = std.chrono.steady_now();
        assert typeof steady1 == "integer";
        assert steady1 > 0;
        assert steady2 >= steady1;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
