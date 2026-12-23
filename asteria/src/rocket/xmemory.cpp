// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "../../rocket/xmemory.hpp"
#include "../../rocket/atomic.hpp"
#ifdef __SANITIZE_ADDRESS__
#include <sanitizer/asan_interface.h>
#endif
namespace asteria {
namespace {

struct free_block
  {
    free_block* next;
    size_t size;
  };

struct alignas(64) pool
  {
    atomic_acq_rel<free_block*> head;
  };

pool s_pools[64];

inline
pool&
do_get_pool_for_size(size_t& size)
  {
    if(size > PTRDIFF_MAX)
      throw ::std::bad_alloc();

    // Round `size` up to the nearest power of two. Minimum is 32 bytes.
    uint32_t si = 5;
    uint64_t rsize64 = 1ULL << si;
    if(size > rsize64) {
      si = static_cast<uint32_t>(64 - lzcnt64(size - 1ULL));
      rsize64 = 1ULL << si;
    }

    ASTERIA_ASSERT(size <= rsize64);
    size = static_cast<size_t>(rsize64);
    return s_pools[si];
  }

void
do_deallocate_list(free_block* head)
  {
    free_block* next;
    for(free_block* p = head;  p != nullptr;  p = next) {
      next = p->next;
      ::operator delete(p, p->size);
    }
  }

}  // namespace

void
xmemalloc(xmeminfo& info, xmemopt opt)
  {
    bool ovr = false;
    size_t rsize = mulm(info.element_size, info.count, &ovr);
    if(ovr)
      throw ::std::bad_alloc();

    free_block* b = nullptr;
    auto& p = do_get_pool_for_size(rsize);

    if(opt == xmemopt_use_cache) {
      // Get a block from the cache.
      b = p.head.xchg(nullptr);
      if(ASTERIA_EXPECT(b != nullptr) && (b->next != nullptr))
        b->next = p.head.xchg(b->next);
    }
    else if(opt == xmemopt_clear_cache) {
      // Extract all blocks.
      b = p.head.xchg(nullptr);
    }

    // If the cache was empty, allocate a block from the system.
    if(b == nullptr)
      b = static_cast<free_block*>(::operator new(rsize));
    else
      do_deallocate_list(b->next);

#ifdef __SANITIZE_ADDRESS__
    ::__asan_unpoison_memory_region(b + 1, rsize - sizeof(*b));
#endif
#ifdef ASTERIA_DEBUG
    ::memset(b, 0xB5, rsize);
#endif

    info.data = b;
    info.count = (info.element_size > 1) ? (rsize / info.element_size) : rsize;
  }

void
xmemfree(xmeminfo& info, xmemopt opt) noexcept
  {
    free_block* b = static_cast<free_block*>(info.data);
    if(b == nullptr)
      return;

    size_t rsize = info.element_size * info.count;
    auto& p = do_get_pool_for_size(rsize);

#ifdef ASTERIA_DEBUG
    ::memset(b, 0xCB, rsize);
#endif
#ifdef __SANITIZE_ADDRESS__
    ::__asan_poison_memory_region(b + 1, rsize - sizeof(*b));
#endif

    b->next = nullptr;
    b->size = rsize;

    if(opt == xmemopt_use_cache) {
      // Put the block into the cache.
      b->next = p.head.load();
      while(!p.head.cmpxchg_weak(b->next, b));
      b = nullptr;
    }
    else if(opt == xmemopt_clear_cache) {
      // Append all blocks from the cache to `b`.
      b->next = p.head.xchg(nullptr);
    }

    // Return all blocks to the system.
    do_deallocate_list(b);

    // Clear the info structure to indicate the block has been freed.
    info.data = nullptr;
    info.count = 0;
  }

void
xmemclean() noexcept
  {
    for(auto& p : s_pools) {
      // Extract all blocks and return them to the system.
      free_block* b = p.head.xchg(nullptr);
      do_deallocate_list(b);
    }
  }

}  // namespace asteria
