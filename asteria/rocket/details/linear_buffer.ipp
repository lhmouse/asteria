// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_LINEAR_BUFFER_
#  error Please include <asteria/linear_buffer.hpp> instead.
#endif
namespace details_linear_buffer {

template<typename allocT>
class basic_storage
  :
    private allocator_wrapper_base_for<allocT>::type
  {
  public:
    using allocator_type  = allocT;
    using value_type      = typename allocator_type::value_type;
    using size_type       = typename allocator_traits<allocator_type>::size_type;

  private:
    using allocator_base   = typename allocator_wrapper_base_for<allocator_type>::type;
    using storage_pointer  = typename allocator_traits<allocator_type>::pointer;

  private:
    storage_pointer m_ptr = { };  // pointer to allocated storage
    size_type m_cap = 0;  // size of allocated storage

  public:
    constexpr basic_storage()
          noexcept(is_nothrow_constructible<allocator_type>::value)
      :
        allocator_base()
      {
      }

    explicit constexpr basic_storage(const allocator_type& alloc)
          noexcept(is_nothrow_copy_constructible<allocator_type>::value)
      :
        allocator_base(alloc)
      {
      }

    explicit constexpr basic_storage(allocator_type&& alloc)
          noexcept(is_nothrow_move_constructible<allocator_type>::value)
      :
        allocator_base(move(alloc))
      {
      }

    ~basic_storage()
      {
        this->deallocate();
      }

    basic_storage(const basic_storage&) = delete;
    basic_storage& operator=(const basic_storage&) = delete;

  public:
    const allocator_type&
    as_allocator() const noexcept
      {
        return static_cast<const allocator_base&>(*this);
      }

    allocator_type&
    as_allocator() noexcept
      {
        return static_cast<allocator_base&>(*this);
      }

    const value_type*
    data() const noexcept
      {
        if(!this->m_ptr)
          return nullptr;
        return ::std::addressof(*(this->m_ptr));
      }

    value_type*
    mut_data() noexcept
      {
        if(!this->m_ptr)
          return nullptr;
        return ::std::addressof(*(this->m_ptr));
      }

    size_type
    max_size() const noexcept
      {
        return allocator_traits<allocator_type>::max_size(*this);
      }

    size_type
    capacity() const noexcept
      {
        return this->m_cap;
      }

    ASTERIA_NEVER_INLINE
    size_type
    reserve(size_type goff, size_type eoff, size_type nadd)
      {
        ASTERIA_ASSERT(goff <= eoff);
        ASTERIA_ASSERT(eoff <= this->m_cap);

        // Get the number of characters that have been buffered.
        auto nused = eoff - goff;
        if(ASTERIA_EXPECT(nadd <= this->m_cap - nused)) {
          // If the buffer is large enough for the combined data, shift the string to
          // the beginning to make some room after its the end.
          if(nused != 0)
            ::memmove(::std::addressof(*(this->m_ptr)), ::std::addressof(*(this->m_ptr)) + goff,
                      nused * sizeof(value_type));
        }
        else {
          // If the buffer is not large enough, allocate a new one.
          bool ovr = false;
          size_type cap_new = noadl::addm(nused, nadd, &ovr);
          if(ovr)
            noadl::sprintf_and_throw<length_error>(
                "linear_buffer: arithmetic overflow (`%lld` + `%lld`)",
                static_cast<long long>(nused), static_cast<long long>(nadd));

          if(cap_new > this->max_size())
            noadl::sprintf_and_throw<length_error>(
                "linear_buffer: max size exceeded (`%lld` + `%lld` > `%lld`)",
                static_cast<long long>(nused), static_cast<long long>(nadd),
                static_cast<long long>(this->max_size()));

          cap_new |= 0x1000;
          auto ptr_new = allocator_traits<allocator_type>::allocate(*this, cap_new);
#ifdef ASTERIA_DEBUG
          ::memset(::std::addressof(*ptr_new), 0xA5, cap_new * sizeof(value_type));
#endif
          if(nused != 0)
            ::memcpy(::std::addressof(*ptr_new), ::std::addressof(*(this->m_ptr)) + goff,
                     nused * sizeof(value_type));
          allocator_traits<allocator_type>::deallocate(*this, this->m_ptr, this->m_cap);

          // Set up the new buffer.
          this->m_ptr = move(ptr_new);
          this->m_cap = cap_new;
        }

        // In either case, the string has been moved to the beginning of the buffer.
        ASTERIA_ASSERT(nused + nadd <= this->m_cap);
        return nused;
      }

    void
    deallocate() noexcept
      {
        // If the pointer is null we assume the capacity is zero.
        auto ptr = noadl::exchange(this->m_ptr);
        if(!ptr)
          return;

        // Deallocate the buffer and reset stream offsets.
        allocator_traits<allocator_type>::deallocate(*this, ptr, this->m_cap);
        this->m_cap = 0;
      }

    void
    exchange_with(basic_storage& other) noexcept
      {
        ::std::swap(this->m_ptr, other.m_ptr);
        ::std::swap(this->m_cap, other.m_cap);
      }
  };

}  // namespace details_linear_buffer
