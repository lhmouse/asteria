// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_REFCNT_PTR_
#define ASTERIA_ROCKET_REFCNT_PTR_

#include "fwd.hpp"
#include "xassert.hpp"
#include "xthrow.hpp"
#include "reference_counter.hpp"
#include "xallocator.hpp"
namespace asteria {

template<typename elementT, typename deleterT = default_delete<const elementT>>
class refcnt_base;

template<typename elementT>
class refcnt_ptr;

template<typename charT>
class basic_tinyfmt;

#include "details/refcnt_ptr.ipp"

template<typename elementT, typename deleterT>
class refcnt_base
  :
    public virtual details_refcnt_ptr::refcnt_cJveMKH5bI7L,
    private virtual allocator_wrapper_base_for<deleterT>::type
  {
  public:
    using element_type  = elementT;
    using deleter_type  = deleterT;
    using pointer       = elementT*;

  private:
    using deleter_base  = typename allocator_wrapper_base_for<deleter_type>::type;

  protected:
    [[noreturn]] ASTERIA_NEVER_INLINE
    void
    do_throw_bad_cast(const type_info& to, const type_info& from) const
      {
        noadl::sprintf_and_throw<domain_error>(
              "refcnt_base: bad dynamic cast to type `%s` from type `%s`",
              to.name(), from.name());
      }

  public:
    const deleter_type&
    as_deleter() const noexcept
      {
        return static_cast<const deleter_base&>(*this);
      }

    deleter_type&
    as_deleter() noexcept
      {
        return static_cast<deleter_base&>(*this);
      }

    bool
    unique() const noexcept
      {
        return this->refcnt_cJveMKH5bI7L::unique();
      }

    int
    use_count() const noexcept
      {
        return this->refcnt_cJveMKH5bI7L::use_count();
      }

    int
    add_reference() const noexcept
      {
        return this->refcnt_cJveMKH5bI7L::add_reference();
      }

    int
    drop_reference() const noexcept
      {
        return this->refcnt_cJveMKH5bI7L::drop_reference();
      }

    // Get a smart pointer to myself, like
    //  `std::enable_shared_from_this<T>::shared_from_this()`, with type
    // checking.
    template<typename yelementT = elementT, typename selfT = refcnt_base>
    refcnt_ptr<const yelementT>
    share_this() const
      {
        auto yptr = noadl::static_or_dynamic_cast<const yelementT*, const selfT*>(this);
        if(!yptr)
          this->do_throw_bad_cast(typeid(yelementT), typeid(*this));

        this->refcnt_cJveMKH5bI7L::add_reference();
        return refcnt_ptr<const yelementT>(yptr);
      }

    template<typename yelementT = elementT, typename selfT = refcnt_base>
    refcnt_ptr<yelementT>
    share_this()
      {
        auto yptr = noadl::static_or_dynamic_cast<yelementT*, selfT*>(this);
        if(!yptr)
          this->do_throw_bad_cast(typeid(yelementT), typeid(*this));

        this->refcnt_cJveMKH5bI7L::add_reference();
        return refcnt_ptr<yelementT>(yptr);
      }
  };

template<typename elementT>
class refcnt_ptr
  {
    static_assert(!is_array<elementT>::value, "invalid element type");
    static_assert(!is_reference<elementT>::value, "invalid element type");
    template<typename> friend class refcnt_ptr;

  public:
    using element_type  = elementT;
    using pointer       = elementT*;

  private:
    details_refcnt_ptr::stored_pointer<element_type> m_sth;

  public:
    ASTERIA_CONSTEXPR_INLINE refcnt_ptr(nullptr_t = nullptr) noexcept
      :
        m_sth()
      {
      }

    explicit constexpr refcnt_ptr(pointer ptr) noexcept
      :
        m_sth(ptr)
      {
      }

    template<typename yelementT,
    ASTERIA_ENABLE_IF(is_convertible<typename refcnt_ptr<yelementT>::pointer, pointer>::value)>
    refcnt_ptr(const refcnt_ptr<yelementT>& other) noexcept
      :
        m_sth(other.m_sth.fork())
      {
      }

