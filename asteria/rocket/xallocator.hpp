// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_XALLOCATOR_
#define ASTERIA_ROCKET_XALLOCATOR_

#include "fwd.hpp"
namespace asteria {

#include "details/xallocator.ipp"

template<typename allocT>
struct allocator_wrapper_base_for
  :
    conditional<
      is_final<allocT>::value,
      details_xallocator::final_wrapper<allocT>,
      allocT>
  {
  };

template<typename allocT>
struct is_nothrow_allocator_propagation_on_copy
  :
    integral_constant<bool,
        !allocator_traits<allocT>::propagate_on_container_copy_assignment::value
        || is_nothrow_copy_assignable<allocT>::value>
  {
  };

template<typename allocT>
struct is_nothrow_allocator_propagation_on_move
  :
    integral_constant<bool,
        !allocator_traits<allocT>::propagate_on_container_move_assignment::value
        || is_nothrow_move_assignable<allocT>::value>
  {
  };

template<typename allocT>
struct is_nothrow_allocator_propagation_on_swap
  :
    integral_constant<bool,
        !allocator_traits<allocT>::propagate_on_container_swap::value
        || is_nothrow_swappable<allocT>::value>
  {
  };

template<typename allocT>
void
propagate_allocator_on_copy(allocT& lhs, const allocT& rhs)
      noexcept(is_nothrow_allocator_propagation_on_copy<allocT>::value)
  {
    details_xallocator::propagate<allocT>(
        typename conditional<
          allocator_traits<allocT>::propagate_on_container_copy_assignment::value,
          details_xallocator::propagate_copy_tag,
          details_xallocator::propagate_none_tag>::type(),
        lhs, rhs);
  }

template<typename allocT>
void
propagate_allocator_on_move(allocT& lhs, allocT& rhs)
      noexcept(is_nothrow_allocator_propagation_on_move<allocT>::value)
  {
    details_xallocator::propagate<allocT>(
        typename conditional<
          allocator_traits<allocT>::propagate_on_container_move_assignment::value,
          details_xallocator::propagate_move_tag,
          details_xallocator::propagate_none_tag>::type(),
        lhs, rhs);
  }

template<typename allocT>
void
propagate_allocator_on_swap(allocT& lhs, allocT& rhs)
      noexcept(is_nothrow_allocator_propagation_on_swap<allocT>::value)
  {
    details_xallocator::propagate<allocT>(
        typename conditional<
          allocator_traits<allocT>::propagate_on_container_swap::value,
          details_xallocator::propagate_swap_tag,
          details_xallocator::propagate_none_tag>::type(),
        lhs, rhs);
  }

template<typename allocT>
struct is_std_allocator
  :
    false_type
  {
  };

template<typename valueT>
struct is_std_allocator<::std::allocator<valueT>>
  :
    true_type
  {
  };

}  // namespace asteria
#endif
