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

        std.debug.logf("__file = $1", __file);
        const path = std.string.pcre_replace(__file, '/csv\.cpp$', '/test.csv');
        const rows = std.csv.parse_file(path);

        assert countof rows == 5;
        assert rows[0] == [ '1', '2', '3' ];
        assert rows[1] == [ 'value', 'has', 'a"double', 'quote' ];
        assert rows[2] == [ 'and', 'escaped"' ];
        assert rows[3] == [ 'a', 'nested', "line\nbreak", 'is', 'acceptable' ];
        assert rows[4] == [ 'a bc"d e"', '4' ];

        assert std.csv.format([[1,2]]) == "1,2\r\n";
        assert std.csv.format([]) == "";
        assert std.csv.format([[1,2],["a","b,c","d\"e","e\nf"]]) ==
               "1,2\r\n\"a\",\"b,c\",\"d\"\"e\",\"e\nf\"\r\n";

        assert std.csv.parse("1,2,3\r\n4,5,6\r\n") == [["1","2","3"],["4","5","6"]];
        assert std.csv.parse("a,,b") == [["a","","b"]];
        assert std.csv.parse("a,\"b\nc\",d\r\nE,F,G\r\n") == [["a","b\nc","d"],["E","F","G"]];
        assert std.csv.parse("a,\"b\"\"c\",d") == [["a","b\"c","d"]];
        assert std.csv.parse("") == [];
        assert catch( std.csv.parse("\"abc") ) != null;
        assert catch( std.csv.format([1,2]) ) != null;

        var cname = std.string.format(".csv-test-$1", std.system.get_pid());
        std.filesystem.remove(cname);
        var rows2 = [[1,2],["a,b","c\"d"]];
        std.csv.format_to_file(cname, rows2);
        assert std.csv.parse_file(cname) == [["1","2"],["a,b","c\"d"]];
        assert std.filesystem.remove(cname) == 1;
        assert catch( std.csv.parse_file(cname + ".missing") ) != null;
        assert catch( std.csv.format_to_file(".no-such-dir-xyz-42/x", rows2) ) != null;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
