// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#ifndef ASTERIA_ROCKET_COW_VECTOR_
#  error Please include <asteria/cow_vector.hpp> instead.
#endif
namespace details_cow_vector {

using unknown_function  = void (...);

struct storage_header
  {
    mutable reference_counter<int> nref = { };

    unknown_function* dtor;
    size_t bpos;
    size_t epos;
  };

template<typename allocT>
struct basic_storage
  :
    public storage_header,
    public allocator_wrapper_base_for<allocT>::type
  {
    using allocator_type   = allocT;
    using value_type       = typename allocator_type::value_type;
    using size_type        = typename allocator_traits<allocator_type>::size_type;

    size_type nblk;
    union { value_type data[1];  };

    basic_storage(unknown_function* xdtor, const allocator_type& xalloc,
          size_t insert_pos, size_type xnblk)
          noexcept(is_nothrow_copy_constructible<allocator_type>::value)
      :
        allocator_wrapper_base_for<allocT>::type(xalloc),
        nblk(xnblk)
      {
        this->dtor = xdtor;
        this->bpos = insert_pos;
        this->epos = insert_pos;

#ifdef ASTERIA_DEBUG
        ::std::memset(static_cast<void*>(this->data), '*',
                 sizeof(value_type) + (this->nblk - 1) * sizeof(basic_storage));
#endif
      }

    ~basic_storage()
      {
        // Destroy all elements backwards.
        size_t before_bpos = this->bpos - 1;
        for(size_t k = this->epos - 1;  k != before_bpos;  --k)
          allocator_traits<allocator_type>::destroy(*this, this->data + k);

#ifdef ASTERIA_DEBUG
        this->bpos = this->epos = static_cast<size_type>(0xBAD1BEEF);
        ::std::memset(static_cast<void*>(this->data), '~',
                 sizeof(value_type) + (this->nblk - 1) * sizeof(basic_storage));
#endif
      }

    basic_storage(const basic_storage&) = delete;
    basic_storage& operator=(const basic_storage&) = delete;

    static constexpr
    size_type
    min_nblk_for_nelem(size_t nelem) noexcept
      {
        // Note this is correct even when `nelem` is zero, as long as
        // `basic_storage` is larger than `value_type`.
        return ((nelem - 1) * sizeof(value_type) + sizeof(basic_storage) - 1)
                / sizeof(basic_storage) + 1;
      }

    static constexpr
    size_t
    max_nelem_for_nblk(size_type nblk) noexcept
      {
        return (nblk - 1) * sizeof(basic_storage) / sizeof(value_type) + 1;
      }

    size_t
    capacity_before_front() const noexcept
      {
        return this->bpos;
      }

    template<typename... paramsT>
    value_type&
    emplace_front_unchecked(paramsT&&... params)
      {
        ASTERIA_ASSERT_MSG(this->nref.unique(), "shared storage shall not be modified");
        ASTERIA_ASSERT_MSG(this->bpos != 0, "no space for new elements");

        size_t off = this->bpos - 1U;
        allocator_traits<allocator_type>::construct(*this, this->data + off, forward<paramsT>(params)...);
        this->bpos = static_cast<size_type>(off);
        return this->data[off];
      }

    template<typename... paramsT>
    value_type&
    emplace_back_unchecked(paramsT&&... params)
      {
        ASTERIA_ASSERT_MSG(this->nref.unique(), "shared storage shall not be modified");
        ASTERIA_ASSERT_MSG(this->epos < this->max_nelem_for_nblk(this->nblk), "no space for new elements");

        size_t off = this->epos;
        allocator_traits<allocator_type>::construct(*this, this->data + off, forward<paramsT>(params)...);
        this->epos = static_cast<size_type>(off + 1U);
        return this->data[off];
      }

    void
    pop_front_unchecked() noexcept
      {
        ASTERIA_ASSERT_MSG(this->nref.unique(), "shared storage shall not be modified");
        ASTERIA_ASSERT_MSG(this->epos > this->bpos, "no element to pop");

        size_t off = this->bpos;
        this->bpos = static_cast<size_type>(off + 1U);
        allocator_traits<allocator_type>::destroy(*this, this->data + off);
      }

    void
    pop_back_unchecked() noexcept
      {
        ASTERIA_ASSERT_MSG(this->nref.unique(), "shared storage shall not be modified");
        ASTERIA_ASSERT_MSG(this->epos > this->bpos, "no element to pop");

        size_t off = this->epos - 1U;
        this->epos = static_cast<size_type>(off);
        allocator_traits<allocator_type>::destroy(*this, this->data + off);
      }

    void
    rewind_empty_unchecked(size_type pos) noexcept
      {
        ASTERIA_ASSERT_MSG(this->nref.unique(), "shared storage shall not be modified");
        ASTERIA_ASSERT_MSG(this->epos == this->bpos, "storage not empty");

        this->bpos = this->epos = pos;
      }
  };

template<typename allocT, typename storageT>
struct storage_traits
  {
    using allocator_type   = allocT;
    using storage_type     = storageT;
    using value_type       = typename allocator_type::value_type;

