
// NO MJZ_MCC_SRC_engine_base_FILE_
#define MJZ_MCC_SRC_engine_base_FILE_
#ifndef MJZ_MCC_SRC_engine_base_FILE_
#include "../lexer/base.hpp"
#define MJZ_UGLY_DEBUGR // MJZ_BAD_DEBUG_0_
namespace mcc::engine_ns {

struct coro_stack_t {

  constexpr static inline size_t good_align_v = 64;

  constexpr static inline size_t align_v =
      std::max<size_t>(default_new_align_z, good_align_v);
  using stack_t = unbounded_stack_t<align_v>;
  char *stack_area{};
  stack_t stack{};
  char *bp{};
  uintlen_t frame_count{};

  MJZ_CX_FN char *push(uintlen_t sz) noexcept {
    uintlen_t nsz = stack.normalize(sz);
    uintlen_t leftsz = uintlen_t(stack.sp - stack_area);
    if (leftsz < nsz)
      return nullptr;
    frame_count++;
    bp = stack.sp;
    auto r = stack.push(sz);
    return r;
  }

  MJZ_CX_FN void pop(uintlen_t sz) noexcept {
    frame_count -= !!sz;
    return stack.pop(sz);
  }
  MJZ_CX_FN void pop(char *bp_) noexcept {
    frame_count -= stack.sp != bp_;
    stack.sp = bp_;
  }
  MJZ_CX_FN bool is_empty() const noexcept { return !frame_count; }
  MJZ_CX_FN coro_stack_t(std::span<char> data) noexcept {
    stack_area = data.data();
    bp = stack.sp = stack_area + data.size();
    MJZ_IF_CONSTEVAL { return; }
    uintptr_t usp = std::bit_cast<uintptr_t>(stack.sp);
    uintptr_t ausp = usp & ~uintptr_t(align_v - 1);
    uintptr_t delta = usp - ausp;
    delta = std::min<uintptr_t>(data.size(), delta);
    bp -= delta;
    stack.sp = bp;
  }
};

struct coro_mutex_t {
  MJZ_CX_FN void unlock() noexcept;
  MJZ_CX_ND_RES_OBJ_FN
  success_t try_lock(const bool need_to_wait, uint64_t timeout_count) noexcept;
  MJZ_CX_ND_RES_OBJ_FN success_t try_lock(uint64_t timeout_count) noexcept;
  MJZ_CX_ND_RES_OBJ_FN success_t try_lock() noexcept;
  MJZ_CX_FN void lock() noexcept;
};

struct scheduler_t;

struct stack_in_scheduler_t : coro_stack_t {
  scheduler_t &scheduler;
  stack_in_scheduler_t *prev{};
  stack_in_scheduler_t *next{};
  uintlen_t index_in_scheduler{};
  MJZ_NO_MV_NO_CPY(stack_in_scheduler_t);

  MJZ_CX_FN stack_in_scheduler_t(scheduler_t &scheduler_, uintlen_t index,
                                 std::span<char> range) noexcept
      : coro_stack_t(range), scheduler{scheduler_}, index_in_scheduler{index} {}
};

struct dyn_stack_in_scheduler_t : stack_in_scheduler_t {
  MJZ_CX_FN dyn_stack_in_scheduler_t(scheduler_t &scheduler_, uintlen_t index,
                                     uintlen_t stack_sz) noexcept
      : stack_in_scheduler_t(scheduler_, index,
                             {new char[stack_sz], stack_sz}) {}
  MJZ_CX_FN ~dyn_stack_in_scheduler_t() noexcept { delete[] this->stack_area; }
};
template <uintlen_t stack_sz>
struct fixed_stack_in_scheduler_t : stack_in_scheduler_t {
  constexpr static inline uintlen_t stack_szv = stack_sz;
  std::array<char, stack_sz> buf;
  MJZ_CX_FN fixed_stack_in_scheduler_t(scheduler_t &scheduler_,
                                       uintlen_t index) noexcept
      : stack_in_scheduler_t(scheduler_, index, buf) {}
};
using kilo_page_stack_in_scheduler_t =
    fixed_stack_in_scheduler_t<1024 * 1024 * 4 - sizeof(stack_in_scheduler_t)>;

struct context_t {
  stack_in_scheduler_t *stack{};
};

struct in_progress_err_tag {};
struct in_progress_tag {};
struct freash_tag {};

using any_t = any_ns::basic_any_t<version_v>;
struct db_t : hashed_lock_t<> {

