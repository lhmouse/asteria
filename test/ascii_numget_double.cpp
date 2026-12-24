// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/rocket/ascii_numget.hpp"
#include <float.h>
#include <math.h>
using namespace ::asteria;

struct
  {
    double value;
    const char text[72];
    bool overflowed;
    bool underflowed;
    bool inexact;
  }
constexpr cases[] =
  {
    { HUGE_VAL,  "0x1p1024",                   1, 0, 0 },  // overflowing, inf
    { HUGE_VAL,  "1.79769313486231591e+308",   1, 0, 1 },  // overflowing, inf
    { HUGE_VAL,  "0xf.ffffffffffffcp+1020",    1, 0, 1 },  // overflowing, inf
    { HUGE_VAL,  "1.79769313486231581e+308",   1, 0, 1 },  // overflowing, inf
    { DBL_MAX,   "0xf.ffffffffffffap+1020",    0, 0, 1 },  // truncated, max
    { DBL_MAX,   "1.79769313486231576e+308",   0, 0, 1 },  // truncated, max
    { DBL_MAX,   "0x1.fffffffffffffp+1023",    0, 0, 0 },  // exact, max
    { DBL_MAX,   "1.79769313486231571e+308",   0, 0, 1 },  // exact, max
    { 0x1p127,   "0x1p127",                    0, 0, 0 },  // exact, normal
    { 0x1p127,   "1.701411834604692320e+38",   0, 0, 1 },  // exact, normal
    { 1.2578125, "0xa.1p-3",                   0, 0, 0 },  // exact, normal
    { 1.2578125, "1.2578125",                  0, 0, 0 },  // exact, normal
    { 0x1.12210f716068ep+63, "0x1.12210f716068ep+63", 0, 0, 0 },  // normal
    { 0x1.12210f716068ep+63, "9876543210123456789",   0, 0, 1 },  // normal
    { 0x1.674e79fc65ca4p+46, "0x1.674e79fc65ca4p+46", 0, 0, 0 },  // normal
    { 0x1.674e79fc65ca4p+46, "98765432101234.56789",  0, 0, 1 },  // normal
    { DBL_MIN,   "0x1.00000000000008p-1022",   0, 0, 1 },  // truncated, min normal
    { DBL_MIN,   "2.22507385850720163e-308",   0, 0, 1 },  // truncated, min normal
    { DBL_MIN,   "0x1p-1022",                  0, 0, 0 },  // exact, min normal
    { DBL_MIN,   "2.22507385850720138e-308",   0, 0, 1 },  // exact, min normal
    { DBL_MIN,   "0x0.fffffffffffff8p-1022",   0, 0, 1 },  // ceiled, min normal
    { DBL_MIN,   "2.22507385850720114e-308",   0, 0, 1 },  // ceiled, min normal
    { 0xf.ffffffffffffp-1026, "0x0.fffffffffffffp-1022", 0, 0, 0 },  // exact, max subnormal
    { 0xf.ffffffffffffp-1026, "2.22507385850720089e-308", 0, 0, 1 },  // exact, max subnormal
    { 0x1p-1073, "0x1.8p-1074",                0, 0, 1 },  // ceiled, subnormal
    { 0x1p-1073, "7.41098468761869817e-324",   0, 0, 1 },  // ceiled, subnormal
    { 0x1p-1074, "0x1.4p-1074",                0, 0, 1 },  // truncated, min subnormal
    { 0x1p-1074, "6.17582057301558180e-324",   0, 0, 1 },  // truncated, min subnormal
    { 0x1p-1074, "0x1p-1074",                  0, 0, 0 },  // exact, min subnormal
    { 0x1p-1074, "4.94065645841246544e-324",   0, 0, 1 },  // exact, min subnormal
    { 0,         "0x0.8p-1074",                0, 1, 1 },  // underflowed, zero
    { 0,         "2.47032822920623272e-324",   0, 1, 1 },  // underflowed, zero
    { 0,         "0x0.4p-1074",                0, 1, 1 },  // underflowed, zero
    { 0,         "1.23516411460311636e-324",   0, 1, 1 },  // underflowed, zero
  };

