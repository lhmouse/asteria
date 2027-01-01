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

        var gen;
        for(gen = 0;  gen != 3;  ++gen) {
          assert typeof std.gc.count_variables(gen) == "integer";
          assert std.gc.count_variables(gen) >= 0;
          assert typeof std.gc.get_threshold(gen) == "integer";
          assert std.gc.get_threshold(gen) >= 0;
        }

        assert catch( std.gc.count_variables(-1) ) != null;
        assert catch( std.gc.count_variables(3) ) != null;
        assert catch( std.gc.count_variables(1.0) ) != null;
        assert catch( std.gc.get_threshold(-1) ) != null;
        assert catch( std.gc.get_threshold(3) ) != null;
        assert catch( std.gc.set_threshold(-1, 10) ) != null;
        assert catch( std.gc.set_threshold(3, 10) ) != null;
        assert catch( std.gc.collect(-1) ) != null;
        assert catch( std.gc.collect(3) ) != null;

        // `set_threshold()` returns the previous threshold.
        const old0 = std.gc.set_threshold(0, 100000);
        assert std.gc.get_threshold(0) == 100000;
        assert std.gc.set_threshold(0, old0) == 100000;
        assert std.gc.get_threshold(0) == old0;

        const old1 = std.gc.set_threshold(1, 100000);
        assert std.gc.get_threshold(1) == 100000;
        assert std.gc.set_threshold(1, old1) == 100000;
        assert std.gc.get_threshold(1) == old1;

        const old2 = std.gc.set_threshold(2, 100000);
        assert std.gc.get_threshold(2) == 100000;
        assert std.gc.set_threshold(2, old2) == 100000;
        assert std.gc.get_threshold(2) == old2;

        // Negative thresholds are clamped to zero.
        const old3 = std.gc.get_threshold(0);
        assert std.gc.set_threshold(0, -1) == old3;
        assert std.gc.get_threshold(0) == 0;
        assert std.gc.set_threshold(0, old3) == 0;
        assert std.gc.get_threshold(0) == old3;

        // Overlarge thresholds are capped silently.
        assert std.gc.set_threshold(0, std.numeric.size_max) == old3;
        assert std.gc.get_threshold(0) == std.numeric.size_max;
        assert std.gc.set_threshold(0, old3) == std.numeric.size_max;
        assert std.gc.get_threshold(0) == old3;

        assert typeof std.gc.collect() == "integer";
        assert std.gc.collect() >= 0;
        assert std.gc.collect(0) >= 0;
        assert std.gc.collect(1) >= 0;
        assert std.gc.collect(2) >= 0;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
