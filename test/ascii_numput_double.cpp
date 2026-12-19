// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/rocket/ascii_numput.hpp"
#include "../asteria/rocket/ascii_numget.hpp"
#include <float.h>
#include <math.h>
using namespace ::asteria;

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
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // decimal scientific
      nump.put_DED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex plain
      nump.put_XD(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex scientific
      nump.put_XED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary plain
      nump.put_XD(value);
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary scientific
      nump.put_XED(value);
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
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // decimal scientific
      nump.put_DED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex plain
      nump.put_XD(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex scientific
      nump.put_XED(value);
      ASTERIA_TEST_CHECK(::strtod(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary plain
      nump.put_XD(value);
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary scientific
      nump.put_XED(value);
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      if(value == 0)
        break;

      value /= 11;
    }
  }
