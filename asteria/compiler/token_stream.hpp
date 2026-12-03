// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_COMPILER_TOKEN_STREAM_
#define ASTERIA_COMPILER_TOKEN_STREAM_

#include "../fwd.hpp"
#include "../recursion_sentry.hpp"
#include "token.hpp"
namespace asteria {

class Token_Stream
  {
  private:
    Compiler_Options m_opts;
    Recursion_Sentry m_sentry;
    cow_vector<Token> m_rtoks;  // stored in reverse order
    Source_Location m_terminus;

  public:
    explicit Token_Stream(const Compiler_Options& opts) noexcept
      :
        m_opts(opts)
      {
      }

  public:
    Token_Stream(const Token_Stream&) = delete;
    Token_Stream& operator=(const Token_Stream&) & = delete;
    ~Token_Stream();

    // This provides stack overflow protection.
    Recursion_Sentry
    copy_recursion_sentry() const
      {
        return this->m_sentry;
      }

    const void*
    get_recursion_base() const noexcept
      {
        return this->m_sentry.get_base();
      }

    void
    set_recursion_base(const void* base) noexcept
      {
        this->m_sentry.set_base(base);
      }

    // These are accessors and modifiers of options for parsing.
    const Compiler_Options&
    get_options() const noexcept
      {
        return this->m_opts;
      }

    Compiler_Options&
    mut_options() noexcept
      {
        return this->m_opts;
      }

    void
    set_options(const Compiler_Options& opts) noexcept
      {
        this->m_opts = opts;
      }

    // These are accessors and modifiers of tokens in this stream.
    bool
    empty() const noexcept
      {
        return this->m_rtoks.empty();
      }

    size_t
    size() const noexcept
      {
        return this->m_rtoks.size();
      }

    const Token*
    peek_opt(size_t offset = 0) const noexcept
      {
        return this->m_rtoks.ptr(this->m_rtoks.size() + ~offset);
      }

    void
    shift(size_t count = 1) noexcept
      {
        this->m_rtoks.pop_back(count);
      }

    void
    clear() noexcept
      {
        this->m_rtoks.clear();
      }

    const cow_string&
    file() const noexcept
      {
        return this->m_terminus.file();
      }

    const Source_Location&
    next_sloc() const noexcept
      {
        return this->m_rtoks.empty() ? m_terminus : this->m_rtoks.back().sloc();
      }

    // This function parses characters from the input stream and fills
    // tokens into `*this`. The contents of `*this` are destroyed
    // This function throws a `Compiler_Error` upon failure.
    void
    reload(const cow_string& file, int start_line, tinyfmt&& cbuf);
  };

}  // namespace asteria
#endif
