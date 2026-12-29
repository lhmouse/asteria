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

        assert std.string.slice("hello", 0) == "hello";
        assert std.string.slice("hello", 1) == "ello";
        assert std.string.slice("hello", 2) == "llo";
        assert std.string.slice("hello", 3) == "lo";
        assert std.string.slice("hello", 4) == "o";
        assert std.string.slice("hello", 5) == "";
        assert std.string.slice("hello", 6) == "";
        assert std.string.slice("hello", 0, 3) == "hel";
        assert std.string.slice("hello", 1, 3) == "ell";
        assert std.string.slice("hello", 2, 3) == "llo";
        assert std.string.slice("hello", 3, 3) == "lo";
        assert std.string.slice("hello", 4, 3) == "o";
        assert std.string.slice("hello", 5, 3) == "";
        assert std.string.slice("hello", 6, 3) == "";
        assert std.string.slice("hello", std.numeric.integer_max) == "";
        assert std.string.slice("hello", std.numeric.integer_max, std.numeric.integer_max) == "";

        assert std.string.slice("hello", -1) == "o";
        assert std.string.slice("hello", -2) == "lo";
        assert std.string.slice("hello", -3) == "llo";
        assert std.string.slice("hello", -4) == "ello";
        assert std.string.slice("hello", -5) == "hello";
        assert std.string.slice("hello", -6) == "hello";
        assert std.string.slice("hello", -1, 3) == "o";
        assert std.string.slice("hello", -2, 3) == "lo";
        assert std.string.slice("hello", -3, 3) == "llo";
        assert std.string.slice("hello", -4, 3) == "ell";
        assert std.string.slice("hello", -5, 3) == "hel";
        assert std.string.slice("hello", -6, 3) == "he";
        assert std.string.slice("hello", -7, 3) == "h";
        assert std.string.slice("hello", -8, 3) == "";
        assert std.string.slice("hello", -9, 3) == "";
        assert std.string.slice("hello", std.numeric.integer_min) == "hello";
        assert std.string.slice("hello", std.numeric.integer_min, std.numeric.integer_max) == "hell";

        assert std.string.replace_slice("hello", 2, "##") == "he##";
        assert std.string.replace_slice("hello", 2, 1, "##") == "he##lo";
        assert std.string.replace_slice("hello", 9, "##") == "hello##";

        assert std.string.replace_slice("hello", -2, "##") == "hel##";
        assert std.string.replace_slice("hello", -2, 1, "##") == "hel##o";
        assert std.string.replace_slice("hello", -9, "##") == "##";
        assert std.string.replace_slice("hello", -9, 1, "##") == "##hello";

        assert std.string.replace_slice("hello", -2, 1, "01234", 1) == "hel1234o";
        assert std.string.replace_slice("hello", -2, 1, "01234", 1, 2) == "hel12o";
        assert std.string.replace_slice("hello", -2, 1, "01234", -3) == "hel234o";
        assert std.string.replace_slice("hello", -2, 1, "01234", -3, 2) == "hel23o";

        assert std.string.compare("abcd", "abcc") >  0;
        assert std.string.compare("abcd", "abcd") == 0;
        assert std.string.compare("abcd", "abce") <  0;

        assert std.string.compare("abcd", "abcc", 0) == 0;
        assert std.string.compare("abcd", "abcd", 3) == 0;
        assert std.string.compare("abcd", "abce", 4) <  0;

        assert std.string.compare("abcd", "abcc", -1) == 0;
        assert std.string.compare("abcd", "abcd", 99) == 0;

        assert std.string.starts_with("hello", "hel") == true;
        assert std.string.starts_with("hello", "foo") == false;
        assert std.string.starts_with("hello", "") == true;

        assert std.string.ends_with("hello", "llo") == true;
        assert std.string.ends_with("hello", "foo") == false;
        assert std.string.ends_with("hello", "") == true;

        assert std.string.find("hello hello world", "lo") == 3;
        assert std.string.find("hello hello world", 3, "lo") == 3;
        assert std.string.find("hello hello world", 4, "lo") == 9;
        assert std.string.find("hello hello world", 3, 7, "lo") == 3;
        assert std.string.find("hello hello world", 3, 8, "lo") == 3;
        assert std.string.find("hello hello world", 4, 6, "lo") == null;
        assert std.string.find("hello hello world", 5, 6, "lo") == 9;
        assert std.string.find("hello", "") == 0;
        assert std.string.find("hello", 2, "") == 2;
        assert std.string.find("hello", 2, 0, "") == 2;
        assert std.string.find("hello" + "z" * 10000 + "hello", "hello") == 0;
        assert std.string.find("hello" + "z" * 10000 + "hello", 1, "hello") == 10005;
        assert std.string.find("hello" + "z" * 10000 + "hello", 10005, "hello") == 10005;
        assert std.string.find("hello" + "z" * 10000 + "hello", 10006, "hello") == null;

        assert std.string.rfind("hello hello world", "lo") == 9;
        assert std.string.rfind("hello hello world", 3, "lo") == 9;
        assert std.string.rfind("hello hello world", 4, "lo") == 9;
        assert std.string.rfind("hello hello world", 3, 7, "lo") == 3;
        assert std.string.rfind("hello hello world", 3, 8, "lo") == 9;
        assert std.string.rfind("hello hello world", 4, 6, "lo") == null;
        assert std.string.rfind("hello hello world", 5, 6, "lo") == 9;
        assert std.string.rfind("hello", "") == 5;
        assert std.string.rfind("hello", 2, "") == 5;
        assert std.string.rfind("hello", 2, 0, "") == 2;
        assert std.string.rfind("hello" + "z" * 10000 + "hello", "hello") == 10005;
        assert std.string.rfind("hello" + "z" * 10000 + "hello", 1, "hello") == 10005;
        assert std.string.rfind("hello" + "z" * 10000 + "hello", 10005, "hello") == 10005;
        assert std.string.rfind("hello" + "z" * 10000 + "hello", 10006, "hello") == null;

        assert std.string.replace("hello hello world", "llo", "####") == "he#### he#### world";
        assert std.string.replace("hello hello world", 2, "llo", "####") == "he#### he#### world";
        assert std.string.replace("hello hello world", 3, "llo", "####") == "hello he#### world";
        assert std.string.replace("hello hello world", 8, "llo", "####") == "hello he#### world";
        assert std.string.replace("hello hello world", 9, "llo", "####") == "hello hello world";
        assert std.string.replace("hello hello world", 2, 7, "llo", "####") == "he#### hello world";
        assert std.string.replace("hello hello world", 2, 8, "llo", "####") == "he#### hello world";
        assert std.string.replace("hello hello world", 2, 9, "llo", "####") == "he#### he#### world";
        assert std.string.replace("hello hello world", 3, 7, "llo", "####") == "hello hello world";
        assert std.string.replace("hello hello world", 4, 7, "llo", "####") == "hello he#### world";
        assert std.string.replace("abab", "ab", "abab") == "abababab";
        assert std.string.replace("abab", 1, "ab", "abab") == "ababab";
        assert std.string.replace("abab", 2, "ab", "abab") == "ababab";
        assert std.string.replace("abab", 3, "ab", "abab") == "abab";
        assert std.string.replace("hello", "", "X") == "XhXeXlXlXoX";
        assert std.string.replace("hello", 2, "", "X") == "heXlXlXoX";
        assert std.string.replace("hello", 2, 2, "", "X") == "heXlXlXo";

        assert std.string.find_any_of("hello", "aeiou") == 1;
        assert std.string.find_any_of("hello", 1, "aeiou") == 1;
        assert std.string.find_any_of("hello", 2, "aeiou") == 4;
        assert std.string.find_any_of("hello", 1, 2, "aeiou") == 1;
        assert std.string.find_any_of("hello", 2, 2, "aeiou") == null;
        assert std.string.find_any_of("hello", 3, 2, "aeiou") == 4;
        assert std.string.find_any_of("hello", "") == null;

        assert std.string.rfind_any_of("hello", "aeiou") == 4;
        assert std.string.rfind_any_of("hello", 1, "aeiou") == 4;
        assert std.string.rfind_any_of("hello", 2, "aeiou") == 4;
        assert std.string.rfind_any_of("hello", 1, 2, "aeiou") == 1;
        assert std.string.rfind_any_of("hello", 2, 2, "aeiou") == null;
        assert std.string.rfind_any_of("hello", 3, 2, "aeiou") == 4;
        assert std.string.rfind_any_of("hello", "") == null;

        assert std.string.find_not_of("hello", "aeiou") == 0;
        assert std.string.find_not_of("hello", 3, "aeiou") == 3;
        assert std.string.find_not_of("hello", 4, "aeiou") == null;
        assert std.string.find_not_of("hello", 1, 2, "aeiou") == 2;
        assert std.string.find_not_of("hello", 2, 2, "aeiou") == 2;
        assert std.string.find_not_of("hello", 4, 2, "aeiou") == null;
        assert std.string.find_not_of("hello", "") == 0;

        assert std.string.rfind_not_of("hello", "aeiou") == 3;
        assert std.string.rfind_not_of("hello", 3, "aeiou") == 3;
        assert std.string.rfind_not_of("hello", 4, "aeiou") == null;
        assert std.string.rfind_not_of("hello", 1, 2, "aeiou") == 2;
        assert std.string.rfind_not_of("hello", 2, 2, "aeiou") == 3;
        assert std.string.rfind_not_of("hello", 4, 2, "aeiou") == null;
        assert std.string.rfind_not_of("hello", "") == 4;

        assert std.string.reverse("") == "";
        assert std.string.reverse("h") == "h";
        assert std.string.reverse("he") == "eh";
        assert std.string.reverse("hel") == "leh";
        assert std.string.reverse("hell") == "lleh";
        assert std.string.reverse("hello") == "olleh";

        assert std.string.trim("hello") == "hello";
        assert std.string.trim("   hello \t") == "hello";
        assert std.string.trim("\t hello   ") == "hello";
        assert std.string.trim("hello", "hlo") == "e";

        assert std.string.triml("hello") == "hello";
        assert std.string.triml("   hello \t") == "hello \t";
        assert std.string.triml("\t hello   ") == "hello   ";
        assert std.string.triml("hello", "hlo") == "ello";

        assert std.string.trimr("hello") == "hello";
        assert std.string.trimr("   hello \t") == "   hello";
        assert std.string.trimr("\t hello   ") == "\t hello";
        assert std.string.trimr("hello", "hlo") == "he";

        // The result of `trim()` and `triml()` may be a view into the tail of
        // the storage. Modifying it shall not touch the characters before it.
        var trimmed = std.string.trim("  " + "abcdef");
        trimmed += "Z";
        assert trimmed == "abcdefZ";

        var trimmed_l = std.string.triml("  abcdef");
        trimmed_l += "Z";
        assert trimmed_l == "abcdefZ";

        var source = "  abcdef";
        var trimmed_src = std.string.triml(source);
        trimmed_src += "Z";
        assert trimmed_src == "abcdefZ";
        assert source == "  abcdef";

        assert std.string.padl("hello", -9, "#") == "hello";
        assert std.string.padl("hello", 10, "#") == "#####hello";
        assert std.string.padl("hello", 10, "#!") == "#!#!hello";

        assert std.string.padr("hello", -9, "#") == "hello";
        assert std.string.padr("hello", 10, "#") == "hello#####";
        assert std.string.padr("hello", 10, "#!") == "hello#!#!";

        assert std.string.to_upper("") == "";
        assert std.string.to_upper("hElLo") == "HELLO";
        assert std.string.to_upper("HELLO") == "HELLO";

        assert std.string.to_lower("") == "";
        assert std.string.to_lower("hElLo") == "hello";
        assert std.string.to_lower("hello") == "hello";

        assert std.string.explode("", "``") == [ ];
        assert std.string.explode("aa", "``") == [ "aa" ];
        assert std.string.explode("aa``bb", "``") == [ "aa", "bb" ];
        assert std.string.explode("aa``bb``cc", "``") == [ "aa", "bb", "cc" ];
        assert std.string.explode("", "``", 2) == [ ];
        assert std.string.explode("aa", "``", 2) == [ "aa" ];
        assert std.string.explode("aa``bb", "``", 2) == [ "aa", "bb" ];
        assert std.string.explode("aa``bb``cc", "``", 2) == [ "aa", "bb``cc" ];
        assert std.string.explode("abcd", null) == [ "a", "b", "c", "d" ];
        assert std.string.explode("abcd", "") == [ "a", "b", "c", "d" ];
        assert std.string.explode("abcd", "", 3) == [ "a", "b", "cd" ];

        assert std.string.implode([ ], "``") == "";
        assert std.string.implode([ "aa" ], "``") == "aa";
        assert std.string.implode([ "aa", "bb" ], "``") == "aa``bb";
        assert std.string.implode([ "aa", "bb", "cc" ], "``") == "aa``bb``cc";

        assert std.string.hex_encode("hello") == "68656C6C6F";
        assert std.string.hex_encode("hello", "|") == "68|65|6C|6C|6F";
        assert std.string.hex_encode("", "|") == "";

        assert std.string.hex_decode("68656c6c6f") == "hello";
        assert std.string.hex_decode("68 65 6c 6c 6f") == "hello";
        assert std.string.hex_decode("68 65 06 0c 6c 6f") == "he\x06\x0clo";
        assert catch( std.string.hex_decode("686") ) != null;
        assert catch( std.string.hex_decode("6865invalid") ) != null;
        assert std.string.hex_decode("") == "";

        assert std.string.base32_encode("hello") == "NBSWY3DP";
        assert std.string.base32_encode("hello!") == "NBSWY3DPEE======";
        assert std.string.base32_encode("hello?!") == "NBSWY3DPH4QQ====";
        assert std.string.base32_encode("") == "";

        assert std.string.base32_decode("NBSWY3DP") == "hello";
        assert catch( std.string.base32_decode("nbSWy3DpE=======") ) != null;
        assert std.string.base32_decode("nbSWy3DpEe======") == "hello!";
        assert catch( std.string.base32_decode("nbSWy3DpH4q=====") ) != null;
        assert std.string.base32_decode("nbSWy3DpH4qQ====") == "hello?!";
        assert std.string.base32_decode("nbSWy3DpIA7SC===") == "hello@?!";
        assert catch( std.string.base32_decode("nbSWy3DpENAD6I==") ) != null;
        assert std.string.base32_decode("nbSWy3DpENAD6II=") == "hello#@?!";
        assert std.string.base32_decode("nbSWy3Dp   ENAD6II=") == "hello#@?!";
        assert catch( std.string.base32_decode("NBSWY3D") ) != null;
        assert catch( std.string.base32_decode("NBSWY3DP!invalid") ) != null;
        assert std.string.base32_decode("") == "";

        assert std.string.base64_encode("hello") == "aGVsbG8=";
        assert std.string.base64_encode("hello!") == "aGVsbG8h";
        assert std.string.base64_encode("hello?!") == "aGVsbG8/IQ==";
        assert std.string.base64_encode("") == "";

        assert std.string.base64_decode("aGVsbG8=") == "hello";
        assert std.string.base64_decode("aGVsbG8h") == "hello!";
        assert catch( std.string.base64_decode("aGVsbG8/I===") ) != null;
        assert std.string.base64_decode("aGVsbG8/IQ==") == "hello?!";
        assert std.string.base64_decode("aGVs  bG8/IQ==") == "hello?!";
        assert std.string.base64_decode("aGVs  bG8/  IQ==") == "hello?!";
        assert catch( std.string.base64_decode("aGVsbG8=!invalid") ) != null;
        assert std.string.base64_decode("") == "";

        assert std.string.url_encode("") == "";
        assert std.string.url_encode("abcdАВГД甲乙丙丁") == "abcd%D0%90%D0%92%D0%93%D0%94%E7%94%B2%E4%B9%99%E4%B8%99%E4%B8%81";
        assert std.string.url_encode(" \t`~!@#$%^&*()_+-={}|[]\\:\";\'<>?,./") == "%20%09%60~%21%40%23%24%25%5E%26%2A%28%29_%2B-%3D%7B%7D%7C%5B%5D%5C%3A%22%3B%27%3C%3E%3F%2C.%2F";

        assert std.string.url_decode("") == "";
        assert std.string.url_decode("abcd%D0%90%D0%92%D0%93%D0%94%E7%94%B2%E4%B9%99%E4%B8%99%E4%B8%81") == "abcdАВГД甲乙丙丁";
        assert std.string.url_decode("%20%09%60~%21%40%23%24%25%5E%26%2A%28%29_%2B-%3D%7B%7D%7C%5B%5D%5C%3A%22%3B%27%3C%3E%3F%2C.%2F") == " \t`~!@#$%^&*()_+-={}|[]\\:\";\'<>?,./";
        assert std.string.url_decode("+%09%60%7E%21%40%23%24%25%5E%26%2A%28%29_%2B-%3D%7B%7D%7C%5B%5D%5C%3A%22%3B%27%3C%3E%3F%2C.%2F") == "+\t`~!@#$%^&*()_+-={}|[]\\:\";\'<>?,./";
        assert catch( std.string.url_decode("invalid ") ) != null;
        assert catch( std.string.url_decode("invalid\x1F") ) != null;
        assert catch( std.string.url_decode("invalid\x7F") ) != null;

        assert std.string.url_query_encode("") == "";
        assert std.string.url_query_encode("abcdАВГД甲乙丙丁") == "abcd%D0%90%D0%92%D0%93%D0%94%E7%94%B2%E4%B9%99%E4%B8%99%E4%B8%81";
        assert std.string.url_query_encode(" \t`~!@#$%^&*()_+-={}|[]\\:\";\'<>?,./") == "+%09%60%7E%21%40%23%24%25%5E%26%2A%28%29_%2B-%3D%7B%7D%7C%5B%5D%5C%3A%22%3B%27%3C%3E%3F%2C.%2F";

        assert std.string.url_query_decode("") == "";
        assert std.string.url_query_decode("abcd%D0%90%D0%92%D0%93%D0%94%E7%94%B2%E4%B9%99%E4%B8%99%E4%B8%81") == "abcdАВГД甲乙丙丁";
        assert std.string.url_query_decode("%20%09%60~%21%40%23%24%25%5E%26%2A%28%29_%2B-%3D%7B%7D%7C%5B%5D%5C%3A%22%3B%27%3C%3E%3F%2C.%2F") == " \t`~!@#$%^&*()_+-={}|[]\\:\";\'<>?,./";
        assert std.string.url_query_decode("+%09%60%7E%21%40%23%24%25%5E%26%2A%28%29_%2B-%3D%7B%7D%7C%5B%5D%5C%3A%22%3B%27%3C%3E%3F%2C.%2F") == " \t`~!@#$%^&*()_+-={}|[]\\:\";\'<>?,./";
        assert catch( std.string.url_query_decode("invalid ") ) != null;
        assert catch( std.string.url_query_decode("invalid\x1F") ) != null;
        assert catch( std.string.url_query_decode("invalid\x7F") ) != null;

        assert std.string.translate("hello", "el") == "ho";
        assert std.string.translate("hello", "el", "a") == "hao";

        assert std.string.utf8_validate("abcdАВГД甲乙丙丁") == true;
        assert std.string.utf8_validate("\xC0\x80\x61") == false;
        assert std.string.utf8_validate("\xFF\xFE\x62") == false;

        // Continuation bytes shall be within [0x80,0xC0).
        assert std.string.utf8_validate("\xC3\xA8") == true;
        assert std.string.utf8_validate("\xC3") == false;
        assert std.string.utf8_validate("\xC3\x28") == false;
        assert std.string.utf8_validate("\xC3\xC3\xA8") == false;
        assert std.string.utf8_validate("\xE4\xB8\x28") == false;
        assert std.string.utf8_validate("\xE4\x28\xB8") == false;
        assert std.string.utf8_validate("\xF0\x90\x80\x28") == false;

        assert std.string.utf8_encode(30002) == "甲";
        assert catch( std.string.utf8_encode(0xFFFFFF) ) != null;
        assert std.string.utf8_encode(0xFFFFFF, true) == "\uFFFD";
        assert std.string.utf8_encode([ 97, 98, 99, 100, 1040, 1042, 1043, 1044, 30002, 20057, 19993, 19969 ]) == "abcdАВГД甲乙丙丁";
        assert catch( std.string.utf8_encode([ 0xFFFFFF ]) ) != null;
        assert std.string.utf8_encode([ 0xFFFFFF ], true) == "\uFFFD";

        assert std.string.utf8_decode("abcdАВГД甲乙丙丁") == [ 97, 98, 99, 100, 1040, 1042, 1043, 1044, 30002, 20057, 19993, 19969 ];
        assert catch( std.string.utf8_decode("\xC0\x80\x61") ) != null;
        assert std.string.utf8_decode("\xC0\x80\x61", true) == [ 192, 128, 97 ];
        assert catch( std.string.utf8_decode("\xFF\xFE\x62") ) != null;
        assert std.string.utf8_decode("\xFF\xFE\x62", true) == [ 255, 254, 98 ];

        // An invalid continuation byte shall not be absorbed silently.
        assert catch( std.string.utf8_decode("\xC3\x28") ) != null;
        assert std.string.utf8_decode("\xC3\x28", true) == [ 195, 40 ];
        assert std.string.utf8_decode("\xE4\xB8\x28", true) == [ 228, 184, 40 ];

        assert std.string.format("1$$2") == "1$2";
        assert std.string.format("hello $1 $2", "world", '!') == "hello world !";
        assert std.string.format("${1} + $1 = ${2}", 5, 10) == "5 + 5 = 10";
        assert std.string.format("funny $0 string") == "funny funny $0 string string";
        assert std.string.format("$2345", 'x', 'y') == "y345";

        assert std.string.pcre_find("a11b2c333d4e555", '\d+\w') == [1,3];
        assert std.string.pcre_find("a11b2c333d4e555", '\d{3}\w') == [6,4];
        assert std.string.pcre_find("a11b2c333d4e555", '\d{34}\w') == null;
        assert std.string.pcre_find("a11b2c333d4e555", '(\w\d+)*') == [0,15];

        assert std.string.pcre_match("a11b2c333d4e555", '\d+\w') == [ "11b" ];
        assert std.string.pcre_match("a11b2c333d4e555", '\d{34}\w') == null;
        assert std.string.pcre_match("a11b2c333d4e555", '(?:\w\d+)*') == [ "a11b2c333d4e555" ];
        assert std.string.pcre_match("a11b2c333d4e555", '(\w\d*)(\w\d+)(\w\d*\w\d+)(\w\d+)') == [ "a11b2c333d4e555", "a11", "b2", "c333d4", "e555" ];
        assert std.string.pcre_match("a11b2c333d4e555", '(\d+\w)(22)?(\d+\w)') == [ "11b2c", "11b", null, "2c" ];

        var m = std.string.pcre_named_match("a11b2c333d4e555", '(?:\w\d+)*');
        assert typeof m == "object";
        assert countof m == 1;
        assert m.'&' == 'a11b2c333d4e555';

        assert std.string.pcre_named_match("a11b2c333d4e555", '\d{34}\w') == null;

        m = std.string.pcre_named_match("a11b2c333d4e555", '(\w\d*)(?<xx>\w\d+)(\w\d*\w\d+)(?<yy>\w\d+)');
        assert typeof m == "object";
        assert countof m == 3;
        assert m.'&' == 'a11b2c333d4e555';
        assert m.xx == "b2";
        assert m.yy == "e555";

        m = std.string.pcre_named_match("a11b2c333d4e555", '(?<xx>\d+\w)(?<yy>22)?(?<zz>\d+\w)');
        assert typeof m == "object";
        assert countof m == 4;
        assert m.'&' == '11b2c';
        assert m.xx == "11b";
        assert m.yy == null;
        assert m.zz == "2c";

        assert std.string.pcre_replace("a11b2c333d4e555", '\d+\w', '*') == "a*****";
        assert std.string.pcre_replace("a11b2c333d4e555", '(\d{3})(\w)', '$2$1') == "a11b2cd3334e555";
        assert std.string.pcre_replace("a11b2c333d4e555", '\d{34}\w', '#') == "a11b2c333d4e555";

        var M_dw = std.string.PCRE('\d+\w');
        assert M_dw.find("a11b2c333d4e555") == [1,3];
        assert M_dw.match("a11b2c333d4e555") == [ "11b" ];
        assert M_dw.replace("a11b2c333d4e555", '*') == "a*****";

        var M_nn = std.string.PCRE('(?<xx>\d+\w)(?<yy>22)?(?<zz>\d+\w)');
        m = M_nn.named_match("a11b2c333d4e555");
        assert typeof m == "object";
        assert countof m == 4;
        assert m.'&' == '11b2c';
        assert m.xx == "11b";
        assert m.yy == null;
        assert m.zz == "2c";

        // Verify that compile-time options are applied to the pattern only, and
        // are not passed to `pcre2_substitute()`, which uses a different option
        // space.
        assert std.string.PCRE('a.b', [ 'dotall' ]).replace("a\nb", "#") == "#";
        assert std.string.PCRE('a b c', [ 'extended' ]).replace("abc", "#") == "#";
        assert std.string.PCRE('abc', [ 'caseless' ]).replace("ABC", "#") == "#";
        assert std.string.PCRE('^b', [ 'multiline' ]).replace("a\nb", "#") == "a\n#";
        assert std.string.PCRE('a b', [ 'extended', 'caseless' ]).replace("AB", "#") == "#";

        // Empty matches are expanded the same way with or without options.
        assert std.string.PCRE('a*').replace("bab", "-") == "-b--b-";
        assert std.string.PCRE('a*', [ 'caseless' ]).replace("BAB", "-") == "-B--B-";

        // An unset group in the replacement is an error, which must not depend
        // on the options either.
        var M_unset = std.string.PCRE('(a)|(b)', [ 'multiline' ]);
        assert M_unset.replace("b", '<$2>') == "<b>";
        assert catch( M_unset.replace("a", '<$2>') ) != null;

        assert std.string.iconv("UTF-16", "") == "";
        assert catch( std.string.iconv("invalid encoding", "") ) != null;
        assert catch( std.string.iconv("UTF-8", "", "invalid encoding") ) != null;
        assert std.string.iconv("GB18030", "CAT猫") == "\x43\x41\x54\xC3\xA8";
        assert std.string.iconv("SHIFT-JIS", "CAT猫") == "\x43\x41\x54\x94\x4C";
        assert std.string.iconv("UTF-8", "\x43\x41\x54\xC3\xA8", "GB18030") == "CAT猫";
        assert std.string.iconv("UTF-8", "\x43\x41\x54\x94\x4C", "SHIFT-JIS") == "CAT猫";

        // Additional boundary cases.
        assert std.string.slice("", 0) == "";
        assert std.string.slice("", 0, 0) == "";
        assert std.string.slice("", 0, 1) == "";
        assert std.string.slice("hello", 1, -1) == "";
        assert std.string.slice("hello", 1, 0) == "";
        assert std.string.slice("hello", -1, -1) == "";
        assert std.string.slice("hello", -9, 0) == "";
        assert std.string.slice("hello", -9, 2) == "";
        assert std.string.slice("hello", -9, 5) == "h";
        assert std.string.slice("hello", -9, 7) == "hel";
        assert std.string.slice("hello", std.numeric.integer_max, -1) == "";

        assert std.string.replace_slice("hello", 2, null, "##") == "he##";
        assert std.string.replace_slice("hello", 2, 0, "##") == "he##llo";
        assert std.string.replace_slice("hello", -9, 0, "##") == "##hello";
        assert std.string.replace_slice("hello", -2, 1, "01234", 99) == "helo";
        assert std.string.replace_slice("hello", -2, 1, "01234", -9) == "hel01234o";
        assert std.string.replace_slice("hello", -2, 1, "01234", 1, -1) == "helo";

        assert std.string.compare("abcd", "abcc", null) >  0;
        assert std.string.compare("abcd", "abcd", -1) == 0;
        assert std.string.compare("abcd", "abcc", 0) == 0;

        assert std.string.starts_with("hi", "hello") == false;
        assert std.string.ends_with("hi", "hello") == false;
        assert std.string.starts_with("hello", "hello") == true;
        assert std.string.ends_with("hello", "hello") == true;

        assert std.string.find("hello hello", -5, "lo") == 9;
        assert std.string.find("hello", 0, -1, "h") == null;
        assert std.string.find("hello", 0, -1, "") == 0;
        assert std.string.rfind("hello hello", -6, "lo") == 9;
        assert std.string.rfind("hello", 0, -1, "h") == null;
        assert std.string.rfind("hello", 0, -1, "") == 0;
        assert std.string.replace("hello hello", -5, "llo", "X") == "hello heX";
        assert std.string.replace("hello", 2, 0, "l", "L") == "hello";
        assert std.string.replace("hello", 2, null, "l", "L") == "heLLo";
        assert std.string.replace("hello", 2, 3, "l", "L") == "heLLo";

        assert std.string.find_any_of("hello", -3, "aeiou") == 4;
        assert std.string.find_any_of("hello", 1, -1, "aeiou") == null;
        assert std.string.rfind_any_of("hello", -3, "aeiou") == 4;
        assert std.string.rfind_any_of("hello", 1, -1, "aeiou") == null;
        assert std.string.find_not_of("hello", -3, "lo") == null;
        assert std.string.find_not_of("hello", 1, -1, "lo") == null;
        assert std.string.rfind_not_of("hello", -3, "lo") == null;
        assert std.string.rfind_not_of("hello", 1, -1, "lo") == null;

        assert std.string.trim("  hi  ", "") == "  hi  ";
        assert std.string.trim(" \t ") == "";
        assert std.string.trim("ab", "ab") == "";
        assert std.string.triml("aaaa", "a") == "";
        assert std.string.trimr("aaaa", "a") == "";
        assert std.string.triml("aaaa", "") == "aaaa";
        assert std.string.trimr("aaaa", "") == "aaaa";

        assert std.string.padl("abcdef", 8) == "  abcdef";
        assert std.string.padr("abcdef", 8) == "abcdef  ";
        assert std.string.padl("hello", 5) == "hello";
        assert std.string.padr("hello", 5) == "hello";
        assert std.string.padl("hello", 7, "ab") == "abhello";
        assert std.string.padr("hello", 8, "ab") == "helloab";
        assert catch( std.string.padl("hello", 10, "") ) != null;
        assert catch( std.string.padr("hello", 10, "") ) != null;

        assert std.string.to_upper("a1!z") == "A1!Z";
        assert std.string.to_lower("A1!Z") == "a1!z";
        assert std.string.to_upper("a\xFFz") == "A\xFFZ";
        assert std.string.to_lower("A\xFFZ") == "a\xFFz";

        assert std.string.translate("hello", "el") == "ho";
        assert std.string.translate("hello", "el", null) == "ho";
        assert std.string.translate("hello", "el", "a") == "hao";
        assert std.string.translate("hello", "el", "abcdefg") == "habbo";
        assert std.string.translate("hello", "xyz") == "hello";

        assert catch( std.string.explode("abc", "", 0) ) != null;
        assert catch( std.string.explode("abc", "", -1) ) != null;
        assert std.string.explode("aa``bb", "``", 1) == [ "aa``bb" ];
        assert std.string.explode("abc", "", 1) == [ "abc" ];
        assert std.string.implode([ ]) == "";
        assert std.string.implode([ "a", "b" ]) == "ab";
        assert catch( std.string.implode([ 1, 2 ]) ) != null;

        assert std.string.hex_encode("hi", "\r\n") == "68\r\n69";
        assert std.string.hex_decode(" \t\r\n") == "";
        assert catch( std.string.hex_decode("6 8") ) != null;
        assert catch( std.string.base32_decode("NBSW Y3DP") ) != null;
        assert std.string.base32_decode("NBSWY3DP NBSWY3DP") == "hellohello";
        assert catch( std.string.base64_decode("aGV sbG8=") ) != null;
        assert std.string.base64_decode("aGVs bG8= aGVs bG8=") == "hellohello";
        assert catch( std.string.base64_decode("aGVsbG8") ) != null;
        assert catch( std.string.base64_decode("aG=sbG8=") ) != null;
        assert catch( std.string.base64_decode("====") ) != null;
        assert catch( std.string.base32_decode("NBSWY3D===") ) != null;
        assert catch( std.string.base32_decode("NBSWY3D!") ) != null;

        assert std.string.url_decode("abc!*'();:@&=+$,/?#[]-._~") == "abc!*'();:@&=+$,/?#[]-._~";
        assert std.string.url_query_decode("a+b%20c") == "a b c";
        assert catch( std.string.url_decode("%") ) != null;
        assert catch( std.string.url_decode("%2") ) != null;
        assert catch( std.string.url_decode("%zz") ) != null;
        assert std.string.url_decode("%00%7F%80") == "\x00\x7F\x80";

        // UTF-8 boundary code points and invalid sequences.
        assert std.string.utf8_validate("\x00") == true;
        assert std.string.utf8_validate("\xC2\x80") == true;        // U+0080
        assert std.string.utf8_validate("\xE0\xA0\x80") == true;    // U+0800
        assert std.string.utf8_validate("\xF0\x90\x80\x80") == true;  // U+10000
        assert std.string.utf8_validate("\xF4\x8F\xBF\xBF") == true;  // U+10FFFF
        assert std.string.utf8_validate("\xE0\x80\x80") == false;  // overlong
        assert std.string.utf8_validate("\xED\xA0\x80") == false;  // surrogate
        assert std.string.utf8_validate("\xF4\x90\x80\x80") == false;  // > U+10FFFF
        assert std.string.utf8_validate("\xE4\xB8") == false;      // truncated

        assert std.string.utf8_encode(0) == "\x00";
        assert std.string.utf8_encode(0x7F) == "\x7F";
        assert std.string.utf8_encode(0x80) == "\xC2\x80";
        assert std.string.utf8_encode(0x800) == "\xE0\xA0\x80";
        assert std.string.utf8_encode(0x10000) == "\xF0\x90\x80\x80";
        assert std.string.utf8_encode(0x10FFFF) == "\xF4\x8F\xBF\xBF";
        assert catch( std.string.utf8_encode(0xD800) ) != null;
        assert catch( std.string.utf8_encode(0xDFFF) ) != null;
        assert catch( std.string.utf8_encode(0x110000) ) != null;
        assert catch( std.string.utf8_encode(-1) ) != null;
        assert std.string.utf8_encode(0xD800, true) == "\uFFFD";
        assert std.string.utf8_encode(-1, true) == "\uFFFD";

        assert std.string.utf8_decode("\x00\x7F") == [ 0, 127 ];
        assert std.string.utf8_decode("\xC2\x80\xE0\xA0\x80\xF0\x90\x80\x80") == [ 0x80, 0x800, 0x10000 ];
        assert catch( std.string.utf8_decode("\xE0\x80\x80") ) != null;
        assert catch( std.string.utf8_decode("\xED\xA0\x80") ) != null;
        assert catch( std.string.utf8_decode("\xF4\x90\x80\x80") ) != null;
        assert catch( std.string.utf8_decode("\xE4\xB8") ) != null;
        assert std.string.utf8_decode("\xED\xA0\x80", true) == [ 0xED, 0xA0, 0x80 ];
        assert std.string.utf8_decode("\xE4\xB8", true) == [ 0xE4, 0xB8 ];

        assert catch( std.string.format("$") ) != null;
        assert catch( std.string.format("$x") ) != null;
        assert catch( std.string.format("${") ) != null;
        assert std.string.format("x${}y") == "xy";
        assert std.string.format("$9") == "(no arg)";
        assert std.string.format("${12}", 'a', 'b') == "(no arg)";
        assert std.string.format("${2}", 'a', 'b') == "b";
        assert std.string.format("${102}", 'a', 'b') == "(no arg)";

        assert catch( std.string.pcre_find("abc", "(") ) != null;
        assert catch( std.string.pcre_find("abc", "a", [ "bogus" ]) ) != null;
        assert catch( std.string.PCRE("a", [ "bogus" ]) ) != null;
        assert std.string.pcre_find("abc123def", 2, 4, '\d+') == [ 3, 3 ];
        assert std.string.pcre_find("abc123", -3, '\d+') == [ 3, 3 ];
        assert std.string.pcre_match("ABC", 'abc', [ 'caseless' ]) == [ "ABC" ];
        assert std.string.pcre_match("abc123def", 3, 3, '\d+') == [ "123" ];
        assert std.string.pcre_replace("abc123def456", 3, 6, '\d+', 'X') == "abcXdef456";
        assert std.string.pcre_replace("abc123def456", -6, '\d+', 'X') == "abc123defX";

        assert catch( std.string.iconv("UTF-8", "\xFF") ) != null;
        assert catch( std.string.iconv("UTF-8", "\xC3") ) != null;

        assert std.string.visual_length("") == 0;
        assert std.string.visual_length("hello world") == 11;
        assert catch( std.string.visual_length("a\tb") ) != null;
        assert catch( std.string.visual_length("a\nb") ) != null;
        assert catch( std.string.visual_length("\xFF") ) != null;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
