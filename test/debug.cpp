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

        var n = std.debug.logf("hello");
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.logf("hello $1 $2", 42, "world");
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.logf("$$ $0", "x");
        assert typeof n == "integer";
        assert n > 0;
        assert catch( std.debug.logf("$") ) != null;
        assert catch( std.debug.logf("$x") ) != null;
        assert catch( std.debug.logf("${") ) != null;

        n = std.debug.dump();
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.dump(42);
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.dump([1, "a", null, true, 1.5], 0);
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.dump([1, "a", null, true, 1.5], 40);
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.dump({a:1}, 100);
        assert typeof n == "integer";
        assert n > 0;
        n = std.debug.dump({a:1}, -5);
        assert typeof n == "integer";
        assert n > 0;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
