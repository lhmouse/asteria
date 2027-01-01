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

        assert std.json.format(null) == "null";
        assert std.json.format(true) == "true";
        assert std.json.format(false) == "false";
        assert std.json.format(42) == "42";
        assert std.json.format(76.5) == "76.5";
        assert std.json.format("hello") == "\"hello\"";
        assert std.json.format("喵") == "\"\\u55B5\"";
        assert std.json.format("\a\b\v\f\n\r\t") == "\"\\u0007\\b\\u000B\\f\\n\\r\\t\"";

        assert std.json.format([]) == "[]";
        assert std.json.format([0]) == "[0]";
        assert std.json.format([0,1]) == "[0,1]";
        assert std.json.format([0,nan,2]) == "[0,null,2]";

        assert std.json.format({}) == "{}";
        assert std.json.format({a:1}) == "{\"a\":1}";
        assert std.json.format({'$42':1}) == "{\"$42\":1}";
        assert std.json.format({ab:infinity}) == "{\"ab\":null}";

        assert std.json.format([[1,2],[3,4]]) == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], "") == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], "!*") == "[\n!*[\n!*!*1,\n!*!*2\n!*],\n!*[\n!*!*3,\n!*!*4\n!*]\n]";
        assert std.json.format([[1,2],[3,4]], 0) == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], -1) == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], 2) == "[\n  [\n    1,\n    2\n  ],\n  [\n    3,\n    4\n  ]\n]";

        assert std.json.format({a:1,bc:2}, 2) == "{\n  \"a\": 1,\n  \"bc\": 2\n}" ||
               std.json.format({a:1,bc:2}, 2) == "{\n  \"bc\": 2,\n  \"a\": 1\n}";

        assert std.json.format(null) == "null";
        assert std.json.format(true) == "true";
        assert std.json.format(false) == "false";
        assert std.json.format(42) == "42";
        assert std.json.format(76.5) == "76.5";
        assert std.json.format("hello") == "\"hello\"";
        assert std.json.format("喵") == "\"\\u55B5\"";
        assert std.json.format("\a\b\v\f\n\r\t") == "\"\\u0007\\b\\u000B\\f\\n\\r\\t\"";

        assert std.json.format([]) == "[]";
        assert std.json.format([0]) == "[0]";
        assert std.json.format([0,1]) == "[0,1]";
        assert std.json.format([0,nan,2]) == "[0,null,2]";

        assert std.json.format({}) == "{}";
        assert std.json.format({a:1}) == "{\"a\":1}";
        assert std.json.format({'$42':1}) == "{\"$42\":1}";
        assert std.json.format({ab:infinity}) == "{\"ab\":null}";

        assert std.json.format([[1,2],[3,4]]) == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], "") == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], "!*") == "[\n!*[\n!*!*1,\n!*!*2\n!*],\n!*[\n!*!*3,\n!*!*4\n!*]\n]";
        assert std.json.format([[1,2],[3,4]], 0) == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], -1) == "[[1,2],[3,4]]";
        assert std.json.format([[1,2],[3,4]], 2) == "[\n  [\n    1,\n    2\n  ],\n  [\n    3,\n    4\n  ]\n]";

        assert std.json.format({a:1,bcd:2}, 2) == "{\n  \"a\": 1,\n  \"bcd\": 2\n}"
               || std.json.format({a:1,bcd:2}, 2) == "{\n  \"bcd\": 2,\n  \"a\": 1\n}";

        assert catch( std.json.parse("") ) != null;
        assert std.json.parse("null") == null;
        assert std.json.parse("true  ") == true;
        assert std.json.parse("  false") == false;
        assert std.json.parse("  42  ") == 42;
        assert std.json.parse("  76.5") == 76.5;
        assert catch( std.json.parse("2 1") ) != null;
        assert std.json.parse("\"hello\"") == "hello";
        assert std.json.parse("\"\u55B5\"") == "喵";
        assert std.json.parse("\"\u55b5\"") == "喵";
        assert std.json.parse("\"\\u0007\\b\\u000B\\f\\n\\r\\t\"") == "\a\b\v\f\n\r\t";

        assert std.json.parse("[]") == [];
        assert std.json.parse("[0]") == [0];
        assert std.json.parse("[0,1]") == [0,1];
        assert std.json.parse("[0,null,2]") == [0,null,2];

        assert std.json.parse("\"\xF0\x9F\x98\x82\"") == "😂";
        assert catch( std.json.parse("\"\x80\"") ) != null;
        assert catch( std.json.parse("\"\xF8\x80\x80\x80\x80\"") ) != null;
        assert catch( std.json.parse("\"\xFF\x80\x80\x80\x80\x80\x80\x80\"") ) != null;

        assert countof std.json.parse("{}") == 0;
        assert std.json.parse("{\"a\":1}").a == 1;
        assert std.json.parse("{\"c\":1,\"d\":2,}").c == 1;
        assert std.json.parse("{\"c\":1,\"d\":2,}").d == 2;

        var r = std.json.parse("[{\"a\":1,\"b\":[]},{\"c\":{},\"d\":4}]");
        assert r[0].a == 1;
        assert r[0].b == [];
        assert typeof r[1].c == "object";
        assert countof r[1].c == 0;
        assert r[1].d == 4;

        const depth = 1000;
        var r = [];
        for(var i = 1; i < depth; ++i) {
          r = [r];
        }
        assert std.json.format(r) == '[' * depth + ']' * depth;

        // Additional boundary cases.
        assert std.json.format("/") == "\"\\/\"";
        assert std.json.format("😂") == "\"\\uD83D\\uDE02\"";
        assert std.json.format("\x7F") == "\"\\u007F\"";
        assert std.json.format("\x01\x1F") == "\"\\u0001\\u001F\"";
        assert std.json.format([[1]], 100) == std.json.format([[1]], 40);

        assert std.json.parse("[1,2,]") == [1,2];
        assert std.json.parse("+42") == 42;
        assert std.json.parse("042") == 42;
        assert typeof std.json.parse("42") == "real";
        assert std.json.parse("\xEF\xBB\xBF42") == 42;
        assert std.json.parse("\"\\uD83D\\uDE02\"") == "😂";
        assert std.json.parse("\"\\/\"") == "/";
        assert catch( std.json.parse("\"\\uD800\"") ) != null;
        assert catch( std.json.parse("\"\\uDC00\"") ) != null;
        assert catch( std.json.parse("\"\\uD800\\u0041\"") ) != null;
        assert catch( std.json.parse("\"\\u12\"") ) != null;
        assert catch( std.json.parse("\"\\uZZZZ\"") ) != null;
        assert catch( std.json.parse("\"\\x\"") ) != null;
        assert catch( std.json.parse("\"a\nb\"") ) != null;
        assert catch( std.json.parse("\"a\x01b\"") ) != null;
        assert catch( std.json.parse("{\"a\":1,\"a\":2}") ) != null;
        assert catch( std.json.parse("1e400") ) != null;
        assert catch( std.json.parse("1.") ) != null;
        assert catch( std.json.parse(".5") ) != null;
        assert catch( std.json.parse("1e") ) != null;
        assert catch( std.json.parse("+") ) != null;
        assert catch( std.json.parse("nul") ) != null;

        var jname = std.string.format(".json-test-$1", std.system.get_pid());
        std.filesystem.remove(jname);
        std.json.format_to_file(jname, {a:1, b:[true,"x"]}, 2);
        var jv = std.json.parse_file(jname);
        assert jv.a == 1;
        assert jv.b == [true,"x"];
        std.json.format_to_file(jname, 42);
        assert std.json.parse_file(jname) == 42;
        assert catch( std.json.parse_file(jname + ".missing") ) != null;
        assert catch( std.json.format_to_file(".no-such-dir-xyz-42/x", 1) ) != null;
        assert std.filesystem.remove(jname) == 1;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