struct
  {
    uint64_t bits;
    const char* text;
    bool overflowed;
    bool underflowed;
    bool inexact;
  }
constexpr boundary_cases[] =
  {
    { 0x3D2FFFFFFFFFFFFFULL, "5.684341886080801e-14", 0, 0, 1 },
    { 0x3D30000000000000ULL, "5.684341886080802e-14", 0, 0, 1 },
    { 0x3D2FFFFFFFFFFFFFULL, "0x1.fffffffffffffp-45", 0, 0, 0 },
    { 0x3D30000000000000ULL, "0x1p-44", 0, 0, 0 },
    { 0x4340000000000000ULL, "9007199254740991.5", 0, 0, 1 },
    { 0x4340000000000000ULL, "9007199254740993", 0, 0, 1 },
    { 0x4340000000000002ULL, "9007199254740995", 0, 0, 1 },
    { 0, "2.47032822920623272088284396434110686182529901307162382212792841250337753635104375932"
         "64991818081799618989828234772285886546332835517796989819938739800539093906315035659515"
         "57022639229085839244910518443593180284993653615250031937045767824921936562366986365848"
         "07570015857692699037063119282795585513329278343384093519780155312465972635795746227664"
         "65272827220056374006485499977096599470454020828166226237857393450736339007967761930577"
         "50674017632467360096895134053553745851666113422376667860416215968046191446729184030053"
         "00575308490487653917113865916462395249126236538818796362393732804238910186723484976682"
         "35089863388587925628302755995657524455507255189313690836254779186948667994968324049705"
         "821028513185451396213837722826145437693412532098591327667236328125e-324", 0, 1, 1 },
    { 0x0000000000000001ULL, "0x8.0000000000000001p-1078", 0, 0, 1 },  // ceiled, min subnormal
  };

int main()
  {
    for(const auto& r : boundary_cases) {
      ascii_numget numg;
      ASTERIA_TEST_CHECK(numg.parse_D(r.text, ::strlen(r.text)) == ::strlen(r.text));

      double result = 12345;
      numg.cast_D(result, -HUGE_VAL, HUGE_VAL);
      uint64_t bits;
      ::std::memcpy(&bits, &result, sizeof(bits));

      ASTERIA_TEST_CHECK(bits == r.bits);
      ASTERIA_TEST_CHECK(numg.overflowed() == r.overflowed);
      ASTERIA_TEST_CHECK(numg.underflowed() == r.underflowed);
      ASTERIA_TEST_CHECK(numg.inexact() == r.inexact);
    }

    for(const auto& r : cases) {
      ::printf("-------> checking: text = %s\n", r.text);

      ASTERIA_TEST_CHECK(::std::strtod(r.text, nullptr) == r.value);

      ascii_numget numg;
      ASTERIA_TEST_CHECK(numg.parse_D(r.text, ::strlen(r.text)) == ::strlen(r.text));

      double result = 12345;
      numg.cast_D(result, -HUGE_VAL, HUGE_VAL);

      ::printf("  value  = %a, ovfl = %d, udfl = %d, inxct = %d\n",
                  r.value, r.overflowed, r.underflowed, r.inexact);

      ::printf("  result = %a, ovfl = %d, udfl = %d, inxct = %d\n",
                  result, numg.overflowed(), numg.underflowed(), numg.inexact());

      ASTERIA_TEST_CHECK(::memcmp(&result, &r.value, sizeof(double)) == 0);
      ASTERIA_TEST_CHECK(numg.overflowed() == r.overflowed);
      ASTERIA_TEST_CHECK(numg.underflowed() == r.underflowed);
      ASTERIA_TEST_CHECK(numg.inexact() == r.inexact);
    }
  }