    template<typename yelementT,
    ASTERIA_ENABLE_IF(is_convertible<typename refcnt_ptr<yelementT>::pointer, pointer>::value)>
    refcnt_ptr(refcnt_ptr<yelementT>&& other) noexcept
      :
        m_sth(other.m_sth.release())
      {
      }

    refcnt_ptr(const refcnt_ptr& other) noexcept
      :
        m_sth(other.m_sth.fork())
      {
      }

    refcnt_ptr(refcnt_ptr&& other) noexcept
      :
        m_sth(other.m_sth.release())
      {
      }

    refcnt_ptr&
    operator=(nullptr_t) & noexcept
      {
        this->reset();
        return *this;
      }

    template<typename yelementT,
    ASTERIA_ENABLE_IF(is_convertible<typename refcnt_ptr<yelementT>::pointer, pointer>::value)>
    refcnt_ptr&
    operator=(const refcnt_ptr<yelementT>& other) & noexcept
      {
        this->reset(other.m_sth.fork());
        return *this;
      }

    template<typename yelementT,
    ASTERIA_ENABLE_IF(is_convertible<typename refcnt_ptr<yelementT>::pointer, pointer>::value)>
    refcnt_ptr&
    operator=(refcnt_ptr<yelementT>&& other) & noexcept
      {
        this->reset(other.m_sth.release());
        return *this;
      }

    refcnt_ptr&
    operator=(const refcnt_ptr& other) & noexcept
      {
        this->reset(other.m_sth.fork());
        return *this;
      }

    refcnt_ptr&
    operator=(refcnt_ptr&& other) & noexcept
      {
        this->reset(other.m_sth.release());
        return *this;
      }

    refcnt_ptr&
    swap(refcnt_ptr& other) noexcept
      {
        this->m_sth.exchange_with(other.m_sth);
        return *this;
      }

  public:
    // 23.11.1.2.4, observers
    bool
    unique() const noexcept
      {
        return this->m_sth.unique();
      }

    int
    use_count() const noexcept
      {
        return this->m_sth.use_count();
      }

    ASTERIA_PURE constexpr
    pointer
    get() const noexcept
      {
        return this->m_sth.get();
      }

    ASTERIA_PURE
    typename add_lvalue_reference<element_type>::type
    operator*() const
      {
        auto ptr = this->get();
        ASTERIA_ASSERT(ptr);
        return *ptr;
      }

    ASTERIA_PURE
    pointer
    operator->() const noexcept
      {
        auto ptr = this->get();
        ASTERIA_ASSERT(ptr);
        return ptr;
      }

    ASTERIA_PURE explicit constexpr operator
    bool() const noexcept
      {
        return static_cast<bool>(this->get());
      }

    ASTERIA_PURE constexpr operator
    pointer() const noexcept
      {
        return this->get();
      }

    // 23.11.1.2.5, modifiers
    pointer
    release() noexcept
      {
        return this->m_sth.release();
      }

