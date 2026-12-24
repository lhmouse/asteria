// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/rocket/ascii_numput.hpp"
#include "../asteria/rocket/ascii_numget.hpp"
#include <float.h>
#include <math.h>
using namespace ::asteria;

static int
parse_exponent(const ascii_numput& nump)
  {
    // Binary and hexadecimal formats use `p` as the delimiter, whereas
    // decimal format uses `e`. Special values have no exponent field.
    const char* p = nump.begin();
    char delim = 'e';
    if((p != nump.end()) && (*p == '-'))
      p ++;
    if((p + 1 < nump.end()) && (p[0] == '0') && ((p[1] == 'b') || (p[1] == 'x')))
      delim = 'p';
    for(; p != nump.end(); ++p)
      if(*p == delim)
        return static_cast<int>(::strtol(p + 1, nullptr, 10));
    return 0;
  }

static void
check_power_of_two(double value)
  {
    ascii_numput nump;
    ascii_numget numg;
    char* eptr;
    double t;

    nump.put_DD(value);
    ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
    ASTERIA_TEST_CHECK(eptr == nump.end());
    numg.get(t, nump.begin(), nump.size());
    ASTERIA_TEST_CHECK(t == value);

    nump.put_DED(value);
    ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
    ASTERIA_TEST_CHECK(eptr == nump.end());
    numg.get(t, nump.begin(), nump.size());
    ASTERIA_TEST_CHECK(t == value);
  }

int main()
  {
    // The minimal rounding interval width is 10 units of the last digit.
    {
      ascii_numput nump0;
      nump0.put_DD(0x1.fffffffffffffp-971);
      ASTERIA_TEST_CHECK(::strcmp(nump0.data(), "1.0020841800044863e-292") == 0);
      nump0.put_DED(0x1.fffffffffffffp-971);
      ASTERIA_TEST_CHECK(::strcmp(nump0.data(), "1.0020841800044863e-292") == 0);
    }

    // The spacing of binary floating-point numbers is halved below an exact
    // power of two, so the lower rounding boundary is not symmetric. Every
    // power of two must round-trip.
    for(int e = -1074; e <= 1023; ++ e)
      check_power_of_two(::ldexp(1.0, e));

    ascii_numput nump;
    ascii_numget numg;
    char* eptr;
    double value, t;

    // go up to infinity
    value = 1234567890123456789.0;

    for(;;) {
      // decimal plain
      nump.put_DD(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // decimal scientific
      nump.put_DED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex plain
      nump.put_XD(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex scientific
      nump.put_XED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary plain
      nump.put_BD(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary scientific
      nump.put_BED(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      if(value == HUGE_VAL)
        break;

      value *= 11;
    }

    // go down to zero
    value = -1234567890123456789.0;

    for(;;) {
      // decimal plain
      nump.put_DD(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // decimal scientific
      nump.put_DED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex plain
      nump.put_XD(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex scientific
      nump.put_XED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary plain
      nump.put_BD(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary scientific
      nump.put_BED(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      if(value == 0)
        break;

      value /= 11;
    }
  }
