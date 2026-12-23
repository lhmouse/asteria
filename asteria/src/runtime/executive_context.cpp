// This file is part of Asteria.
// Copyright (C) 2018-2026 LH_Mouse. All wrongs reserved.

#include "../xprecompiled.hpp"
#include "../../runtime/executive_context.hpp"
#include "../../runtime/runtime_error.hpp"
#include "../../runtime/ptc_arguments.hpp"
#include "../../runtime/enums.hpp"
#include "../../runtime/variable.hpp"
#include "../../runtime/instantiated_function.hpp"
#include "../../llds/avm_rod.hpp"
#include "../../llds/reference_stack.hpp"
#include "../../utils.hpp"
namespace asteria {

Executive_Context::
Executive_Context(Uxtc_function, Global_Context& xglobal, AIR_Status& xstatus,
                  Reference_Stack& xstack, Reference_Stack& ystack,
                  const Instantiated_Function& xfunc, Reference&& xself)
  :
    m_parent_opt(nullptr), m_global(&xglobal), m_status(&xstatus),
    m_stack(&xstack), m_alt_stack(&ystack), m_func(&xfunc)
  {
    // Set the `this` reference, but only if it is a temporary value or a
    // variable. When `this` is void, it is likely that it is never
    // referenced in the function, so lazy initialization is performed to
    // avoid the overhead.
    if(xself.is_temporary() || xself.is_variable())
      this->do_mut_named_reference(nullptr, &"__this") = move(xself);

    // Set arguments. Because arguments are evaluated from left to right, the
    // reference at the top is the last argument.
    uint32_t nargs = this->m_stack->size();
    bool has_ellipsis = false;

    for(const auto& name : this->m_func->params())
      if((name.size() == 3) && xmemeq(name.data(), "...", 4))
        has_ellipsis = true;
      else if(nargs == 0)
        this->do_mut_named_reference(nullptr, name).set_temporary(nullopt);
      else
        this->do_mut_named_reference(nullptr, name).swap(this->m_stack->mut_top(--nargs));

    if(nargs != 0) {
      // Move all arguments into the variadic argument getter.
      if(!has_ellipsis)
        throw Runtime_Error(xtc_format,
                 "Too many arguments passed to `$1`", this->m_func->func());

      this->m_lazy_args.reserve(nargs);
      while(nargs != 0)
        this->m_lazy_args.emplace_back(move(this->m_stack->mut_top(--nargs)));
    }
  }

Executive_Context::
~Executive_Context()
  {
  }

Reference*
Executive_Context::
do_create_lazy_reference_opt(Reference* hint_opt, const phcow_string& name) const
  {
    // Create pre-defined references as needed.
    // N.B. If you have ever changed these, remember to update
    // 'analytic_context.cpp' as well.
    if(name == "__this") {
      auto& ref = this->do_mut_named_reference(hint_opt, name);
      ASTERIA_ASSERT(ref.is_invalid());
      return &ref;
    }

    if(name == "__func") {
      ASTERIA_ASSERT(this->m_func);
      auto& ref = this->do_mut_named_reference(hint_opt, name);
      ref.set_temporary(this->m_func->func());
      return &ref;
    }

    if(name == "__varg") {
      ASTERIA_ASSERT(this->m_func);
      auto& ref = this->do_mut_named_reference(hint_opt, name);
      auto varg = make_refcnt<Variadic_Arguer>(*(this->m_func), this->m_lazy_args);
      ref.set_temporary(cow_function(move(varg)));
      return &ref;
    }

    return nullptr;
  }

void
Executive_Context::
do_on_scope_exit_normal_slow()
  {
    Reference saved_result;
    AIR_Status saved_status = *(this->m_status);
    if(saved_status == air_status_return) {
      // If a PTC wrapper was returned, append all deferred expressions to it.
      // These callbacks will be unpacked later, so we just return.
      if(this->m_stack->top().is_ptc()) {
        const auto ptc = this->m_stack->top().unphase_ptc_opt();
        ASTERIA_ASSERT(ptc);
        ptc->mut_defer().append(this->m_defer.move_begin(), this->m_defer.move_end());
        return;
      }

      // Stash the result reference.
      saved_result = move(this->m_stack->mut_top());
      ASTERIA_ASSERT(!saved_result.is_invalid());
    }

    // Execute all deferred expressions backwards. If an exception is thrown,
    // append a frame and rethrow it.
    while(!this->m_defer.empty()) {
      auto pair = move(this->m_defer.mut_back());
      this->m_defer.pop_back();

      try {
        pair.second.execute(*this);
        ASTERIA_ASSERT(*(this->m_status) == air_status_next);
      }
      catch(Runtime_Error& except) {
        except.push_frame_defer(pair.first);
        this->do_on_scope_exit_exceptional_slow(except);
        throw;
      }
    }

    // Restore the result reference.
    if(!saved_result.is_invalid())
      this->m_stack->push() = move(saved_result);
    *(this->m_status) = saved_status;
  }

void
Executive_Context::
do_on_scope_exit_exceptional_slow(Runtime_Error& except)
  {
    // Execute all deferred expressions backwards. If an exception is thrown,
    // replace `except` with it.
    while(!this->m_defer.empty()) {
      auto pair = move(this->m_defer.mut_back());
      this->m_defer.pop_back();

      try {
        pair.second.execute(*this);
        ASTERIA_ASSERT(*(this->m_status) == air_status_next);
      }
      catch(Runtime_Error& nested) {
        except = nested;
        except.push_frame_defer(pair.first);
      }
    }
  }

}  // namespace asteria