  using func_hash_t = decltype([](const uinthash_t &key,
                                  uintlen_t seed) noexcept -> uintlen_t {
    return uintlen_t(key.rotl(intlen_t(seed * 63)));
  });
  // using any is hurting my soul
  // TODO: after confirming all possible types this can hold throgh the
  // generated  function signatures in ghidra, replace it with a variant

  struct value_t {
    uinthash_t return_hash{};
    // TODO: can have SOA and other stuff but meh, sub-optimal layout
    any_t data{freash_tag{}};
    // std::ranges::is_sorted
    std::vector<uinthash_t> childs{};
    // std::ranges::is_sorted
    std::vector<uinthash_t> parents{};
  };

  using heap_eater_t =
      unordered_vector_t<version_v, uinthash_t, value_t, func_hash_t>;

  std::array<heap_eater_t, multiplex_count_v> caches{};

  MJZ_CX_FN any_t sink_result(any_t result, uinthash_t state,
                              uinthash_t return_state) noexcept {
    auto [cache, _] = lock_get_cache(state);
    uintlen_t i = caches[cache].insert(std::move(state), value_t());
    value_t *ptr = &caches[cache].values()[i];
    ptr->return_hash = return_state;
    auto &r = ptr->data;

    r = std::move(result);
    return r;
  }
  MJZ_CX_FN void connect_parent_child(uinthash_t state_parent,
                                      uinthash_t state_child) noexcept {

    uinthash_t real_state_parent{state_parent};
    uinthash_t real_state_child{state_child};
    auto [caches_, _] =
        lock_get_cache_multi(std::array{&state_child, &state_parent});
    auto &[cache_child, cache_parent] = caches_;

    std::vector<uinthash_t> childs{};
    std::vector<uinthash_t> parents{};
    value_t &parent =
        caches[cache_parent].values()[*caches[cache_parent].find(state_parent)];
    value_t &child =
        caches[cache_child].values()[*caches[cache_child].find(state_child)];
    auto inset_unique = [](std::vector<uinthash_t> &vec,
                           uinthash_t &v) noexcept {
      auto it = std::ranges::lower_bound(vec, v);
      if (it != vec.end() && *it == v)
        return;
      vec.insert(it, v);
    };
    inset_unique(parent.childs, real_state_child);
    inset_unique(child.parents, real_state_parent);
  }

  MJZ_CX_FN any_t make_result(uinthash_t state, auto &&maker) noexcept {
    auto [cache, _] = lock_get_cache(state);
    auto i = caches[cache].insert(std::move(state), value_t());
    any_t &r = caches[cache].values()[i].data;
    if (r.template is_exact_type<in_progress_tag>()) {
      r = maker();
    }
    return r;
  }
  MJZ_CX_FN void cancel_result(uinthash_t state) noexcept {

    auto [cache, _] = lock_get_cache(state);
    caches[cache].erase(state);
  }
  MJZ_CX_FN any_t find_result(uinthash_t state,
                              bool tag_as_in_progress) noexcept {

    auto [cache, _] = lock_get_cache(state);
    if (!tag_as_in_progress) {
      std::optional<uintlen_t> i = caches[cache].find(state);
      if (!i)
        return {};

      return caches[cache].values()[*i].data;
    }
    auto i = caches[cache].insert(std::move(state), value_t());
    any_t &r = caches[cache].values()[i].data;
    if (r.template is_exact_type<in_progress_tag>()) {
      return in_progress_err_tag{};
    }
    if (r.template is_exact_type<freash_tag>()) {
      r = in_progress_tag{};
      return {};
    }
    return r;
  }
};

struct indexed_hash_t : hashed_lock_t<> {

  using func_hash_t = decltype([](const uinthash_t &key,
                                  uintlen_t seed) noexcept -> uintlen_t {
    return uintlen_t(key.rotl(intlen_t(seed * 63)));
  });

  using heap_eater_t =
      unordered_vector_t<version_v, uinthash_t, intlen_t, func_hash_t>;

  constexpr inline static intlen_t in_progress_tag_v =
      ~intlen_t(uintlen_t(-1) >> 1);

