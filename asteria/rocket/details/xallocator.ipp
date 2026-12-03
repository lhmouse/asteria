// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_XALLOCATOR_
#  error Please include <asteria/xallocator.hpp> instead.
#endif
namespace details_xallocator {

template<typename allocT>
class final_wrapper
  {
  private:
    allocT m_alloc;

  public:
    template<typename... paramsT>
    explicit constexpr final_wrapper(paramsT&&... params)
          noexcept(is_nothrow_constructible<allocT, paramsT&&...>::value)
      :
        m_alloc(forward<paramsT>(params)...)
      {
      }

    constexpr operator
    const allocT&() const noexcept
      {
        return this->m_alloc;
      }

    operator
    allocT&() noexcept
      {
        return this->m_alloc;
      }
  };

// don't propagate
struct propagate_none_tag
  {
  }
  constexpr propagate_none;

template<typename allocT>
void
propagate(propagate_none_tag, allocT& /*lhs*/, const allocT& /*rhs*/) noexcept
  {
  }

// propagate_on_container_copy_assignment
struct propagate_copy_tag
  {
  }
  constexpr propagate_copy;

template<typename allocT>
void
propagate(propagate_copy_tag, allocT& lhs, const allocT& rhs) noexcept
  {
    lhs = rhs;
  }

// propagate_on_container_move_assignment
struct propagate_move_tag
  {
  }
  constexpr propagate_move;

template<typename allocT>
void
propagate(propagate_move_tag, allocT& lhs, allocT& rhs) noexcept
  {
    lhs = move(rhs);
  }

// propagate_on_container_swap
struct propagate_swap_tag
  {
  }
  constexpr propagate_swap;

template<typename allocT>
void
propagate(propagate_swap_tag, allocT& lhs, allocT& rhs) noexcept
  {
    noadl::xswap(lhs, rhs);
  }

}  // namespace details_xallocator
