// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../library/debug.hpp"
#include "../../runtime/argument_reader.hpp"
#include "../../runtime/binding_generator.hpp"
#include "../../utils.hpp"
namespace asteria {

optV_integer
std_debug_logf(V_string templ, cow_vector<Value> values)
  {
    // Prepare inserters.
    cow_vector<formatter> insts;
    insts.reserve(values.size());
    for(const auto& val : values)
      insts.push_back({
        [](tinyfmt& fmt, const void* ptr) {
          const auto& r = *static_cast<const Value*>(ptr);
          if(r.is_string())
            fmt << r.as_string();
          else
            r.print_to(fmt);
        },
        &val });

    // Compose the string into a stream.
    tinyfmt_str fmt;
    formatv(fmt, templ.safe_c_str(), insts.data(), insts.size());
    ::ptrdiff_t nbytes = ASTERIA_WRITE_STDERR(fmt.extract_string());
    return (nbytes < 0) ? nullopt : optV_integer(nbytes);
  }

optV_integer
std_debug_dump(Value value, optV_integer indent)
  {
    // Clamp the suggested indent so we don't produce overlong lines.
    size_t rindent = clamp_cast<size_t>(indent.value_or(2), 0, 40);

    // Format the value.
    tinyfmt_str fmt;
    value.dump(fmt, rindent);
    ::ptrdiff_t nbytes = ASTERIA_WRITE_STDERR(fmt.extract_string());
    return (nbytes < 0) ? nullopt : optV_integer(nbytes);
  }

void
create_bindings_debug(V_object& result, API_Version /*version*/)
  {
    result.insert_or_assign(&"logf",
      ASTERIA_BINDING(
        Value,
        "std.debug.logf", "templ, ...",
        Argument_Reader&& reader)
      {
        V_string templ;
        cow_vector<Value> values;

        reader.start_overload();
        reader.required(templ);
        if(reader.end_overload(values))
          return std_debug_logf(templ, values);

        reader.throw_no_matching_function_call();
      });

    result.insert_or_assign(&"dump",
      ASTERIA_BINDING(
        Value,
        "std.debug.dump", "[value], [indent]",
        Argument_Reader&& reader)
      {
        Value value;
        optV_integer indent;

        reader.start_overload();
        reader.optional(value);
        reader.optional(indent);
        if(reader.end_overload())
          return std_debug_dump(value, indent);

        reader.throw_no_matching_function_call();
      });
  }

}  // namespace asteria
