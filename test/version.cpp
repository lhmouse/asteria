// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/simple_script.hpp"
using namespace ::asteria;

int main()
  {
    Simple_Script code;
    code.mut_global().insert_named_reference(&"EXPECTED_VERSION_MAJOR")
                     .set_temporary(ASTERIA_ABI_VERSION_MAJOR);
    code.mut_global().insert_named_reference(&"EXPECTED_VERSION_MINOR")
                     .set_temporary(ASTERIA_ABI_VERSION_MINOR);
    code.reload_string(
      &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        assert typeof std.version.major == "integer";
        assert typeof std.version.minor == "integer";
        assert std.version.major == EXPECTED_VERSION_MAJOR;
        assert std.version.minor == EXPECTED_VERSION_MINOR;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
