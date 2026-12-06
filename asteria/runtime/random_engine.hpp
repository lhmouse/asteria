// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_RUNTIME_RANDOM_NUMBER_GENERATOR_
#define ASTERIA_RUNTIME_RANDOM_NUMBER_GENERATOR_

#include "../fwd.hpp"
namespace asteria {

class Random_Engine
  :
    public rcfwd<Random_Engine>
  {
  public:
    // This implements ISAAC (indirection, shift, accumulate, add, and count),
    // a cryptographically secure pseudorandom number generator, designed by
    // Robert J. Jenkins Jr. in 1993. The reference implementation assumes that
    // `long` is a 32-bit type.
    // Reference: https://www.burtleburtle.net/bob/rand/isaac.html
    using result_type  = uint32_t;

  private:
    // https://www.burtleburtle.net/bob/c/rand.h
    struct randctx
      {
        uint32_t randcnt;
        uint32_t randrsl[256];
        uint32_t randmem[256];
        uint32_t randa;
        uint32_t randb;
        uint32_t randc;
      };

    randctx m_ctx;

  public:
    // Creates a PRNG from some external entropy source. It is not necessary
    // to seed this generator explicitly.
    Random_Engine() noexcept;

  private:
    void
    do_isaac() noexcept;

  public:
    Random_Engine(const Random_Engine&) = delete;
    Random_Engine& operator=(const Random_Engine&) & = delete;
    ~Random_Engine();

    // Regenerate the internal buffer from some external entropy source.
    void
    reseed() noexcept;

    // Gets a random 32-bit number.
    uint32_t
    bump() noexcept
      {
        if(ASTERIA_UNEXPECT(this->m_ctx.randcnt == 0)) {
          // Fill in the next round of numbers.
          this->do_isaac();
          this->m_ctx.randcnt = 256;
        }

        uint32_t t = -- this->m_ctx.randcnt;
        ASTERIA_ASSERT(t < 256);
        return this->m_ctx.randrsl[t];
      }

    // This class is a UniformRandomBitGenerator.
    static constexpr
    result_type
    min() noexcept
      {
        return 0;
      }

    static constexpr
    result_type
    max() noexcept
      {
        return UINT32_MAX;
      }

    result_type
    operator()() noexcept
      {
        return this->bump();
      }
  };

}  // namespace asteria
#endif