    static
    void
    do_transfer(false_type /*movable*/, bool /*trivial*/, bool /*copyable*/,
                storage_type& /*st_new*/, storage_type& /*st_old*/, size_t /*prepend_from*/,
                size_t prepend_count, size_t /*append_from*/, size_t append_count)
      {
        if((prepend_count != 0) || (append_count != 0))
          noadl::sprintf_and_throw<domain_error>(
                "cow_vector: `%s` is not move-constructible",
                typeid(value_type).name());
      }

    static
    void
    do_transfer(true_type /*movable*/, true_type /*trivial*/, bool /*copyable*/,
                storage_type& st_new, storage_type& st_old, size_t prepend_from,
                size_t prepend_count, size_t append_from, size_t append_count)
      {
        if(prepend_count != 0) {
          ::std::memcpy(st_new.data + st_new.bpos - prepend_count,
                        st_old.data + prepend_from,
                        prepend_count * sizeof(value_type));
          st_new.bpos -= prepend_count;
        }

        if(append_count != 0) {
          ::std::memcpy(st_new.data + st_new.epos,
                        st_old.data + append_from,
                        append_count * sizeof(value_type));
          st_new.epos += append_count;
        }
      }

    static
    void
    do_transfer(true_type /*movable*/, false_type /*trivial*/, true_type /*copyable*/,
                storage_type& st_new, storage_type& st_old, size_t prepend_from,
                size_t prepend_count, size_t append_from, size_t append_count)
      {
        if(st_old.nref.unique()) {
          for(size_t k = prepend_from + prepend_count - 1;  k != prepend_from - 1;  --k) {
            allocator_traits<allocator_type>::construct(st_new,
                  st_new.data + st_new.bpos - 1, ::std::move_if_noexcept(st_old.data[k]));
            st_new.bpos --;
          }

          for(size_t k = append_from;  k != append_from + append_count; ++k) {
            allocator_traits<allocator_type>::construct(st_new,
                  st_new.data + st_new.epos, ::std::move_if_noexcept(st_old.data[k]));
            st_new.epos ++;
          }
        }
        else {
          for(size_t k = prepend_from + prepend_count - 1;  k != prepend_from - 1;  --k) {
            allocator_traits<allocator_type>::construct(st_new,
                  st_new.data + st_new.bpos - 1, st_old.data[k]);
            st_new.bpos --;
          }

          for(size_t k = append_from;  k != append_from + append_count; ++k) {
            allocator_traits<allocator_type>::construct(st_new,
                  st_new.data + st_new.epos, st_old.data[k]);
            st_new.epos ++;
          }
        }
      }

