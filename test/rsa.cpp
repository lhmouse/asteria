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

    const data_dir = std.string.pcre_replace(__file, '/rsa\.cpp$', '/rsa');

    var data1 = std.filesystem.read(data_dir / 'data1');
    var sig1 = std.filesystem.read(data_dir / 'data1.sig');

    assert std.string.base64_encode(std.rsa.sign_sha256(data_dir / 'private_key.pem', data1)) == sig1;
    assert std.rsa.verify_sha256(data_dir / 'public_key.pem', data1, std.string.base64_decode(sig1)) == true;

    var sig_md5 = std.rsa.sign_md5(data_dir / 'private_key.pem', data1);
    var sig_sha1 = std.rsa.sign_sha1(data_dir / 'private_key.pem', data1);
    var sig_sha256 = std.rsa.sign_sha256(data_dir / 'private_key.pem', data1);

    assert std.rsa.verify_md5(data_dir / 'public_key.pem', data1, sig_md5) == true;
    assert std.rsa.verify_md5(data_dir / 'public_key.pem', data1 + 'x', sig_md5) == false;
    assert std.rsa.verify_md5(data_dir / 'public_key.pem', data1, sig_sha1) == false;
    assert std.rsa.verify_sha1(data_dir / 'public_key.pem', data1, sig_sha1) == true;
    assert std.rsa.verify_sha1(data_dir / 'public_key.pem', data1 + 'x', sig_sha1) == false;
    assert std.rsa.verify_sha1(data_dir / 'public_key.pem', data1, sig_md5) == false;
    assert std.rsa.verify_sha256(data_dir / 'public_key.pem', data1 + 'x', sig_sha256) == false;
    assert std.string.base64_encode(sig_sha256) == sig1;
    assert countof sig_md5 == countof sig_sha1;
    assert countof sig_sha1 == countof sig_sha256;

    assert std.rsa.verify_md5(data_dir / 'public_key.pem', '', std.rsa.sign_md5(data_dir / 'private_key.pem', '')) == true;
    assert std.rsa.verify_sha1(data_dir / 'public_key.pem', '', std.rsa.sign_sha1(data_dir / 'private_key.pem', '')) == true;
    assert std.rsa.verify_sha256(data_dir / 'public_key.pem', '', std.rsa.sign_sha256(data_dir / 'private_key.pem', '')) == true;

    assert catch( std.rsa.sign_md5(data_dir / 'nonexistent', data1) ) != null;
    assert catch( std.rsa.sign_md5(data_dir / 'public_key.pem', data1) ) != null;
    assert catch( std.rsa.verify_sha256(data_dir / 'private_key.pem', data1, sig_sha256) ) != null;
    assert catch( std.rsa.verify_md5(data_dir / 'nonexistent', data1, sig_md5) ) != null;

///////////////////////////////////////////////////////////////////////////////
      )__");
    code.execute();
  }
