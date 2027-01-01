

#ifndef MJZ_MCC_SRC_engine_database_FILE_
#define MJZ_MCC_SRC_engine_database_FILE_
#include "../mjz_lib.hpp"
namespace mcc::engine_ns {
template <uintlen_t cuncurrent_v_ = uint8_t(-1)> struct hashed_lock_t {
  // test other numbers
  constexpr inline static uintlen_t cuncurrent_v = cuncurrent_v_;

  constexpr inline static uintlen_t multiplex_count_v =
      std::bit_ceil(cuncurrent_v);

  using mtx = threads_ns::recursive_mutex_t<>;
  alignas(hardware_destructive_interference_size)
      std::array<mtx, multiplex_count_v> mutexes{};

  MJZ_CX_FN auto lock_get_cache(uinthash_t &state) noexcept {
    constexpr uintlen_t mask(multiplex_count_v - 1);
    constexpr uintlen_t shift(std::countr_one(mask));
    uintlen_t i = uintlen_t(state) & mask;
    // the part of the hash corresponding to the slot is discarded to not have
    // redundant hash bits.
    state >>= shift;
    return pair_t<uintlen_t, threads_ns::lock_guard_t<mtx>>{i, mutexes[i]};
  }
  template <size_t N>
  MJZ_CX_FN auto
  lock_get_cache_multi(std::array<uinthash_t *, N> states) noexcept {
    std::vector<threads_ns::lock_guard_t<mtx>> lock_vec{};
    lock_vec.reserve(N);
    constexpr uintlen_t mask(multiplex_count_v - 1);
    constexpr uintlen_t shift(std::countr_one(mask));

    std::array<uintlen_t, N> ret{};

    uintlen_t j{};

    {
      std::array<uintlen_t, N> sorted_states_{};
      std::span<uintlen_t> sorted_states{sorted_states_};
      for (uintlen_t i{}; i < N; i++) {
        sorted_states[i] = uintlen_t(*states[i]) & mask;
      }
      std::ranges::sort(sorted_states);
      auto [it, end] = std::ranges::unique(sorted_states);
      for (uintlen_t i : std::span(sorted_states.begin(), it)) {
        lock_vec.push_back(threads_ns::lock_guard_t<mtx>{mutexes[i]});
      }
    }
    for (uinthash_t *state : states) {
      uintlen_t i = uintlen_t(*state) & mask;
      // the part of the hash corresponding to the slot is discarded to not have
      // redundant hash bits.
      *state >>= shift;
      ret[j] = i;
      j++;
    }

    return pair_t<std::array<uintlen_t, N>,
                  std::vector<threads_ns::lock_guard_t<mtx>>>{
        ret, std::move(lock_vec)};
  }
};
template <> struct hashed_lock_t<0> {
  constexpr inline static uintlen_t cuncurrent_v = 0;

  constexpr inline static uintlen_t multiplex_count_v =
      std::bit_ceil(cuncurrent_v);

  MJZ_CX_FN auto lock_get_cache(uinthash_t &) noexcept {
    return pair_t<uintlen_t, int>{uintlen_t(), 0};
  }
  template <size_t N>
  MJZ_CX_FN auto lock_get_cache_multi(std::array<uinthash_t *, N>) noexcept {
    return pair_t<std::array<uintlen_t, N>, int>{std::array<uintlen_t, N>{}, 0};
  }
};

template <class T>
constexpr static inline bool hash_trivial_bytes_v = bitcastable_c<T>;

template <class T> struct claculate_hash_of_t;
template <class T>
MJZ_CX_FN uinthash_t claculate_hash_of(const T &arg) noexcept {
  return claculate_hash_of_t<T>()(arg);
}
template <class T> struct claculate_hash_of_t {
  MJZ_CX_FN auto static calc(const T &arg) noexcept {
    if constexpr (requires() { std::span<const char>{arg}; }) {
      return hash_of_bytes(arg);
    } else if constexpr (std::ranges::range<const T &>) {
      hash64xN_engine_t<version_v, 4> hasher{};
      hasher.seed(std::ranges::size(arg));
      for (auto &elem : arg) {
        for (uint64_t ue : claculate_hash_of(elem).words) {
          hasher.feed(ue);
        }
      }
      return uinthash_t(hasher.get());
    } else if constexpr (hash_trivial_bytes_v<T>) {
      return hash_of_bytes(make_bitcast(arg));
    } else {
      return;
    }
  }
  MJZ_CX_FN uinthash_t operator()(const T &arg) const noexcept requires
      requires() {
    { calc(arg) } -> std::same_as<uinthash_t>;
  }
  { return calc(arg); }
};
template <class T> MJZ_CX_FN uinthash_t claculate_query_id() noexcept {
  constexpr uinthash_t type_hash =
      claculate_hash_of_t<sview_t>()(any_ns::actual_name<version_v, T>());
  return type_hash;
}

template <class T>
// each query in the compiler's semantic analisys has a hash , maybe 128 bits is
// good enough,  check this later ,
MJZ_CX_FN uinthash_t claculate_query_id(const auto &...args) noexcept {
  std::array<uinthash_t, sizeof...(args) + 1> hashes{
      claculate_query_id<T>(), claculate_hash_of(args)...};
  return claculate_hash_of(hashes);
}
template <uintlen_t cuncurrent_v_ = 0>
struct db_indexed_hash_t : hashed_lock_t<cuncurrent_v_> {
  using base = hashed_lock_t<cuncurrent_v_>;
  using func_hash_t = decltype([](const uinthash_t &key,
                                  uintlen_t seed) noexcept -> uintlen_t {
    return uintlen_t(key.rotl(intlen_t(seed * 63)));
  });