    static
    void
    do_transfer(true_type /*movable*/, false_type /*trivial*/, false_type /*copyable*/,
                storage_type& st_new, storage_type& st_old, size_t prepend_from, size_t prepend_count,
                size_t append_from, size_t append_count)
      {
        if(st_old.nref.unique()) {
          for(size_t k = prepend_from + prepend_count - 1;  k != prepend_from - 1;  --k) {
            allocator_traits<allocator_type>::construct(st_new,
                  st_new.data + st_new.bpos - 1, ::std::move(st_old.data[k]));
            st_new.bpos --;
          }

          for(size_t k = append_from;  k != append_from + append_count; ++k) {
            allocator_traits<allocator_type>::construct(st_new,
                  st_new.data + st_new.epos, ::std::move(st_old.data[k]));
            st_new.epos ++;
          }
        }
        else {
          if((prepend_count != 0) || (append_count != 0))
            noadl::sprintf_and_throw<domain_error>(
                  "cow_vector: `%s` is not copy-constructible",
                  typeid(value_type).name());
        }
      }

    static
    void
    dispatch_transfer(storage_type& st_new, storage_type& st_old, size_t prepend_from,
                      size_t prepend_count, size_t append_from, size_t append_count)
      {
        ASTERIA_ASSERT(st_new.bpos <= st_new.epos);
        ASTERIA_ASSERT(st_new.epos <= st_new.max_nelem_for_nblk(st_new.nblk));

        ASTERIA_ASSERT(st_old.bpos <= prepend_from);
        ASTERIA_ASSERT(prepend_from <= st_old.epos);
        ASTERIA_ASSERT(prepend_count <= st_old.epos - prepend_from);
        ASTERIA_ASSERT(prepend_count <= st_new.bpos);
        ASTERIA_ASSERT(st_old.bpos <= append_from);
        ASTERIA_ASSERT(append_from <= st_old.epos);
        ASTERIA_ASSERT(append_count <= st_old.epos - append_from);
        ASTERIA_ASSERT(append_count <= st_new.max_nelem_for_nblk(st_new.nblk) - st_new.epos);

        return do_transfer(
            is_move_constructible<value_type>(),              // movable
            conjunction<is_trivially_copyable<value_type>,
                        is_std_allocator<allocator_type>>(),  // trivial
            is_copy_constructible<value_type>(),              // copyable
            st_new, st_old, prepend_from, prepend_count, append_from, append_count);
      }
  };

template<typename allocT>
class storage_handle
  :
    private allocator_wrapper_base_for<allocT>::type
  {
  public:
    using allocator_type   = allocT;
    using value_type       = typename allocator_type::value_type;
    using size_type        = typename allocator_traits<allocator_type>::size_type;

  private:
    using allocator_base    = typename allocator_wrapper_base_for<allocator_type>::type;
    using storage           = basic_storage<allocator_type>;
    using storage_allocator = typename allocator_traits<allocator_type>::template rebind_alloc<storage>;
    using storage_pointer   = typename allocator_traits<storage_allocator>::pointer;

  private:
    storage_pointer m_qstor = nullptr;

  public:
    constexpr storage_handle()
          noexcept(is_nothrow_constructible<allocator_type>::value)
      :
        allocator_base()
      {
      }

    explicit constexpr storage_handle(const allocator_type& alloc)
          noexcept(is_nothrow_copy_constructible<allocator_type>::value)
      :
        allocator_base(alloc)
      {
      }

    explicit constexpr storage_handle(allocator_type&& alloc)
          noexcept(is_nothrow_move_constructible<allocator_type>::value)
      :
        allocator_base(move(alloc))
      {
      }

#ifdef __cpp_constexpr_dynamic_alloc
    constexpr
#endif
    ~storage_handle()
      {
        this->do_reset(nullptr);
      }

    storage_handle(const storage_handle&) = delete;
    storage_handle& operator=(const storage_handle&) = delete;

  private:
#ifdef __cpp_constexpr_dynamic_alloc
    constexpr
#endif
    void
    do_reset(storage_pointer qstor_new) noexcept
      {
        // Decrement the reference count with acquire-release semantics to prevent
        // races on `*qstor`.
        if(!this->m_qstor && !qstor_new)
          return;

        auto qstor = noadl::exchange(this->m_qstor, qstor_new);
        if(!qstor)
          return;

        if(reinterpret_cast<storage_header&>(*qstor).nref.decrement() == 0)
          (*(reinterpret_cast<void (*)(storage_pointer)>(
                  reinterpret_cast<const storage_header&>(*qstor).dtor)))(qstor);
      }

    ASTERIA_NEVER_INLINE static
    void
    do_destroy_storage(storage_pointer qstor) noexcept
      {
        auto nblk = (*qstor).nblk;
        storage_allocator st_alloc(*qstor);
        noadl::destroy(::std::addressof(*qstor));
        allocator_traits<storage_allocator>::deallocate(st_alloc, qstor, nblk);
      }

  public:
    constexpr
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

    ASTERIA_PURE
    bool
    unique() const noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return false;
        return (*qstor).nref.unique();
      }

