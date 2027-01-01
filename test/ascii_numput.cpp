// This file is part of Asteria.
// Copyright (C) 2018-2027 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/rocket/ascii_numput.hpp"
#include <float.h>
#include <math.h>
using namespace ::asteria;

static const struct {
  double input;
  const char* expected;
  int exp;
} cases[] = {
    // https://github.com/vitaut/zmij/blob/main/zmij-test.cc
    {6.62607015e-34, "6.62607015e-34", -34},
    {0, "0", 0},
    {-0.0, "-0", 0},
    {std::numeric_limits<double>::infinity(), "infinity", 0},
    {-std::numeric_limits<double>::infinity(), "-infinity", 0},
    {-4.932096661796888e-226, "-4.932096661796888e-226", -226},
    {3.439070283483335e+35, "3.439070283483335e+35", 35},
    {6.606854224493745e-17, "6.606854224493745e-17", -17},
    {6.079537928711555e+61, "6.079537928711555e+61", 61},
    // Rounding to shortest across decimal digit boundaries.
    {0x1.edcc1206967cep-543, "6.6991695297019355e-164", -164},
    {-0x1.46c04d9ff7cf6p+582, "-2.0203875408674627e+175", 175},
    {-0x1.466daa3248175p-396, "-7.90077436471302e-120", -120},
    // Exponent boundaries and extremes.
    {0x1p-485, "1.0010415475915505e-146", -146},
    {0x1p+485, "9.989595361011175e+145", 145},
    {std::numeric_limits<double>::max(), "1.7976931348623157e+308", 308},
    {std::numeric_limits<double>::min(), "2.2250738585072014e-308", -308},
    {std::numeric_limits<double>::denorm_min(), "4.940656458412465e-324", -324},
    // The rounding interval is asymmetric below exact powers of two.
    {0x1p-44, "5.684341886080802e-14", -14},
    {-0x1p-44, "-5.684341886080802e-14", -14},
    {0x1p-500, "3.054936363499605e-151", -151},
    {0x1p+500, "3.273390607896142e+150", 150},
    {0x1p-1019, "1.7800590868057612e-307", -307},
    {0x1p+1023, "8.98846567431158e+307", 307},
};

int main()
  {
    // A default-constructed object has no exponent.
    ascii_numput np0;
    ASTERIA_TEST_CHECK(np0.exponent() == 0);

    for(const auto& r : cases) {
      ::printf("---------------> checking: %.17g\n", r.input);
      ::printf("--------------->   exp: %s\n", r.expected);

      ascii_numput nump;
      nump.put_DD(r.input);
      ::printf("--------------->   got: %s\n", nump.data());
      ASTERIA_TEST_CHECK(::strcmp(nump.data(), r.expected) == 0);
      ASTERIA_TEST_CHECK(nump.exponent() == r.exp);
    }

    for(int i = -9999; i <= 9999; ++i) {
      char expected[32];
      ::sprintf(expected, "%d", i);
      ascii_numput nump;
      nump.put_DI(i);
      ASTERIA_TEST_CHECK(::strcmp(nump.data(), expected) == 0);
    }

    ascii_numput np1;
    np1.set_radix_point('^');
    np1.put_DD(123456789012345678.9);
    ASTERIA_TEST_CHECK(::strcmp(np1.data(), "1^2345678901234568e+17") == 0);
    ASTERIA_TEST_CHECK(np1.exponent() == 17);
    np1.put_DD(0.1234567890123456789);
    ASTERIA_TEST_CHECK(::strcmp(np1.data(), "0^12345678901234568") == 0);
    ASTERIA_TEST_CHECK(np1.exponent() == 0);
    np1.put_DD(0.00000000000000000001234567890123456789);
    ASTERIA_TEST_CHECK(::strcmp(np1.data(), "1^2345678901234569e-20") == 0);
    ASTERIA_TEST_CHECK(np1.exponent() == -20);
    np1.clear();
    ASTERIA_TEST_CHECK(np1.exponent() == 0);

    // Check binary and hexadecimal formats.
    {
      ascii_numput np2;
      np2.put_BD(0.5);  // plain
      ASTERIA_TEST_CHECK(np2.exponent() == 0);
      np2.put_BED(0.5);
      ASTERIA_TEST_CHECK(np2.exponent() == -1);
      np2.put_BED(1.0);
      ASTERIA_TEST_CHECK(np2.exponent() == 0);
      np2.put_BD(0x1p+60);
      ASTERIA_TEST_CHECK(np2.exponent() == 60);
      np2.put_XD(0x1p+60);
      ASTERIA_TEST_CHECK(np2.exponent() == 60);
      np2.put_XED(0x1p+60);
      ASTERIA_TEST_CHECK(np2.exponent() == 60);
      np2.put_BEF(0.5f);
      ASTERIA_TEST_CHECK(np2.exponent() == -1);
      np2.put_XEF(0.5f);
      ASTERIA_TEST_CHECK(np2.exponent() == -4);
      np2.put_DEF(0.5f);
      ASTERIA_TEST_CHECK(np2.exponent() == -1);
    }

    // Maximum precision and maximum length in binary.
    {
      ascii_numput np4;
      np4.set_radix_point('^');

      np4.put_BU(::std::numeric_limits<uint64_t>::max(), 64);
      ASTERIA_TEST_CHECK(np4.size() == 66);
      ASTERIA_TEST_CHECK(np4.exponent() == 0);
      ASTERIA_TEST_CHECK(np4.radix_point() == '^');
      ASTERIA_TEST_CHECK(::strcmp(np4.data(),
          "0b"
          "11111111" "11111111" "11111111" "11111111"
          "11111111" "11111111" "11111111" "11111111") == 0);

      np4.put_BI(::std::numeric_limits<int64_t>::min(), 64);
      ASTERIA_TEST_CHECK(np4.size() == 67);
      ASTERIA_TEST_CHECK(np4.exponent() == 0);
      ASTERIA_TEST_CHECK(np4.radix_point() == '^');
      ASTERIA_TEST_CHECK(::strcmp(np4.data(),
          "-0b10000000"
          "00000000" "00000000" "00000000" "00000000"
          "00000000" "00000000" "00000000") == 0);

      // A shorter value with maximum precision pads with leading zeroes;
      // the chunked stores must not cross the reserved boundaries.
      np4.put_BU(100, 64);
      ASTERIA_TEST_CHECK(np4.size() == 66);
      ASTERIA_TEST_CHECK(np4.exponent() == 0);
      ASTERIA_TEST_CHECK(np4.radix_point() == '^');
      ASTERIA_TEST_CHECK(::strcmp(np4.data(),
          "0b"
          "00000000" "00000000" "00000000" "00000000"
          "00000000" "00000000" "00000000"
          "01100100") == 0);
    }

    // Reusing an object for a value whose formatted string has no exponent
    // field must clear the previous exponent.
    {
      ascii_numput np3;
      np3.put_DD(1e+100);
      ASTERIA_TEST_CHECK(np3.exponent() == 100);
      np3.put_DD(12345.0);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_DI(-42);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_DU(7);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_XU(0x1234);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_BU(0x1234);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_XI(-0x1234);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_BI(-0x1234);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_TB(true);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_XP(nullptr);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_BD(0.5);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_DD(0.0);
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_DD(std::numeric_limits<double>::infinity());
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
      np3.put_DD(1e+100);
      np3.put_DD(std::numeric_limits<double>::quiet_NaN());
      ASTERIA_TEST_CHECK(np3.exponent() == 0);
    }
  }