  constexpr inline static intlen_t in_progress_tag_v =
      ~intlen_t(uintlen_t(-1) >> 1);
  constexpr inline static intlen_t in_freash_tag_v =
      intlen_t(uintlen_t(-1) >> 1);

  struct value_t {
    uinthash_t return_hash{};
    // TODO: can have SOA and other stuff but meh, sub-optimal layout
    intlen_t data{in_freash_tag_v};
    uintlen_t version{};
    // std::ranges::is_sorted
    std::vector<uinthash_t> childs{};
    // std::ranges::is_sorted
    std::vector<uinthash_t> parents{};
  };

  struct alignas(hardware_destructive_interference_size) heap_eater_t
      : unordered_vector_t<version_v, uinthash_t, value_t, func_hash_t> {};

  std::array<heap_eater_t, base::multiplex_count_v> caches{};

  MJZ_CX_FN void connect_parent_child(uinthash_t state_parent,
                                      uinthash_t state_child) noexcept {

    uinthash_t real_state_parent{state_parent};
    uinthash_t real_state_child{state_child};
    auto [caches_, _] =
        base::lock_get_cache_multi(std::array{&state_child, &state_parent});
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

  MJZ_CX_FN pair_t<intlen_t, uintlen_t>
  make_result(uinthash_t state, uintlen_t version_, auto &&maker) noexcept {
    auto [cache, _] = base::lock_get_cache(state);
    auto i = caches[cache].insert(std::move(state), value_t());
    value_t *ptr = &caches[cache].values()[i];
    intlen_t &r = ptr->data;
    if (r == in_progress_tag_v) {
      r = maker();
      ptr->version = version_;
    }
    return {r, ptr->version};
  }
  MJZ_CX_FN void cancel_result(uinthash_t state) noexcept {

    auto [cache, _] = base::lock_get_cache(state);
    caches[cache].erase(state);
  }
  MJZ_CX_FN tuple_t<uinthash_t, intlen_t, uintlen_t>
  find_result(uinthash_t state, uintlen_t version_, bool tag_as_in_progress,
              bool invalidate_old) noexcept {
    auto [cache, _] = base::lock_get_cache(state);
    if (!tag_as_in_progress) {
      std::optional<uintlen_t> i = caches[cache].find(state);
      if (!i)
        return {uinthash_t{}, in_freash_tag_v, uintlen_t()};
      value_t *ptr = &caches[cache].values()[*i];
      return {ptr->return_hash, ptr->data, ptr->version};
    }
    auto i = caches[cache].insert(std::move(state), value_t());
    value_t *ptr = &caches[cache].values()[i];
    intlen_t &r = ptr->data;
    if (r == in_freash_tag_v || (version_ != ptr->version && invalidate_old)) {
      r = in_progress_tag_v;
      ptr->version = version_;
      return {uinthash_t{}, in_freash_tag_v, uintlen_t()};
    }
    if (r == in_progress_tag_v) {
      return {uinthash_t{}, r, ptr->version};
    }
    return {ptr->return_hash, r, ptr->version};
  }

  MJZ_CX_FN intlen_t sink_result(intlen_t result, uintlen_t version_,
                                 uinthash_t state,
                                 uinthash_t return_state) noexcept {

    auto [cache, _] = base::lock_get_cache(state);
    uintlen_t i = caches[cache].insert(std::move(state), value_t());
    value_t *ptr = &caches[cache].values()[i];
    ptr->return_hash = return_state;
    auto &r = ptr->data;
    ptr->version = version_;
    r = std::move(result);
    return r;
  }
};

}; // namespace mcc::engine_ns

#endif // MJZ_MCC_SRC_engine_database_FILE_