// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "utils.hpp"
#include "../asteria/simple_script.hpp"
using namespace ::asteria;

int main()
  {
    // Set a variable in the parent process. It shall not be inherited by a
    // child process if an explicit environment is given to `pipe()`.
    ::setenv("ASTERIA_TEST_CHILD_ENV", "parent", 1);
    ::setenv("ASTERIA_TEST_EMPTY_ENV", "", 1);

    Simple_Script code;
    code.reload_string(
      &__FILE__, __LINE__, &R"__(
///////////////////////////////////////////////////////////////////////////////

        assert std.system.call('true') == 0;
        assert std.system.call('false') != 0;

        try {
          // note this may or may not throw
          var status = std.system.call('./nonexistent-command');
          assert status != 0;
        }
        catch(e)
          assert std.string.find(e, "assertion failure") == null;

        assert std.system.call('bash',
          [ '-c', 'kill -1 $$' ]) == 129;
        assert std.system.call('bash',
          [ '-c', 'kill -9 $$' ]) == 137;

        assert std.system.call('bash',
          [ '-c', 'test $VAR == yes' ], [ 'VAR=yes' ]) == 0;
        assert std.system.call('bash',
          [ '-c', 'test $VAR == yes' ], [ 'VAR=no' ]) != 0;

        assert std.system.pipe('true') == '';
        assert std.system.pipe('false') == null;

        try {
          // note this may or may not throw
          var out = std.system.pipe('./nonexistent-command');
          assert out == null;
        }
        catch(e)
          assert std.string.find(e, "assertion failure") == null;

        assert std.system.pipe('printf', [ '%s %d', 'hello', '123' ]) == "hello 123";
        assert std.system.pipe('tr', [ 'aeiou', '12345' ], 'abcdef') == '1bcd2f';

        // `pipe()` shall inherit the environment of the current process when
        // `envp` is absent, just like `call()` does.
        var env_names = std.array.copy_keys(std.system.get_environment_variables());
        assert countof env_names > 0;
        assert std.string.find(std.system.pipe('env'), env_names[0] + '=') != null;

        // An environment that is explicitly given shall be used instead.
        // The variable set by the harness must not leak into the child.
        var out_1 = std.system.pipe('env', [], [ 'FOO=bar' ], '');
        assert std.string.find(out_1, 'FOO=bar') != null;
        assert std.string.find(out_1, 'ASTERIA_TEST_CHILD_ENV=') == null;

        var out_2 = std.system.pipe('env', [], [], '');
        assert std.string.find(out_2, 'ASTERIA_TEST_CHILD_ENV=') == null;

        // The MSYS and Cygwin runtimes add required variables (such as
        // `MSYSTEM`, `SYSTEMROOT` and `WINDIR`) to the environment of every
        // child process, so the output cannot be compared exactly there.
        const os_name = std.string.to_lower(std.system.get_properties().os);
        if(std.string.compare(os_name, "msys", 4) == 0 ||
           std.string.compare(os_name, "cygwin", 6) == 0) {
          std.debug.logf("explicit child environment is modified by the MSYS/Cygwin runtime");
        }
        else {
          assert out_1 == "FOO=bar\n";
          assert out_2 == '';
        }

        var o = std.system.load_conf(std.string.pcre_replace(__file, '/[^/]*$', '/sample.conf'));
        assert o.key == "value";
        assert o["keys may be quoted"] == 'no need to escape \ in single quotes';
        assert o.utf_text == "\U01F602\U01F602";
        assert o.values.may == "be";
        assert o.values.objects == 42;
        assert o.and == ["can","also","be","arrays"];
        assert o.or == null;
        assert o.long_integers == 0x123456789ABCDEF;
        assert o.binary_integers == 0b10010010;
        assert o.hexadecimal_float == 0x1.23p-62;
        assert o.binary_float == 0b100.0110p3;

        // Verify that a number which is terminated by the end of the file, i.e.
        // without any trailing newline, is parsed properly. `valid_digits` used
        // to be indexed with `-1` at EOF, which was an out-of-bounds access.
        var cname = ".system-test_conf_" + std.string.implode(std.array.shuffle(
          std.string.explode('0123456789abcdefghijklmnopqrstuvwxyz')));
        assert std.filesystem.get_properties(cname) == null;

        std.filesystem.write(cname, 'a = 123');
        assert std.system.load_conf(cname).a == 123;

        std.filesystem.write(cname, 'a = -4');
        assert std.system.load_conf(cname).a == -4;

        std.filesystem.write(cname, 'a = 0x1F');
        assert std.system.load_conf(cname).a == 31;

        std.filesystem.write(cname, 'a = 0b101');
        assert std.system.load_conf(cname).a == 5;

        std.filesystem.write(cname, 'a = 1.5');
        assert std.system.load_conf(cname).a == 1.5;

        std.filesystem.write(cname, 'a = 2e3');
        assert std.system.load_conf(cname).a == 2000;

        std.filesystem.write(cname, 'a = 1.');
        assert catch( std.system.load_conf(cname) ) != null;

        std.filesystem.write(cname, 'a = 1e');
        assert catch( std.system.load_conf(cname) ) != null;

        std.filesystem.write(cname, 'a = 1e+');
        assert catch( std.system.load_conf(cname) ) != null;

        // Malformed UTF-8 shall be rejected. Bytes `0xF8` through `0xFF` used
        // to be taken as the beginning of a sequence of more than four bytes,
        // which was then read into a buffer of four bytes.
        std.filesystem.write(cname, "a = \xFF\x80\x80\x80\x80\x80\x80\x80");
        try {
          std.system.load_conf(cname);
          assert false;
        }
        catch(e)
          assert std.string.find(e, "Invalid UTF-8 sequence") != null;

        std.filesystem.write(cname, "a = \xFC\x80\x80\x80\x80\x80");
        try {
          std.system.load_conf(cname);
          assert false;
        }
        catch(e)
          assert std.string.find(e, "Invalid UTF-8 sequence") != null;

        std.filesystem.write(cname, "a = \xE7\x8C");
        assert catch( std.system.load_conf(cname) ) != null;

        std.filesystem.write(cname, "a = \xC0\x80");
        assert catch( std.system.load_conf(cname) ) != null;

        // Valid multibyte characters shall still be accepted.
        std.filesystem.write(cname, "a = \"\xE7\x8C\xAB\"");
        assert std.system.load_conf(cname).a == "猫";

        assert std.filesystem.remove(cname) == 1;

        // Verify that `random_uuid()` and `random_uuid_v4()` generate valid
        // RFC 4122 version-4 UUIDs. The format is
        // `xxxxxxxx-xxxx-4xxx-Vxxx-xxxxxxxxxxxx` where V must be one of 8, 9,
        // a, or b (the RFC 4122 variant field, bits `10xx`).
        var uuid = std.system.random_uuid();
        assert std.string.pcre_find(uuid, "^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$") != null;

        var uuid2 = std.system.random_uuid_v4();
        assert std.string.pcre_find(uuid2, "^[0-9a-f]{8}-[0-9a-f]{4}-4[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$") != null;
        assert uuid != uuid2;

        // Verify that `random_uuid_v7()` generates valid RFC 9562 version-7
        // UUIDs. The format is `TTTTTTTT-TTTT-7SSS-VPPP-xxxxxxxxxxxx` where T
        // is the Unix timestamp in milliseconds, S is the serial number within
        // the same millisecond, V is the variant (one of 8, 9, a, or b, bits
        // `10xx`) and P is part of the identifier of the current process.
        var uuid7 = std.system.random_uuid_v7();
        assert std.string.pcre_find(uuid7, "^[0-9a-f]{8}-[0-9a-f]{4}-7[0-9a-f]{3}-[89ab][0-9a-f]{3}-[0-9a-f]{12}$") != null;

        // The embedded timestamp shall be close to the current time.
        var digits = std.string.replace(uuid7, "-", "");
        var stamp = std.numeric.parse("0x" + std.string.slice(digits, 0, 12));
        assert std.numeric.abs(stamp - std.chrono.now()) < 60000;

        // Successive UUIDs shall be unique, even when they are generated
        // within the same millisecond, and shall be increasing.
        var prev = uuid7;
        for(var i = 0;  i != 64;  ++i) {
          var next = std.system.random_uuid_v7();
          assert next != prev;
          assert std.string.compare(next, prev) > 0;
          prev = next;
        }

        // Process and environment information.
        var cwd = std.system.get_working_directory();
        assert typeof cwd == "string";
        assert cwd != "";
        assert std.filesystem.get_properties(cwd).is_directory == true;
        assert std.system.get_environment_variable("ASTERIA_TEST_CHILD_ENV") == "parent";
        assert std.system.get_environment_variable("ASTERIA_TEST_EMPTY_ENV") == "";
        assert std.system.get_environment_variable("ASTERIA_TEST_NO_SUCH_VAR_42") == null;
        var envs = std.system.get_environment_variables();
        assert envs.ASTERIA_TEST_CHILD_ENV == "parent";
        assert envs.ASTERIA_TEST_EMPTY_ENV == "";
        assert envs.ASTERIA_TEST_NO_SUCH_VAR_42 == null;

        var props = std.system.get_properties();
        assert countof props == 4;
        assert typeof props.os == "string";
        assert typeof props.kernel == "string";
        assert typeof props.arch == "string";
        assert typeof props.nprocs == "integer";
        assert props.os != "";
        assert props.kernel != "";
        assert props.arch != "";
        assert props.nprocs > 0;

        assert typeof std.system.get_pid() == "integer";
        assert std.system.get_pid() > 0;
        assert typeof std.system.get_ppid() == "integer";
        assert std.system.get_ppid() > 0;
        assert typeof std.system.get_uid() == "integer";
        assert std.system.get_uid() >= 0;
        assert typeof std.system.get_euid() == "integer";
        assert std.system.get_euid() >= 0;

        // Sleep durations that are not positive return immediately.
        assert std.system.sleep(0) == 0;
        assert std.system.sleep(-1) == 0;
        assert std.system.sleep(-0.5) == 0;
        assert std.system.sleep(nan) == 0;
        assert typeof std.system.sleep(1) == "real";
        assert std.system.sleep(1) >= 0;

        assert std.system.call('bash', [ '-c', 'exit 42' ]) == 42;
        assert std.system.call('true', [ ]) == 0;
        assert catch( std.system.call('true', [ 42 ]) ) != null;
        assert std.system.pipe('cat') == '';
        assert std.system.pipe('cat', [ ], null, 'hello') == 'hello';
        assert std.system.pipe('cat', [ ], [ 'FOO=bar' ], 'world') == 'world';
        assert catch( std.system.pipe('true', [ 42 ]) ) != null;

        var cname2 = std.string.format(".system-test_empty-$1", std.system.get_pid());
        std.filesystem.write(cname2, '');
        assert countof std.system.load_conf(cname2) == 0;
        assert catch( std.system.load_conf(cname2 + ".missing") ) != null;
        assert std.filesystem.remove(cname2) == 1;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
