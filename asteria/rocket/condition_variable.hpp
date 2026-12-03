// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_CONDITION_VARIABLE_
#define ASTERIA_ROCKET_CONDITION_VARIABLE_

#include "fwd.hpp"
#include "mutex.hpp"
#include "xassert.hpp"
#include <pthread.h>
#include <time.h>
namespace asteria {

class condition_variable
  {
  private:
    ::pthread_cond_t m_cnd[1] = { PTHREAD_COND_INITIALIZER };

  public:
    condition_variable() = default;

    ~condition_variable()
      {
#if !defined __linux__
        ::pthread_cond_destroy(this->m_cnd);
#endif
      }

    condition_variable(const condition_variable&) = delete;
    condition_variable& operator=(const condition_variable&) = delete;

  public:
    // These interfaces reassemble the condition variable on Windows.
    void
    wait(mutex::unique_lock& lock)
      {
        ASTERIA_ASSERT(lock.m_mtx);

        // Release `lock.m_mtx` before the wait operation, as it might get
        // modified by other threads.
        mutex::unique_lock local_lock;
        local_lock.swap(lock);
        ::pthread_cond_wait(this->m_cnd, local_lock.m_mtx);
        local_lock.swap(lock);
      }

    template<typename durationT>
    void
    wait_for(mutex::unique_lock& lock, const durationT& timeout)
      {
        ASTERIA_ASSERT(lock.m_mtx);

        // Convert the duration to a time point.
        struct timespec ts;
        ::clock_gettime(CLOCK_REALTIME, &ts);
        double secs = static_cast<double>(ts.tv_sec)
                      + static_cast<double>(ts.tv_nsec) * 1.0e-9;

        using ::std::chrono::duration_cast;
        secs += duration_cast<duration<double>>(timeout).count();
        if(secs >= 0x7FFFFFFFFFFFFC00) {
          ts.tv_sec = 0x7FFFFFFFFFFFFC00;
          ts.tv_nsec = 0;
        }
        else if(secs <= 0) {
          ts.tv_sec = 0;
          ts.tv_nsec = 0;
        }
        else {
          secs += 0.999e-9;
          double int_secs = __builtin_trunc(secs);
          ts.tv_sec = static_cast<::time_t>(int_secs);
          ts.tv_nsec = static_cast<long>((secs - int_secs) * 1.0e9);
        }

        // Release `lock.m_mtx` before the wait operation, as it might get
        // modified by other threads.
        mutex::unique_lock local_lock;
        local_lock.swap(lock);
        ::pthread_cond_timedwait(this->m_cnd, local_lock.m_mtx, &ts);
        local_lock.swap(lock);
      }

    void
    notify_one() noexcept
      {
        ::pthread_cond_signal(this->m_cnd);
      }

    void
    notify_all() noexcept
      {
        ::pthread_cond_broadcast(this->m_cnd);
      }
  };

}  // namespace asteria
#endif