  std::array<heap_eater_t, multiplex_count_v> caches{};
  MJZ_CX_FN intlen_t sink_result(intlen_t result, uinthash_t state) noexcept {
    auto [cache, _] = lock_get_cache(state);
    uintlen_t i = caches[cache].insert(std::move(state), +in_progress_tag_v);
    intlen_t *ptr = &caches[cache].values()[i];
    auto &r = *ptr;
    r = std::move(result);
    return r;
  }
  MJZ_CX_FN intlen_t make_result(uinthash_t state, auto &&maker) noexcept {
    auto [cache, _] = lock_get_cache(state);
    auto i = caches[cache].insert(std::move(state), +in_progress_tag_v);
    intlen_t &r = caches[cache].values()[i];
    if (r == in_progress_tag_v) {
      r = maker();
    }
    return r;
  }
  MJZ_CX_FN void cancel_result(uinthash_t state) noexcept {

    auto [cache, _] = lock_get_cache(state);
    caches[cache].erase(state);
  }
  MJZ_CX_FN intlen_t find_result(uinthash_t state,
                                 bool tag_as_in_progress) noexcept {

    auto [cache, _] = lock_get_cache(state);
    if (!tag_as_in_progress) {
      std::optional<uintlen_t> i = caches[cache].find(state);
      if (!i)
        return {};

      return caches[cache].values()[*i];
    }
    auto i = caches[cache].insert(std::move(state), +in_progress_tag_v);
    return caches[cache].values()[i];
  }
};
struct scheduler_t : db_t {

  // TODO: optimize this
  std::vector<std::unique_ptr<stack_in_scheduler_t>> stacks{};
  std::vector<uintlen_t> free_stacks{};
  /*
  NOTE:
  each async-semi-thread has one unique fresh_stack,
  LIFO call sequence , if it spawns any child async task outside the semi-thread
  it must allocate a new fresh_stack, structured cuncurency is required!
  */
  using tiny_stack = kilo_page_stack_in_scheduler_t;
  MJZ_CX_FN stack_in_scheduler_t &
  fresh_stack(size_t minsz = tiny_stack::stack_szv) noexcept {
    threads_ns::lock_guard_t _{stack_mtx};
    if (tiny_stack::stack_szv < minsz) {
      return *stacks.emplace_back(std::make_unique<dyn_stack_in_scheduler_t>(
          *this, stacks.size(), minsz + tiny_stack::stack_szv));
    }
    if (!free_stacks.size()) {
      return *stacks.emplace_back(
          std::make_unique<tiny_stack>(*this, stacks.size()));
    }
    auto &r = *stacks[free_stacks.back()];
    free_stacks.pop_back();
    return r;
  }
  MJZ_CX_FN void free_stack(stack_in_scheduler_t &stack) noexcept {
    threads_ns::lock_guard_t _{stack_mtx};
    free_stacks.push_back(stack.index_in_scheduler);
  }
  MJZ_CX_FN context_t make_context() noexcept {
    return context_t(&fresh_stack());
  }