    int
    use_count() const noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return 0;
        return (*qstor).nref.get();
      }

    ASTERIA_PURE
    size_type
    capacity_before_front() const noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return 0;
        return reinterpret_cast<const storage_header&>(*qstor).bpos;
      }

    ASTERIA_PURE
    size_type
    capacity() const noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return 0;
        return storage::max_nelem_for_nblk((*qstor).nblk)
               - reinterpret_cast<const storage_header&>(*qstor).bpos;
      }

    size_type
    max_size() const noexcept
      {
        storage_allocator st_alloc(this->as_allocator());
        auto max_nblk = allocator_traits<storage_allocator>::max_size(st_alloc);
        return storage::max_nelem_for_nblk(max_nblk / 2);
      }

    size_type
    check_size_add(size_type base, size_type add) const
      {
        bool ovr = false;
        size_type res = noadl::addm(base, add, &ovr);
        if(ovr || (res > this->max_size()))
          noadl::sprintf_and_throw<length_error>(
              "cow_vector: max size exceeded (`%lld` + `%lld` > `%lld`)",
              static_cast<long long>(base), static_cast<long long>(add),
              static_cast<long long>(this->max_size()));
        return res;
      }

    size_type
    round_up_capacity(size_type res_arg) const
      {
        size_type cap = this->check_size_add(0, res_arg);
        auto nblk = storage::min_nblk_for_nelem(cap);
        return storage::max_nelem_for_nblk(nblk);
      }

    ASTERIA_PURE
    const value_type*
    data() const noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return reinterpret_cast<value_type*>(-1);
        return (*qstor).data + reinterpret_cast<const storage_header&>(*qstor).bpos;
      }

    value_type*
    mut_data_opt() noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return reinterpret_cast<value_type*>(-1);
        if(!(*qstor).nref.unique())
          return nullptr;
        return (*qstor).data + reinterpret_cast<const storage_header&>(*qstor).bpos;
      }

    ASTERIA_PURE
    size_type
    size() const noexcept
      {
        auto qstor = this->m_qstor;
        if(!qstor)
          return 0;
        return reinterpret_cast<const storage_header&>(*qstor).epos
               - reinterpret_cast<const storage_header&>(*qstor).bpos;
      }

    template<typename... paramsT>
    value_type&
    emplace_front_unchecked(paramsT&&... params)
      {
        auto qstor = this->m_qstor;
        ASTERIA_ASSERT_MSG(qstor, "no storage allocated");
        return (*qstor).emplace_front_unchecked(forward<paramsT>(params)...);
      }

    void
    pop_front_unchecked() noexcept
      {
        auto qstor = this->m_qstor;
        ASTERIA_ASSERT_MSG(qstor, "no storage allocated");
        (*qstor).pop_front_unchecked();
      }

    template<typename... paramsT>
    value_type&
    emplace_back_unchecked(paramsT&&... params)
      {
        auto qstor = this->m_qstor;
        ASTERIA_ASSERT_MSG(qstor, "no storage allocated");
        return (*qstor).emplace_back_unchecked(forward<paramsT>(params)...);
      }

    void
    pop_back_unchecked() noexcept
      {
        auto qstor = this->m_qstor;
        ASTERIA_ASSERT_MSG(qstor, "no storage allocated");
        (*qstor).pop_back_unchecked();
      }

    void
    rewind_empty_unchecked(size_type pos) noexcept
      {
        auto qstor = this->m_qstor;
        ASTERIA_ASSERT_MSG(qstor, "no storage allocated");
        (*qstor).rewind_empty_unchecked(pos);
      }

    template<typename... paramsT>
    void
    prepend_n_unchecked(size_t total, const paramsT&... params)
      {
        for(size_t k = 0;  k != total;  ++k)
          this->emplace_front_unchecked(params...);
      }

    template<typename inputT>
    void
    prepend_range_unchecked(inputT first, inputT last)
      {
        for(auto it = ::std::make_reverse_iterator(move(last)),
                 end = ::std::make_reverse_iterator(move(first));
              it != end;  ++it)
          this->emplace_front_unchecked(*it);
      }

    void
    pop_front_n_unchecked(size_t total) noexcept
      {
        for(size_t k = 0;  k != total;  ++k)
          this->pop_front_unchecked();
      }

    template<typename... paramsT>
    void
    append_n_unchecked(size_t total, const paramsT&... params)
      {
        for(size_t k = 0;  k != total;  ++k)
          this->emplace_back_unchecked(params...);
      }

    template<typename inputT>
    void
    append_range_unchecked(inputT first, inputT last)
      {
        for(auto it = move(first);  it != last;  ++it)
          this->emplace_back_unchecked(*it);
      }

    void
    pop_back_n_unchecked(size_t total) noexcept
      {
        for(size_t k = 0;  k != total;  ++k)
          this->pop_back_unchecked();
      }

    ASTERIA_NEVER_INLINE
    value_type*
    reallocate_reserve(size_type insert_pos, size_type cap)
      {
        // Allocate an array of `storage` large enough for a header + `cap`
        // instances of `value_type`. `insert_pos` of them are reserved in
        // front of the first element. The pointer returned points to the
        // beginning of the data array, not to the first element, which is
        // `capacity_before_front()` elements further.
        ASTERIA_ASSERT(insert_pos <= cap);
        auto nblk = storage::min_nblk_for_nelem(this->check_size_add(0, cap));
        storage_allocator st_alloc(this->as_allocator());
        auto qstor = allocator_traits<storage_allocator>::allocate(st_alloc, nblk);
        noadl::construct(::std::addressof(*qstor),
                 reinterpret_cast<unknown_function*>(this->do_destroy_storage),
                 this->as_allocator(), insert_pos, nblk);

        // Set up the new storage.
        this->do_reset(qstor);
        return (*qstor).data;
      }

    void
    reallocate_finish(storage_handle& sth, size_type insert_pos)
      {
        ASTERIA_ASSERT(this != &sth);
        auto qstor = this->m_qstor;
        ASTERIA_ASSERT(qstor);

        // Copy/move old elements from `sth`.
        if(sth.m_qstor)
          storage_traits<allocator_type, storage>::dispatch_transfer(
                *qstor, *(sth.m_qstor),
                reinterpret_cast<const storage_header&>(*(sth.m_qstor)).bpos,
                insert_pos,
                reinterpret_cast<const storage_header&>(*(sth.m_qstor)).bpos + insert_pos,
                reinterpret_cast<const storage_header&>(*(sth.m_qstor)).epos
                  - reinterpret_cast<const storage_header&>(*(sth.m_qstor)).bpos - insert_pos);
      }

    void
    deallocate() noexcept
      {
        this->do_reset(nullptr);
      }

    void
    share_with(const storage_handle& other) noexcept
      {
        auto qstor = other.m_qstor;
        if(qstor)
          reinterpret_cast<const storage_header&>(*qstor).nref.increment();
        this->do_reset(qstor);
      }

    void
    exchange_with(storage_handle& other) noexcept
      {
        ::std::swap(this->m_qstor, other.m_qstor);
      }
  };

