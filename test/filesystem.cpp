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

        const chars = "0123456789abcdefghijklmnopqrstuvwxyz";
        // We presume these random strings will never match any real files.
        var dname = ".filesystem-test_dir_" + std.string.implode(std.array.shuffle(std.string.explode(chars)));
        var fname = ".filesystem-test_file_" + std.string.implode(std.array.shuffle(std.string.explode(chars)));

        assert std.filesystem.get_properties(dname) == null;
        assert std.filesystem.get_properties(fname) == null;

        assert std.filesystem.create_directory(dname) == 1;
        assert std.filesystem.get_properties(dname).is_directory == true;
        assert std.filesystem.create_directory(dname) == 0;

        std.filesystem.append(dname + "/f1", "1");
        std.filesystem.append(dname + "/f2", "2");
        assert std.filesystem.create_directory(dname + "/f3") == 1;
        std.filesystem.append(dname + "/f3/a", "3");
        assert std.filesystem.create_directory(dname + "/f4") == 1;
        assert std.filesystem.create_directory(dname + "/f4/f5") == 1;
        std.filesystem.append(dname + "/f4/f5/a", "4");
        std.filesystem.append(dname + "/f4/f5/b", "5");
        assert std.array.sort(std.array.copy_keys(std.filesystem.list(dname))) == ["f1","f2","f3","f4"];

        assert std.filesystem.remove_recursive(dname + "/f1") == 1;
        assert std.filesystem.remove_recursive(dname + "/f1") == 0;

        std.filesystem.move(dname + "/f5", dname + "/f2");
        assert catch( std.filesystem.move(dname + "/f5", dname + "/f2") ) != null;
        assert std.array.sort(std.array.copy_keys(std.filesystem.list(dname))) == ["f3","f4","f5"];

        assert catch( std.filesystem.remove(dname) ) != null;
        assert catch( std.filesystem.remove_directory(dname) ) != null;
        assert std.filesystem.remove_recursive(dname) == 8;
        assert std.filesystem.remove_directory(dname) == 0;

        assert catch( std.filesystem.read("/nonexistent") == null ) != null;
        std.filesystem.append(fname, "@@@@$$", true);  // "@@@@$$"
        assert std.filesystem.get_properties(fname).is_directory == false;
        assert std.filesystem.get_properties(fname).size == 6;
        std.filesystem.write(fname, "hello");  // "hello"
        assert std.filesystem.get_properties(fname).size == 5;
        std.filesystem.write(fname, 3, "HELLO");  // "helHELLO"
        assert std.filesystem.get_properties(fname).size == 8;
        std.filesystem.write(fname, 5, "#");  // "helHE#"
        assert std.filesystem.get_properties(fname).size == 6;

        std.filesystem.append(fname, "??");  // "helHE#??"
        assert std.filesystem.get_properties(fname).size == 8;
        std.filesystem.append(fname, "!!");  // "helHE#??!!"
        assert std.filesystem.get_properties(fname).size == 10;
        assert catch( std.filesystem.append(fname, "!!", true) ) != null;

        assert std.filesystem.read(fname) == "helHE#??!!";
        assert std.filesystem.read(fname, 2) == "lHE#??!!";
        assert std.filesystem.read(fname, 1000) == "";
        assert std.filesystem.read(fname, 2, 1000) == "lHE#??!!";
        assert std.filesystem.read(fname, 2, 3) == "lHE";

        std.filesystem.copy(fname + ".2", fname);
        assert std.filesystem.read(fname + ".2") == "helHE#??!!";

        std.filesystem.symlink(fname + ".3", fname);
        assert std.filesystem.read(fname + ".3") == "helHE#??!!";

        var data = "";
        var appender = func(off, str) { data += str;  };
        assert catch( std.filesystem.stream("/nonexistent", appender) ) != null;
        assert std.filesystem.stream(fname, appender) == 10;
        assert data == "helHE#??!!";
        data = "";
        assert std.filesystem.stream(fname, appender, 2) == 8;
        assert data == "lHE#??!!";
        data = "";
        assert std.filesystem.stream(fname, appender, 1000) == 0;
        assert data == "";
        data = "";
        assert std.filesystem.stream(fname, appender, 2, 1000) == 8;
        assert data == "lHE#??!!";
        data = "";
        assert std.filesystem.stream(fname, appender, 2, 3) == 3;
        assert data == "lHE";

        assert catch( std.filesystem.create_directory(fname) ) != null;
        assert std.filesystem.remove(fname) == 1;
        assert std.filesystem.remove(fname) == 0;
        assert std.filesystem.remove(fname + ".2") == 1;
        assert std.filesystem.remove(fname + ".3") == 1;

        assert std.filesystem.create_directory(fname) == 1;
        assert catch( std.filesystem.remove(fname) ) != null;
        assert std.filesystem.remove_directory(fname) == 1;

        // Additional boundary cases.
        var d2 = ".filesystem-test_misc_" + std.string.implode(std.array.shuffle(std.string.explode(chars)));
        assert std.filesystem.create_directory(d2) == 1;
        assert std.filesystem.create_directory(d2 + "/sub") == 1;
        std.filesystem.append(d2 + "/a.txt", "AAA");
        std.filesystem.append(d2 + "/b.txt", "BBB");
        std.filesystem.symlink(d2 + "/link", "a.txt");

        // Some systems (such as MSYS2 without native symlinks) create a copy
        // instead of a symbolic link.
        const real_symlink = std.filesystem.get_properties(d2 + "/link").is_symlink;

        var rp = std.filesystem.get_real_path(d2 + "/a.txt");
        assert typeof rp == "string";
        assert std.string.ends_with(rp, "/" + d2 + "/a.txt");
        if(real_symlink)
          assert std.filesystem.get_real_path(d2 + "/link") == rp;
        assert std.filesystem.get_real_path(d2 + "/nonexistent") == null;
        try {
          assert std.filesystem.get_real_path("") == null;
        }
        catch(e) {
          // Some systems treat an empty path as invalid instead of absent.
        }

        var pr = std.filesystem.get_properties(d2 + "/a.txt");
        assert countof pr == 9;
        assert typeof pr.device == "integer";
        assert typeof pr.inode == "integer";
        assert typeof pr.link_count == "integer";
        assert typeof pr.is_directory == "boolean";
        assert typeof pr.is_symlink == "boolean";
        assert typeof pr.size == "integer";
        assert typeof pr.size_on_disk == "integer";
        assert typeof pr.time_accessed == "integer";
        assert typeof pr.time_modified == "integer";
        assert pr.is_directory == false;
        assert pr.is_symlink == false;
        assert pr.link_count == 1;
        assert pr.size == 3;
        assert pr.size_on_disk >= 0;
        assert pr.time_accessed > 0;
        assert pr.time_modified > 0;

        var prs = std.filesystem.get_properties(d2 + "/link");
        assert prs.is_symlink == real_symlink;
        assert prs.is_directory == false;
        assert prs.size >= 0;
        var prd = std.filesystem.get_properties(d2 + "/sub");
        assert prd.is_directory == true;
        assert prd.is_symlink == false;
        assert prd.link_count >= 1;

        var ls = std.filesystem.list(d2);
        assert std.array.sort(std.array.copy_keys(ls)) == [ "a.txt", "b.txt", "link", "sub" ];
        assert ls."a.txt".is_directory == false;
        assert ls."a.txt".is_symlink == false;
        assert typeof ls."a.txt".inode == "integer";
        assert ls.sub.is_directory == true;
        assert ls.sub.is_symlink == false;
        assert ls.link.is_symlink == real_symlink;
        assert ls.link.is_directory == false;
        assert std.filesystem.list(d2 + "/nonexistent") == null;
        assert catch( std.filesystem.list(d2 + "/a.txt") ) != null;

        assert std.array.sort(std.filesystem.glob(d2 + "/*.txt")) == [ d2 + "/a.txt", d2 + "/b.txt" ];
        assert std.filesystem.glob(d2 + "/*/") == [ d2 + "/sub/" ];
        assert std.filesystem.glob(d2 + "/no-such-*") == [];

        assert catch( std.filesystem.read(d2 + "/a.txt", -1) ) != null;
        assert catch( std.filesystem.stream(d2 + "/a.txt", func(off, s) = null, -1) ) != null;
        assert catch( std.filesystem.write(d2 + "/a.txt", -1, "x") ) != null;
        assert catch( std.filesystem.copy(d2 + "/subcopy", d2 + "/sub") ) != null;
        std.filesystem.remove(d2 + "/subcopy");
        assert catch( std.filesystem.copy(d2 + "/x", d2 + "/no-such-src") ) != null;
        assert catch( std.filesystem.remove_directory(d2 + "/a.txt") ) != null;

        assert std.filesystem.remove_recursive(d2) == 5;
        assert std.filesystem.get_properties(d2) == null;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