  alignas(hardware_destructive_interference_size)
      threads_ns::big_mutex_t<> stack_mtx;
};

template <class T> class query_t {
public:
  class promise_type;

  using handle_t = std::coroutine_handle<promise_type>;
  MJZ_NO_MV_NO_CPY(query_t);

public:
  class promise_type {

    template <class> friend class query_t;
    uinthash_t query_id{};

    stack_in_scheduler_t &m_stack;
    char *bp{};
    std::optional<result_t<T>> m_obj{};
    std::coroutine_handle<> caller_handle{std::noop_coroutine()};

  private:
    MJZ_NO_MV_NO_CPY(promise_type);

  public:
    MJZ_CX_FN static query_t
    get_return_object_on_allocation_failure() noexcept {
      return query_t{handle_t{}};
    }
    MJZ_CX_FN query_t get_return_object() noexcept {
      return query_t{handle_t::from_promise(*this)};
    }

    template <class U> void await_transform(query_t<U> &object) = delete;
    template <class U> void await_transform(const query_t<U> &object) = delete;
    MJZ_CX_FN void unhandled_exception() noexcept { asserts.panic(); }
    MJZ_CX_FN suspend_always_t initial_suspend() noexcept { return {}; }
    MJZ_CX_FN await_transfer_t final_suspend() noexcept {
      return {this->caller_handle};
    }

    MJZ_CX_FN void return_value(result_t<T> value) noexcept {

      uinthash_t ret_id{};
      if (value) {
        ret_id = claculate_query_id<T>(*value);
      } else {
        ret_id = claculate_query_id<merr_t>(value.error());
      }
      m_obj = to_res(m_stack.scheduler.sink_result(to_any(std::move(value)),
                                                   query_id, ret_id));
    }

    template <typename U>
    MJZ_CX_FN decltype(auto) await_transform(U &&object) noexcept {
      return object.template get_await_transform<T>(*this);
    }

    MJZ_NCX_FN void *operator new(std::size_t n, const context_t &dbh,
                                  auto &&...) noexcept {
      void *p{};
      auto *stack_ptr{dbh.stack};
      p = stack_ptr->push(n);
      if (!p) {

        stack_ptr->next = &stack_ptr->scheduler.fresh_stack(n);
        stack_ptr->next->prev = stack_ptr;
        stack_ptr = stack_ptr->next;
        p = stack_ptr->push(n);
        asserts(!!p);
      }
      return p;
    }

    MJZ_CX_FN static any_t to_any(result_t<T> opt) noexcept {
      if (!opt)
        return error_tag(std::move(opt).error());
      return any_t(*std::move(opt));
    }

    MJZ_CX_FN static result_t<T> to_res(any_t opt) noexcept {
      if (!opt)
        return std::unexpected(merr_t{});
      if (opt.template is_exact_type<in_progress_err_tag>()) {
        // TODO : store the dependency graph to see  if this is dependant on
        // itself, this is only an issue if we have more than 1 async semi
        // threads.
        return std::unexpected(merr_t{.err{
            " error : cyclic dependency was found ( in_progress_err_tag ) "_str}});
      }
      if (auto err = opt.template exact_cast<error_tag>()) {
        return std::unexpected(std::move(err->err));
      }
      auto r = opt.template exact_cast<T>();
      asserts(!!r);
      return *r;
    }
    MJZ_NCX_FN promise_type(const context_t &dbh, auto &&...args) noexcept
        : m_stack{(asserts(!!dbh.stack),
                   dbh.stack->next ? *dbh.stack->next : *dbh.stack)},
          bp{m_stack.bp} {
      query_id = claculate_query_id<T>(args...);
      {
        auto opt = m_stack.scheduler.find_result(query_id, true);
        if (opt)
          m_obj = to_res(std::move(opt));
      }
    }

    MJZ_NCX_FN void operator delete(void *) noexcept {}
    MJZ_NCX_FN ~promise_type() noexcept {
      if (!m_obj) {
        m_stack.scheduler.cancel_result(query_id);
      }
    }

    template <class U>
    MJZ_CX_FN void set_child(query_t<U>::promise_type &child) noexcept {
      m_stack.scheduler.connect_parent_child(query_id, child.query_id);
    }
  };

  class awaiter_t {
    handle_t handle_{};

    MJZ_NO_MV_NO_CPY(awaiter_t);

  private:
  public:
    MJZ_CX_FN ~awaiter_t() noexcept { end_query(handle_); }
    MJZ_CX_FN bool await_ready() const noexcept {
      return !handle_ || !!handle_.promise().m_obj;
    }

    MJZ_CX_FN std::coroutine_handle<>
    await_suspend(std::coroutine_handle<> callr) const noexcept {
      handle_.promise().caller_handle = callr;
      return handle_;
    }

    MJZ_CX_FN result_t<T> await_resume() noexcept {
      std::optional<result_t<T>> ret =
          handle_ ? std::move(handle_.promise().m_obj) : std::nullopt;
      if (ret)
        return *std::move(ret);
      return std::unexpected(merr_t{.err{
          "internal error : await_resume called but no result was found "_str}});
    }
    MJZ_CX_FN awaiter_t(handle_t handle) : handle_{handle} {}
  };

  template <class U>
  MJZ_CX_FN awaiter_t
  get_await_transform(query_t<U>::promise_type &parent) noexcept {
    if (handle)
      parent.template set_child<T>(handle.promise());
    return get_await_transform();
  }

  MJZ_CX_FN awaiter_t get_await_transform() noexcept {
    return awaiter_t{std::exchange(handle, {})};
  }

  MJZ_CX_FN ~query_t() noexcept { end_query(handle); }

private:
  MJZ_CX_FN static void end_query(handle_t handle_) noexcept {
    if (!handle_)
      return;
    auto &p = handle_.promise();
    char *bp = p.bp;
    stack_in_scheduler_t &m_stack = p.m_stack;
    handle_.destroy();
    m_stack.pop(bp);
    if (!m_stack.is_empty() || !m_stack.prev) {
      return;
    }

    m_stack.prev->next = nullptr;
    m_stack.prev = nullptr;
    m_stack.scheduler.free_stack(m_stack);
  }

  MJZ_CX_FN query_t(handle_t coroutine_handle) noexcept
      : handle{coroutine_handle} {}
  handle_t handle{};
};

}; // namespace mcc::engine_ns

#endif // MJZ_MCC_SRC_engine_base_FILE_