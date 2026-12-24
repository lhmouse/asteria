// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_ASCII_NUMGET_
#define ASTERIA_ROCKET_ASCII_NUMGET_

#include "fwd.hpp"
namespace asteria {

class ascii_numget
  {
  private:
    // Configuration
    char m_rdxp = '.';
    union {
      uint32_t m_packed_bits = 0;
      struct {
        uint8_t m_ovfl : 1;  // out of range; MSB lost
        uint8_t m_udfl : 1;  // too small; truncated to zero
        uint8_t m_inxct : 1;  // LSB lost
        uint8_t m_sign : 1;
        uint8_t m_cls : 3;
        uint8_t m_base;
        uint8_t m_rem;  // LSB: nonzero residual; upper bits: residual high bits
      };
    };
    int64_t m_exp = 0;
    uint64_t m_mant = 0;

  public:
    // Initializes the value zero.
    ascii_numget() noexcept = default;

    ascii_numget(const ascii_numget&) = delete;
    ascii_numget& operator=(const ascii_numget&) = delete;

  public:
    // accessors
    bool
    overflowed() const noexcept
      {
        return this->m_ovfl;
      }

    bool
    underflowed() const noexcept
      {
        return this->m_udfl;
      }

    bool
    inexact() const noexcept
      {
        return this->m_inxct;
      }

    void
    clear() noexcept
      {
        this->m_packed_bits = 0;
        this->m_exp = 0;
        this->m_mant = 0;
      }

    // Gets and sets the radix point.
    char
    radix_point() const noexcept
      {
        return this->m_rdxp;
      }

    void
    set_radix_point(char rdxp) noexcept
      {
        this->m_rdxp = rdxp;
      }

    // * boolean as `true` or `false`
    size_t
    parse_TB(const char* str, size_t len) noexcept;

    // * unsigned 64-bit integer in binary
    size_t
    parse_BU(const char* str, size_t len) noexcept;

    // * unsigned 64-bit integer in hexadecimal
    size_t
    parse_XU(const char* str, size_t len) noexcept;

    // * unsigned 64-bit integer in decimal
    size_t
    parse_DU(const char* str, size_t len) noexcept;

    // * signed 64-bit integer in binary
    size_t
    parse_BI(const char* str, size_t len) noexcept;

    // * signed 64-bit integer in hexadecimal
    size_t
    parse_XI(const char* str, size_t len) noexcept;

    // * signed 64-bit integer in decimal
    size_t
    parse_DI(const char* str, size_t len) noexcept;

    // * IEEE-754 double-precision number number in binary
    size_t
    parse_BD(const char* str, size_t len) noexcept;

    // * IEEE-754 double-precision number number in hexadecimal
    size_t
    parse_XD(const char* str, size_t len) noexcept;

    // * IEEE-754 double-precision number number in decimal
    size_t
    parse_DD(const char* str, size_t len) noexcept;

    // * unsigned 64-bit integer in any format
    size_t
    parse_U(const char* str, size_t len) noexcept;

    // * signed 64-bit integer in any format
    size_t
    parse_I(const char* str, size_t len) noexcept;

    // * IEEE-754 double-precision in any format
    size_t
    parse_D(const char* str, size_t len) noexcept;

    // * unsigned 64-bit integer
    void
    cast_U(uint64_t& value, uint64_t min, uint64_t max) noexcept;

    // * signed 64-bit integer
    void
    cast_I(int64_t& value, int64_t min, int64_t max) noexcept;

    // * IEEE-754 single-precision number
    void
    cast_F(float& value, float min, float max) noexcept;

    // * IEEE-754 double-precision number
    void
    cast_D(double& value, double min, double max) noexcept;

    // These functions delegate to those above. These are designed to
    // take strings in any format.
    void
    get(bool& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_TB(str, len);
        int64_t temp;
        this->cast_I(temp, -1, 0);
        value = temp < 0;
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(void*& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_XU(str, len);
        uint64_t temp;
        constexpr auto min = numeric_limits<uintptr_t>::min();
        constexpr auto max = numeric_limits<uintptr_t>::max();
        this->cast_U(temp, min, max);
        value = reinterpret_cast<void*>(static_cast<uintptr_t>(temp));
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(unsigned char& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_U(str, len);
        uint64_t temp;
        constexpr auto min = numeric_limits<unsigned char>::min();
        constexpr auto max = numeric_limits<unsigned char>::max();
        this->cast_U(temp, min, max);
        value = static_cast<unsigned char>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(signed char& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_I(str, len);
        int64_t temp;
        constexpr auto min = numeric_limits<signed char>::min();
        constexpr auto max = numeric_limits<signed char>::max();
        this->cast_I(temp, min, max);
        value = static_cast<signed char>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(unsigned short& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_U(str, len);
        uint64_t temp;
        constexpr auto min = numeric_limits<unsigned short>::min();
        constexpr auto max = numeric_limits<unsigned short>::max();
        this->cast_U(temp, min, max);
        value = static_cast<unsigned short>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(short& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_I(str, len);
        int64_t temp;
        constexpr auto min = numeric_limits<short>::min();
        constexpr auto max = numeric_limits<short>::max();
        this->cast_I(temp, min, max);
        value = static_cast<short>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(unsigned int& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_U(str, len);
        uint64_t temp;
        constexpr auto min = numeric_limits<unsigned int>::min();
        constexpr auto max = numeric_limits<unsigned int>::max();
        this->cast_U(temp, min, max);
        value = static_cast<unsigned int>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(int& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_I(str, len);
        int64_t temp;
        constexpr auto min = numeric_limits<int>::min();
        constexpr auto max = numeric_limits<int>::max();
        this->cast_I(temp, min, max);
        value = static_cast<int>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(unsigned long& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_U(str, len);
        uint64_t temp;
        constexpr auto min = numeric_limits<unsigned long>::min();
        constexpr auto max = numeric_limits<unsigned long>::max();
        this->cast_U(temp, min, max);
        value = static_cast<unsigned long>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(long& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_I(str, len);
        int64_t temp;
        constexpr auto min = numeric_limits<long>::min();
        constexpr auto max = numeric_limits<long>::max();
        this->cast_I(temp, min, max);
        value = static_cast<long>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(unsigned long long& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_U(str, len);
        uint64_t temp;
        constexpr auto min = numeric_limits<unsigned long long>::min();
        constexpr auto max = numeric_limits<unsigned long long>::max();
        this->cast_U(temp, min, max);
        value = static_cast<unsigned long long>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(long long& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_I(str, len);
        int64_t temp;
        constexpr auto min = numeric_limits<long long>::min();
        constexpr auto max = numeric_limits<long long>::max();
        this->cast_I(temp, min, max);
        value = static_cast<long long>(temp);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(float& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_D(str, len);
        constexpr auto inf = numeric_limits<float>::infinity();
        this->cast_F(value, -inf, +inf);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }

    void
    get(double& value, const char* str, size_t len,
          size_t* accepted_len_opt = nullptr) noexcept
      {
        size_t ac_len = this->parse_D(str, len);
        constexpr auto inf = numeric_limits<double>::infinity();
        this->cast_D(value, -inf, +inf);
        ASTERIA_SET_IF(accepted_len_opt, ac_len);
      }
  };

}  // namespace asteria
#endif
