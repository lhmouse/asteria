// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/rocket/ascii_numput.hpp"
#include "../asteria/rocket/ascii_numget.hpp"
#include <float.h>
#include <math.h>
#include <limits>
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

static const struct {
  float input;
  const char* expected;
  int exp;
} cases[] = {
    // Values whose decimal exponent is one more than floor(E*log10(2)).
    // An incorrect multiplier index used to produce a longer result.
    {0x1.aa1a38p-100f, "1.3130294e-30", -30},
    {-0x1.aa1a38p-100f, "-1.3130294e-30", -30},
    {0x1.ca3b4ap-67f, "1.2129289e-20", -20},
    {0x1.b739dcp+109f, "1.1135702e+33", 33},
    {0x1.f8e78p+79f, "1.1921716e+24", 24},
    {-0x1.b2e8fcp+6f, "-1.0872752e+02", 2},
    // Small rounding intervals exercise the `u0 == 1` path.
    {0x1.dbcd48p-54f, "1.03173087e-16", -16},
    {0x1.3c1a6ep-50f, "1.0967034e-15", -15},
    // Extremes and subnormals.
    {std::numeric_limits<float>::max(), "3.4028235e+38", 38},
    {std::numeric_limits<float>::min(), "1.1754944e-38", -38},
    {std::numeric_limits<float>::denorm_min(), "1.4012985e-45", -45},
};

int main()
  {
    for(const auto& r : cases) {
      ascii_numput nump;
      nump.put_DEF(r.input);
      ASTERIA_TEST_CHECK(::strcmp(nump.data(), r.expected) == 0);
      ASTERIA_TEST_CHECK(nump.exponent() == r.exp);
    }

    {
      ascii_numput nump;
      nump.put_DF(-0x1.b2e8fcp+6f);
      ASTERIA_TEST_CHECK(::strcmp(nump.data(), "-108.72752") == 0);
      ASTERIA_TEST_CHECK(nump.exponent() == 0);
      nump.put_DF(0x1.dbcd48p-54f);
      ASTERIA_TEST_CHECK(::strcmp(nump.data(), "1.03173087e-16") == 0);
      ASTERIA_TEST_CHECK(nump.exponent() == -16);
    }

    ascii_numput nump;
    ascii_numget numg;
    char* eptr;
    float value, t;

    // go up to infinity
    value = 1234567890123456789.0f;

    for(;;) {
      // decimal plain
      nump.put_DF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // decimal scientific
      nump.put_DEF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex plain
      nump.put_XF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex scientific
      nump.put_XEF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary plain
      nump.put_BF(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary scientific
      nump.put_BEF(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      if(value == HUGE_VALF)
        break;

      value *= 11;
    }

    // go down to zero
    value = -1234567890123456789.0f;

    for(;;) {
      // decimal plain
      nump.put_DF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // decimal scientific
      nump.put_DEF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex plain
      nump.put_XF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // hex scientific
      nump.put_XEF(value);
      ASTERIA_TEST_CHECK(::strtof(nump.begin(), &eptr) == value);
      ASTERIA_TEST_CHECK(eptr == nump.end());
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary plain
      nump.put_BF(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      // binary scientific
      nump.put_BEF(value);
      ASTERIA_TEST_CHECK(nump.exponent() == parse_exponent(nump));
      numg.get(t, nump.begin(), nump.size());
      ASTERIA_TEST_CHECK(t == value);

      if(value == 0)
        break;

      value /= 11;
    }
  }
