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
        const path = std.string.pcre_replace(__file, '/ini\.cpp$', '/test.ini');
        const obj = std.ini.parse_file(path);

        assert obj.global == "value";
        assert obj.section1.key == "value";
        assert obj.section1."some crazy" == "spaces";
        assert obj.section2."key without a value" == "";

        assert std.ini.format({a:1}) == "a=1\r\n";
        assert std.ini.format({a:true}) == "a=true\r\n";
        assert std.ini.format({a:1.5}) == "a=1.5\r\n";
        assert std.ini.format({a:"x"}) == "a=x\r\n";
        assert std.ini.format({a:[1,2]}) == "";
        assert std.ini.format({}) == "";

        var p = std.ini.parse("; comment\n# comment\na = b=c\n[sec]\nk=v\nn\n");
        assert countof p == 2;
        assert p.a == "b=c";
        assert countof p.sec == 2;
        assert p.sec.k == "v";
        assert p.sec.n == "";
        assert std.ini.parse("a=1\r\nb=2\r\n").b == "2";
        assert std.ini.parse("\xEF\xBB\xBFa=1\n").a == "1";
        assert catch( std.ini.parse("[sec") ) != null;
        assert catch( std.ini.parse("[]") ) != null;
        assert catch( std.ini.parse("[ ]") ) != null;
        assert catch( std.ini.parse("=x") ) != null;
        assert catch( std.ini.format({"": 1}) ) != null;
        assert catch( std.ini.format({"a[": 1}) ) != null;
        assert catch( std.ini.format({"a=b": 1}) ) != null;
        assert catch( std.ini.format({" a": 1}) ) != null;
        assert catch( std.ini.format({"a ": 1}) ) != null;
        assert catch( std.ini.format({a: " b"}) ) != null;
        assert catch( std.ini.format({a: "b "}) ) != null;
        assert catch( std.ini.format({a: "b;c"}) ) != null;

        var iname = std.string.format(".ini-test-$1", std.system.get_pid());
        std.filesystem.remove(iname);
        std.ini.format_to_file(iname, {a:1, sec:{k:"v"}});
        var iv = std.ini.parse_file(iname);
        assert iv.a == "1";
        assert iv.sec.k == "v";
        assert std.filesystem.remove(iname) == 1;
        assert catch( std.ini.parse_file(iname + ".missing") ) != null;
        assert catch( std.ini.format_to_file(".no-such-dir-xyz-42/x", {a:1}) ) != null;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
