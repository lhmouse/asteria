// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_ONCE_FLAG_
#define ASTERIA_ROCKET_ONCE_FLAG_

#include "fwd.hpp"
#include "xassert.hpp"
#include "unique_ptr.hpp"
#include <cxxabi.h>
namespace asteria {

class once_flag
  {
  private:
#if defined _CXXABI_TWEAKS_H
    using Guard = int64_t;
#else
    using Guard = uint64_t;
#endif
    using Sentry = unique_ptr<Guard, decltype(::abi::__cxa_guard_release)*>;
    Guard m_guard = 0;

  public:
    constexpr once_flag() noexcept = default;

    once_flag(const once_flag&) = delete;
    once_flag& operator=(const once_flag&) = delete;

  public:
    bool
    test() const noexcept
      {
        return __atomic_load_n(reinterpret_cast<const char*>(
                               &(this->m_guard)), __ATOMIC_ACQUIRE);
      }

    template<typename funcT, typename... paramsT>
    void
    call(funcT&& func, paramsT&&... params)
      {
        // Try acquiring the guard. If `__atomic_load_n()` returns zero,
        // another thread will have finished initialization.
        if(__atomic_load_n(reinterpret_cast<const char*>(
                           &(this->m_guard)), __ATOMIC_ACQUIRE)
            || (::abi::__cxa_guard_acquire(&(this->m_guard)) == 0))
          return;

        Sentry sentry(&(this->m_guard), ::abi::__cxa_guard_abort);
        forward<funcT>(func) (forward<paramsT>(params)...);
        sentry.get_deleter() = ::abi::__cxa_guard_release;
      }
  };

}  // namespace asteria
#endif