template<typename vectorT, typename valueT>
class iterator
  {
    friend vectorT;
    template<typename, typename> friend class iterator;

  public:
    using iterator_category  = ::std::random_access_iterator_tag;
    using value_type         = typename remove_cv<valueT>::type;
    using pointer            = valueT*;
    using reference          = valueT&;
    using difference_type    = ptrdiff_t;

  private:
    valueT* m_begin;
    valueT* m_cur;
    valueT* m_end;

  private:
    // This constructor is called by the container.
    constexpr iterator(valueT* begin, size_t ncur, size_t nend) noexcept
      :
        m_begin(begin), m_cur(begin + ncur), m_end(begin + nend)
      {
      }

  public:
    constexpr iterator() noexcept
      :
        m_begin(), m_cur(), m_end()
      {
      }

    template<typename yvalueT,
    ASTERIA_ENABLE_IF(is_convertible<yvalueT*, valueT*>::value)>
    constexpr iterator(const iterator<vectorT, yvalueT>& other) noexcept
      :
        m_begin(other.m_begin),
        m_cur(other.m_cur),
        m_end(other.m_end)
      {
      }

    template<typename yvalueT,
    ASTERIA_ENABLE_IF(is_convertible<yvalueT*, valueT*>::value)>
    iterator&
    operator=(const iterator<vectorT, yvalueT>& other) & noexcept
      {
        this->m_begin = other.m_begin;
        this->m_cur = other.m_cur;
        this->m_end = other.m_end;
        return *this;
      }

  private:
    valueT*
    do_validate(valueT* cur, bool deref) const noexcept
      {
        ASTERIA_ASSERT_MSG(this->m_begin, "iterator not initialized");
        ASTERIA_ASSERT_MSG((this->m_begin <= cur) && (cur <= this->m_end), "iterator out of range");
        ASTERIA_ASSERT_MSG(!deref || (cur < this->m_end), "past-the-end iterator not dereferenceable");
        return cur;
      }

  public:
    reference
    operator*() const noexcept
      {
        return *(this->do_validate(this->m_cur, true));
      }

    reference
    operator[](difference_type off) const noexcept
      {
        return *(this->do_validate(this->m_cur + off, true));
      }

    pointer
    operator->() const noexcept
      {
        return ::std::addressof(**this);
      }

    iterator&
    operator+=(difference_type off) & noexcept
      {
        this->m_cur = this->do_validate(this->m_cur + off, false);
        return *this;
      }

    iterator&
    operator-=(difference_type off) & noexcept
      {
        this->m_cur = this->do_validate(this->m_cur - off, false);
        return *this;
      }

    iterator
    operator+(difference_type off) const noexcept
      {
        auto res = *this;
        res += off;
        return res;
      }

    iterator
    operator-(difference_type off) const noexcept
      {
        auto res = *this;
        res -= off;
        return res;
      }

    iterator&
    operator++() noexcept
      {
        return *this += 1;
      }

    iterator&
    operator--() noexcept
      {
        return *this -= 1;
      }

    iterator
    operator++(int) noexcept
      {
        return noadl::exchange(*this, *this + 1);
      }

    iterator
    operator--(int) noexcept
      {
        return noadl::exchange(*this, *this - 1);
      }

    friend
    iterator
    operator+(difference_type off, const iterator& other) noexcept
      {
        return other + off;
      }

    template<typename yvalueT>
    difference_type
    operator-(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        ASTERIA_ASSERT_MSG(this->m_begin, "iterator not initialized");
        ASTERIA_ASSERT_MSG(this->m_begin == other.m_begin, "iterator not compatible");
        ASTERIA_ASSERT_MSG(this->m_end == other.m_end, "iterator not compatible");
        return this->m_cur - other.m_cur;
      }

    template<typename yvalueT>
    constexpr
    bool
    operator==(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        return this->m_cur == other.m_cur;
      }

    template<typename yvalueT>
    constexpr
    bool
    operator!=(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        return this->m_cur != other.m_cur;
      }

    template<typename yvalueT>
    bool
    operator<(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        return *this - other < 0;
      }

    template<typename yvalueT>
    bool
    operator>(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        return *this - other > 0;
      }

    template<typename yvalueT>
    bool
    operator<=(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        return *this - other <= 0;
      }

    template<typename yvalueT>
    bool
    operator>=(const iterator<vectorT, yvalueT>& other) const noexcept
      {
        return *this - other >= 0;
      }
  };

}  // namespace details_cow_vector