    refcnt_ptr&
    reset(pointer ptr = nullptr) noexcept
      {
        this->m_sth.reset(ptr);
        return *this;
      }
  };

template<typename xelementT, typename yelementT>
constexpr
bool
operator==(const refcnt_ptr<xelementT>& lhs, const refcnt_ptr<yelementT>& rhs) noexcept
  {
    return lhs.get() == rhs.get();
  }

template<typename xelementT, typename yelementT>
constexpr
bool
operator!=(const refcnt_ptr<xelementT>& lhs, const refcnt_ptr<yelementT>& rhs) noexcept
  {
    return lhs.get() != rhs.get();
  }

template<typename xelementT, typename yelementT>
constexpr
bool
operator<(const refcnt_ptr<xelementT>& lhs, const refcnt_ptr<yelementT>& rhs)
  {
    return lhs.get() < rhs.get();
  }

template<typename xelementT, typename yelementT>
constexpr
bool
operator>(const refcnt_ptr<xelementT>& lhs, const refcnt_ptr<yelementT>& rhs)
  {
    return lhs.get() > rhs.get();
  }

template<typename xelementT, typename yelementT>
constexpr
bool
operator<=(const refcnt_ptr<xelementT>& lhs, const refcnt_ptr<yelementT>& rhs)
  {
    return lhs.get() <= rhs.get();
  }

template<typename xelementT, typename yelementT>
constexpr
bool
operator>=(const refcnt_ptr<xelementT>& lhs, const refcnt_ptr<yelementT>& rhs)
  {
    return lhs.get() >= rhs.get();
  }

template<typename elementT>
constexpr
bool
operator==(const refcnt_ptr<elementT>& lhs, nullptr_t) noexcept
  {
    return !lhs;
  }

template<typename elementT>
constexpr
bool
operator!=(const refcnt_ptr<elementT>& lhs, nullptr_t) noexcept
  {
    return !!lhs;
  }

template<typename elementT>
constexpr
bool
operator==(nullptr_t, const refcnt_ptr<elementT>& rhs) noexcept
  {
    return !rhs;
  }

template<typename elementT>
constexpr
bool
operator!=(nullptr_t, const refcnt_ptr<elementT>& rhs) noexcept
  {
    return !!rhs;
  }

template<typename elementT>
inline
void
swap(refcnt_ptr<elementT>& lhs, refcnt_ptr<elementT>& rhs)
      noexcept(noexcept(lhs.swap(rhs)))
  {
    lhs.swap(rhs);
  }

template<typename charT, typename elementT>
inline
basic_tinyfmt<charT>&
operator<<(basic_tinyfmt<charT>& fmt, const refcnt_ptr<elementT>& rhs)
  {
    return fmt << rhs.get();
  }

template<typename elementT, typename... paramsT>
inline
refcnt_ptr<elementT>
make_refcnt(paramsT&&... params)
  {
    return refcnt_ptr<elementT>(new elementT(forward<paramsT>(params)...));
  }

template<typename targetT, typename sourceT>
ASTERIA_ALWAYS_INLINE
refcnt_ptr<targetT>
static_pointer_cast(const refcnt_ptr<sourceT>& sptr) noexcept
  {
    refcnt_ptr<targetT> dptr(static_cast<targetT*>(sptr.get()));
    if(dptr)
      dptr->details_refcnt_ptr::refcnt_cJveMKH5bI7L::add_reference();
    return dptr;
  }

template<typename targetT, typename sourceT>
ASTERIA_ALWAYS_INLINE
refcnt_ptr<targetT>
dynamic_pointer_cast(const refcnt_ptr<sourceT>& sptr) noexcept
  {
    refcnt_ptr<targetT> dptr(dynamic_cast<targetT*>(sptr.get()));
    if(dptr)
      dptr->details_refcnt_ptr::refcnt_cJveMKH5bI7L::add_reference();
    return dptr;
  }

template<typename targetT, typename sourceT>
ASTERIA_ALWAYS_INLINE
refcnt_ptr<targetT>
const_pointer_cast(const refcnt_ptr<sourceT>& sptr) noexcept
  {
    refcnt_ptr<targetT> dptr(const_cast<targetT*>(sptr.get()));
    if(dptr)
      dptr->details_refcnt_ptr::refcnt_cJveMKH5bI7L::add_reference();
    return dptr;
  }

template<typename targetT, typename sourceT>
ASTERIA_ALWAYS_INLINE
refcnt_ptr<targetT>
static_pointer_cast(refcnt_ptr<sourceT>&& sptr) noexcept
  {
    refcnt_ptr<targetT> dptr(static_cast<targetT*>(sptr.get()));
    if(dptr)
      sptr.release();
    return dptr;
  }

template<typename targetT, typename sourceT>
ASTERIA_ALWAYS_INLINE
refcnt_ptr<targetT>
dynamic_pointer_cast(refcnt_ptr<sourceT>&& sptr) noexcept
  {
    refcnt_ptr<targetT> dptr(dynamic_cast<targetT*>(sptr.get()));
    if(dptr)
      sptr.release();
    return dptr;
  }

template<typename targetT, typename sourceT>
ASTERIA_ALWAYS_INLINE
refcnt_ptr<targetT>
const_pointer_cast(refcnt_ptr<sourceT>&& sptr) noexcept
  {
    refcnt_ptr<targetT> dptr(const_cast<targetT*>(sptr.get()));
    if(dptr)
      sptr.release();
    return dptr;
  }

}  // namespace asteria
#endif
