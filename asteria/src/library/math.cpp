// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../library/math.hpp"
#include "../../runtime/argument_reader.hpp"
#include "../../runtime/binding_generator.hpp"
#include "../../runtime/global_context.hpp"
#include "../../utils.hpp"
namespace asteria {

V_real
std_math_exp(V_real y)
  {
    return ::std::exp(y);
  }

V_real
std_math_exp(V_real base, V_real y)
  {
    if(base == 2.7182818284590452353602874713527)
      return ::std::exp(y);
    else if(base == 2)
      return ::std::exp2(y);
    else
      return ::std::pow(base, y);
  }

V_real
std_math_log(V_real x)
  {
    return ::std::log(x);
  }

V_real
std_math_log(V_real base, V_real x)
  {
    if(base == 2.7182818284590452353602874713527)
      return ::std::log(x);
    else if(base == 2)
      return ::std::log2(x);
    else if(base == 10)
      return ::std::log10(x);
    else if(::std::isgreater(base, 0))
      return ::std::log2(x) / ::std::log2(base);
    else
      return ::std::numeric_limits<V_real>::quiet_NaN();
  }

V_real
std_math_expm1(V_real y)
  {
    return ::std::expm1(y);
  }

V_real
std_math_log1p(V_real x)
  {
    return ::std::log1p(x);
  }

V_real
std_math_sin(V_real x)
  {
    return ::std::sin(x);
  }

V_real
std_math_cos(V_real x)
  {
    return ::std::cos(x);
  }

V_real
std_math_tan(V_real x)
  {
    return ::std::tan(x);
  }

V_real
std_math_asin(V_real x)
  {
    return ::std::asin(x);
  }

V_real
std_math_acos(V_real x)
  {
    return ::std::acos(x);
  }

V_real
std_math_atan(V_real x)
  {
    return ::std::atan(x);
  }

V_real
std_math_atan2(V_real y, V_real x)
  {
    return ::std::atan2(y, x);
  }

V_real
std_math_hypot(cow_vector<Value> values)
  {
    V_real len = 0;
    for(const auto& val : values)
      if(!val.is_null())
        len = ::std::hypot(len, val.as_real());
    return len;
  }

V_real
std_math_sinh(V_real x)
  {
    return ::std::sinh(x);
  }

V_real
std_math_cosh(V_real x)
  {
    return ::std::cosh(x);
  }

V_real
std_math_tanh(V_real x)
  {
    return ::std::tanh(x);
  }

V_real
std_math_asinh(V_real x)
  {
    return ::std::asinh(x);
  }

V_real
std_math_acosh(V_real x)
  {
    return ::std::acosh(x);
  }

V_real
std_math_atanh(V_real x)
  {
    return ::std::atanh(x);
  }

V_real
std_math_erf(V_real x)
  {
    return ::std::erf(x);
  }

V_real
std_math_cerf(V_real x)
  {
    return ::std::erfc(x);
  }

V_real
std_math_gamma(V_real x)
  {
    return ::std::tgamma(x);
  }

V_real
std_math_lgamma(V_real x)
  {
    return ::std::lgamma(x);
  }

void
create_bindings_math(V_object& result, API_Version /*version*/)
  {
    result.insert_or_assign(&"pi",
      V_real(
        3.1415926535897932384626433832795
      ));

    result.insert_or_assign(&"rad",
      V_real(
        57.295779513082320876798154814105
      ));

    result.insert_or_assign(&"deg",
      V_real(
        0.01745329251994329576923690768489
      ));

    result.insert_or_assign(&"e",
      V_real(
        2.7182818284590452353602874713527
      ));

    result.insert_or_assign(&"sqrt2",
      V_real(
        1.4142135623730950488016887242097
      ));

    result.insert_or_assign(&"sqrt3",
      V_real(
        1.7320508075688772935274463415059
      ));

    result.insert_or_assign(&"cbrt2",
      V_real(
        1.2599210498948731647672106072782
      ));

    result.insert_or_assign(&"lg2",
      V_real(
        0.30102999566398119521373889472449
      ));

    result.insert_or_assign(&"lb10",
      V_real(
        3.3219280948873623478703194294894
      ));

    result.insert_or_assign(&"exp",
      ASTERIA_BINDING(
        Value,
        "std.math.exp", "[base], y",
        Argument_Reader&& reader)
      {
        V_real base, y;

        reader.start_overload();
        reader.required(y);
        if(reader.end_overload())
          return std_math_exp(y);

        reader.start_overload();
        reader.required(base);
        reader.required(y);
        if(reader.end_overload())
          return std_math_exp(base, y);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"log",
      ASTERIA_BINDING(
        Value,
        "std.math.log", "[base], x",
        Argument_Reader&& reader)
      {
        V_real base, x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_log(x);

        reader.start_overload();
        reader.required(base);
        reader.required(x);
        if(reader.end_overload())
          return std_math_log(base, x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"expm1",
      ASTERIA_BINDING(
        Value,
        "std.math.expm1", "",
        Argument_Reader&& reader)
      {
        V_real y;

        reader.start_overload();
        reader.required(y);
        if(reader.end_overload())
          return std_math_expm1(y);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"log1p",
      ASTERIA_BINDING(
        Value,
        "std.math.log1p", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_log1p(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"sin",
      ASTERIA_BINDING(
        Value,
        "std.math.sin", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_sin(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"cos",
      ASTERIA_BINDING(
        Value,
        "std.math.cos", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_cos(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"tan",
      ASTERIA_BINDING(
        Value,
        "std.math.tan", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_tan(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"asin",
      ASTERIA_BINDING(
        Value,
        "std.math.asin", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_asin(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"acos",
      ASTERIA_BINDING(
        Value,
        "std.math.acos", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_acos(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"atan",
      ASTERIA_BINDING(
        Value,
        "std.math.atan", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_atan(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"atan2",
      ASTERIA_BINDING(
        Value,
        "std.math.atan2", "y, x",
        Argument_Reader&& reader)
      {
        V_real y;
        V_real x;

        reader.start_overload();
        reader.required(y);
        reader.required(x);
        if(reader.end_overload())
          return std_math_atan2(y, x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"hypot",
      ASTERIA_BINDING(
        Value,
        "std.math.hypot", "...",
        Argument_Reader&& reader)
      {
        cow_vector<Value> vals;

        reader.start_overload();
        if(reader.end_overload(vals))
          return std_math_hypot(vals);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"sinh",
      ASTERIA_BINDING(
        Value,
        "std.math.sinh", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_sinh(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"cosh",
      ASTERIA_BINDING(
        Value,
        "std.math.cosh", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_cosh(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"tanh",
      ASTERIA_BINDING(
        Value,
        "std.math.tanh", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_tanh(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"asinh",
      ASTERIA_BINDING(
        Value,
        "std.math.asinh", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_asinh(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"acosh",
      ASTERIA_BINDING(
        Value,
        "std.math.acosh", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_acosh(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"atanh",
      ASTERIA_BINDING(
        Value,
        "std.math.atanh", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_atanh(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"erf",
      ASTERIA_BINDING(
        Value,
        "std.math.erf", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_erf(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"cerf",
      ASTERIA_BINDING(
        Value,
        "std.math.cerf", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_cerf(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"gamma",
      ASTERIA_BINDING(
        Value,
        "std.math.gamma", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_gamma(x);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"lgamma",
      ASTERIA_BINDING(
        Value,
        "std.math.lgamma", "x",
        Argument_Reader&& reader)
      {
        V_real x;

        reader.start_overload();
        reader.required(x);
        if(reader.end_overload())
          return std_math_lgamma(x);

        reader.throw_no_matching_function_call();
      });
  }

}  // namespace asteria
