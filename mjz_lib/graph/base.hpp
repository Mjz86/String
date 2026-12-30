/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef MJZ_SRC_GRAPH_base_FILE_
#define MJZ_SRC_GRAPH_base_FILE_
#include "../releasers.hpp"
#include "../ring.hpp"
MJZ_EXPORT
//
namespace mjz::graph_ns {

using mjz::basic_index_range_t;
using mjz::intlen_t;
using mjz::pair_t;
using mjz::success_t;
using mjz::tuple_t;
using mjz::uintlen_t;
using mjz::version_t;

using dummy_lambda_t = decltype([](auto &&...) noexcept {});
template <typename T>
concept random_access_iterator_c =
    std::random_access_iterator<std::remove_cvref_t<T>>;

template <typename T, class U>
concept usable_type_iter_exact_c =
    random_access_iterator_c<T> &&
    std::convertible_to<std::iter_reference_t<T>, U>;

template <typename T, class U>
concept usable_type_iter_c =
    usable_type_iter_exact_c<std::remove_cvref_t<T>, U>;

template <typename T>
concept usable_range_exact_c_ =
    std::ranges::random_access_range<T> && std::ranges::sized_range<T>;
template <typename T, version_t version_v>
concept usable_range_exact_c = usable_range_exact_c_<T>;
template <typename T, class U, version_t version_v>
concept usable_type_range_exact_c =
    usable_range_exact_c<T, version_v> &&
    std::convertible_to<std::ranges::range_reference_t<T>, U>;
template <typename T, class U, version_t version_v>
concept usable_type_range_c =
    usable_type_range_exact_c<std::remove_cvref_t<T>, U, version_v>;

template <typename T, version_t version_v>
concept index_range_of_c =
    std::ranges::range<T> &&
    std::convertible_to<std::ranges::range_reference_t<T>, uintlen_t>;

template <typename T, version_t version_v>
concept usable_index_range_exact_c =
    usable_type_range_exact_c<T, uintlen_t, version_v>;
template <typename T, version_t version_v>
concept usable_index_range_c =
    usable_index_range_exact_c<std::remove_cvref_t<T>, version_v>;

template <typename T, version_t version_v>
concept mutable_index_range_exact_c =
    usable_range_exact_c_<T> &&
    std::convertible_to<std::ranges::range_reference_t<T>, uintlen_t &>;
template <typename T, version_t version_v>
concept mutable_index_range_c =
    mutable_index_range_exact_c<std::remove_cvref_t<T>, version_v>;

template <typename T, version_t version_v>
concept range_of_usable_index_ranges_c = requires(T &&obj) {
  { obj } -> usable_range_exact_c<version_v>;
  { obj[uintlen_t()] } -> usable_index_range_c<version_v>;
};

template <version_t version_v = version_t{}, index_range_of_c<version_v> R>
MJZ_CX_FN std::vector<uintlen_t> range_bijective_inv(R &&index_range,
                                                     uintlen_t sz) noexcept {
  std::vector<uintlen_t> inverse_index_range(sz, uintlen_t(-1));
  uintlen_t i{};
  for (uintlen_t invi : index_range) {
    if (invi < sz) {
      inverse_index_range[invi] = i;
    }
    i++;
  }
  return inverse_index_range;
}

template <version_t version_v = version_t{}>
MJZ_CX_FN auto make_rotate_index_view(uintlen_t middle,
                                      uintlen_t count) noexcept {
  return std::views::iota(middle, count + middle) |
         std::views::transform([count](uintlen_t i) noexcept {
           return i < count ? i : i - count;
         });
}

template <version_t version_v = version_t{}, index_range_of_c<version_v> R>
MJZ_CX_FN std::vector<uintlen_t> range_bijective_inv(R &&index_range) noexcept {
  return range_bijective_inv<version_v>(
      index_range, uintlen_t(std::ranges::distance(index_range)));
}

template <version_t version_v = version_t{}, index_range_of_c<version_v> R>
MJZ_CX_FN uintlen_t make_view_vector_range(std::vector<uintlen_t> &vec,
                                           R &&range_) noexcept {
  uintlen_t old_sz = vec.size();
  if constexpr (requires() {
                  {
                    vec.insert(vec.end(),
                               std::ranges::begin(std::forward<R>(range_)),
                               std::ranges::end(std::forward<R>(range_)))
                  };
                }) {
    vec.insert(vec.end(), std::ranges::begin(std::forward<R>(range_)),
               std::ranges::end(std::forward<R>(range_)));
    return old_sz;
  } else if constexpr (requires() {
                         {
                           vec.insert(vec.end(), std::ranges::begin(range_),
                                      std::ranges::end(range_))
                         };
                       }) {
    vec.insert(vec.end(), std::ranges::begin(range_), std::ranges::end(range_));
    return old_sz;
  }
  if constexpr (requires() {
                  { uintlen_t(std::ranges::size(range_)) };
                }) {
    vec.reserve(old_sz + uintlen_t(std::ranges::size(range_)));
  }
  std::ranges::copy(range_, std::back_inserter(vec));
  return old_sz;
}

template <version_t version_v = version_t{}, index_range_of_c<version_v> R>
MJZ_CX_FN std::vector<uintlen_t> make_view_vector_range(R &&range_) noexcept {
  std::vector<uintlen_t> vec{};
  make_view_vector_range<version_v>(vec, std::forward<R>(range_));
  return vec;
}

template <version_t version_v = version_t{}, index_range_of_c<version_v> R>
MJZ_CX_FN std::vector<uintlen_t> to_index_vec(R &&range_) noexcept {
  return make_view_vector_range<version_v>(std::forward<R>(range_));
}

template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<uintlen_t>
    make_index_vector_range(const uintlen_t sz) noexcept {
  return make_view_vector_range<version_v>(
      std::views::iota(uintlen_t(0), uintlen_t(sz)));
}
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> interval_begin_t,
          usable_index_range_c<version_v> interval_end_t>
MJZ_CX_FN auto
    is_superset_interval_of_fn(interval_begin_t &interval_begin,
                               interval_end_t &interval_end) noexcept {
  return [&interval_begin, &interval_end](uintlen_t dom,
                                          uintlen_t sub) noexcept -> bool {
    if (interval_begin[dom] == 0 || interval_begin[sub] == 0)
      return false;
    return interval_begin[dom] <= interval_begin[sub] &&
           interval_end[dom] >= interval_end[sub];
  };
};

template <version_t version_v = version_t{},
          usable_index_range_c<version_v> interval_begin_t,
          usable_index_range_c<version_v> interval_end_t>
MJZ_CX_FN auto
    is_superset_forward_interval_of_fn(interval_begin_t interval_begin_,
                                       interval_end_t interval_end_) noexcept {
  return [interval_begin = std::forward<interval_begin_t>(interval_begin_),
          interval_end = std::forward<interval_end_t>(interval_end_)](
             uintlen_t dom, uintlen_t sub) noexcept -> bool {
    if (interval_begin[dom] == 0 || interval_begin[sub] == 0)
      return false;
    return interval_begin[dom] <= interval_begin[sub] &&
           interval_end[dom] >= interval_end[sub];
  };
};

template <version_t version_v = version_t{}> struct basic_iota_forest_t {
  basic_index_range_t<version_v> edges_index{};
  basic_index_range_t<version_v> nodes_index_index{};
};

template <typename T>
concept mutable_index_iter_c = usable_type_iter_c<T, uintlen_t &>;

template <mutable_index_iter_c iter_t> struct word_call_stack_t {
  iter_t data;
  uintlen_t stack_pointer{};
  uintlen_t base_pointer{};

  MJZ_CX_FN decltype(auto) word(uintlen_t index) noexcept {
    asserts(base_pointer <= stack_pointer);
    return *(data + intlen_t(index));
  };
  MJZ_CX_FN decltype(auto) word(uintlen_t index) const noexcept {
    asserts(base_pointer <= stack_pointer);
    return *(data + intlen_t(index));
  };
  MJZ_CX_FN decltype(auto) frame_word(uintlen_t index) noexcept {
    return word(base_pointer + index);
  };
  MJZ_CX_FN decltype(auto) frame_word(uintlen_t index) const noexcept {
    return word(base_pointer + index);
  };
  MJZ_CX_FN void push(uintlen_t wrd) noexcept {
    asserts(base_pointer <= stack_pointer);
    word(stack_pointer++) = wrd;
    asserts(base_pointer <= stack_pointer);
  };

  MJZ_CX_FN uintlen_t sized_push(uintlen_t count) noexcept {
    asserts(base_pointer <= stack_pointer);
    stack_pointer += count;
    asserts(base_pointer <= stack_pointer);
    return stack_pointer - count - base_pointer;
  };

  MJZ_CX_FN uintlen_t abs_sized_push(uintlen_t count) noexcept {
    return sized_push(count) + base_pointer;
  }
  MJZ_CX_FN uintlen_t sized_pop(uintlen_t count) noexcept {
    asserts(base_pointer <= stack_pointer);
    stack_pointer -= count;
    asserts(base_pointer <= stack_pointer);
    return stack_pointer - base_pointer;
  };

  MJZ_CX_FN uintlen_t abs_sized_pop(uintlen_t count) noexcept {
    return sized_pop(count) + base_pointer;
  }
  MJZ_CX_FN bool has_frame() const noexcept { return !!base_pointer; }
  MJZ_CX_FN bool has_data() const noexcept { return !!stack_pointer; }

  MJZ_CX_FN uintlen_t frame_size() const noexcept {
    asserts(base_pointer <= stack_pointer);
    return stack_pointer - base_pointer;
  }

  MJZ_CX_FN uintlen_t pop() noexcept {
    asserts(stack_pointer && base_pointer <= stack_pointer);
    uintlen_t w = word(--stack_pointer);
    asserts(base_pointer <= stack_pointer);
    return w;
  };

  MJZ_CX_FN uintlen_t push_frame(uintlen_t reserve_after = 0) noexcept {
    push(base_pointer);
    asserts(base_pointer <= stack_pointer);
    base_pointer = stack_pointer;
    return sized_push(reserve_after);
  };

  MJZ_CX_FN uintlen_t abs_push_frame(uintlen_t reserve_after = 0) noexcept {
    return push_frame(reserve_after) + base_pointer;
  }
  MJZ_CX_FN void pop_frame() noexcept {
    asserts(base_pointer && base_pointer <= stack_pointer);
    stack_pointer = base_pointer;
    base_pointer = word(stack_pointer - 1);
    stack_pointer--;
    asserts(base_pointer <= stack_pointer);
  };
  // the object T  below is an agragate of uintlen_t& es . not uintlen_t

  template <class T, size_t... Is>
  MJZ_CX_FN auto abs_object_impl(uintlen_t offset,
                                 std::index_sequence<Is...>) noexcept {
    return T{word(offset + Is)...};
  };

  template <class T, size_t... Is>
  MJZ_CX_FN auto abs_object_impl(uintlen_t offset,
                                 std::index_sequence<Is...>) const noexcept {
    return T{word(offset + Is)...};
  };

  template <class T>
  MJZ_CX_FN auto abs_object(uintlen_t offset = 0) const noexcept {
    return abs_object_impl<T>(
        offset, std::make_index_sequence<sizeof(T) / sizeof(uintlen_t *)>{});
  };

  template <class T> MJZ_CX_FN auto abs_object(uintlen_t offset = 0) noexcept {
    return abs_object_impl<T>(
        offset, std::make_index_sequence<sizeof(T) / sizeof(uintlen_t *)>{});
  };

  template <class T>
  MJZ_CX_FN auto object(uintlen_t offset = 0) const noexcept {
    return abs_object<T>(offset + base_pointer);
  };

  template <class T> MJZ_CX_FN auto object(uintlen_t offset = 0) noexcept {
    return abs_object<T>(offset + base_pointer);
  };

  // the storage is untouched so references in T r valid until next push
  template <class T> MJZ_CX_FN T pop_object() noexcept {
    return object<T>(sized_pop(sizeof(T) / sizeof(uintlen_t *)));
  }
  template <class T> MJZ_CX_FN T push_object() noexcept {
    return object<T>(sized_push(sizeof(T) / sizeof(uintlen_t *)));
  }
  template <class T> MJZ_CX_FN T push_frame_object() noexcept {
    return object<T>(push_frame(sizeof(T) / sizeof(uintlen_t *)));
  }

  template <class frame_obj_t>
  MJZ_CX_FN uintlen_t remain_frame_size() const noexcept {
    return frame_size() - sizeof(frame_obj_t) / sizeof(uintlen_t *);
  }
};

template <version_t version_v,
          mutable_index_range_c<version_v> zero_init_range_t>
struct basic_dedup_worklist_t {
  using ring_t = basic_index_ring_t<version_v>;
  zero_init_range_t data;
  uintlen_t head{};
  uintlen_t tail{};

  MJZ_CX_FN void clear() noexcept {
    while (size())
      pop_next();
  }
  MJZ_CX_FN bool push(const uintlen_t index) noexcept {
    if (at_(index) & 1)
      return false;
    ring_t r = ring_();
    uintlen_t i = r.enqueue();
    asserts(i != uintlen_t(-1));
    at_(i) = (at_(i) & 1) | (index << 1);
    at_(index) |= 1;
    ring_(r);
    return true;
  }
  MJZ_CX_FN uintlen_t max_size() const noexcept {
    return std::ranges::size(data);
  }
  MJZ_CX_FN uintlen_t size() const noexcept { return ring_().size(); }
  MJZ_CX_FN bool is_empty() const noexcept { return !size(); }
  MJZ_CX_FN bool has_next() const noexcept { return !!size(); }

  MJZ_CX_FN uintlen_t pop_next() noexcept {
    ring_t r = ring_();
    uintlen_t i = r.dequeue();
    asserts(i != uintlen_t(-1));
    ring_(r);
    const uintlen_t index = at_(i) >> 1;
    asserts(at_(index) & 1);
    at_(index) ^= 1;
    return index;
  }

  MJZ_CX_FN uintlen_t pop() noexcept { return pop_next(); }
  MJZ_CX_FN uintlen_t &at_(uintlen_t i) noexcept {
    return *(std::ranges::begin(data) + intlen_t(i));
  }

  MJZ_CX_FN ring_t ring_() const noexcept {
    return ring_t{.capacity = max_size(), .head = head, .tail = tail};
  }

  MJZ_CX_FN void ring_(ring_t r) noexcept {
    head = r.head;
    tail = r.tail;
  }
};

template <version_t version_v,
          mutable_index_range_c<version_v> zero_init_range_t>
struct basic_once_worklist_t {
  using ring_t = basic_index_ring_t<version_v>;
  zero_init_range_t data;
  uintlen_t head{};
  uintlen_t tail{};
  MJZ_CX_FN bool push(const uintlen_t index) noexcept {
    if (at_(index) & 1)
      return false;
    at_(index) |= 1;
    at_(tail++) |= index << 1;
    return true;
  }
  MJZ_CX_FN uintlen_t max_size() const noexcept {
    return std::ranges::size(data);
  }
  MJZ_CX_FN void clear() noexcept {
    for (uintlen_t i : std::views::iota(uintlen_t{}, tail)) {
      at_(std::exchange(at_(i), uintlen_t()) >> 1) &= uintlen_t(-1) << 1;
    }
    head = tail = 0;
  }
  MJZ_CX_FN uintlen_t size() const noexcept { return tail - head; }
  MJZ_CX_FN bool is_empty() const noexcept { return !size(); }
  MJZ_CX_FN bool is_full() const noexcept { return tail == max_size(); }
  MJZ_CX_FN bool has_next() const noexcept { return !!size(); }
  MJZ_CX_FN uintlen_t pop_next() noexcept { return at_(head++) >> 1; }
  MJZ_CX_FN uintlen_t &at_(uintlen_t i) noexcept {
    return *(std::ranges::begin(data) + intlen_t(i));
  }
};

template <version_t version_v = version_t{}> struct zero_transform_of_t {
  MJZ_CX_FN uintlen_t operator()(uintlen_t) const noexcept { return {}; }
};
template <version_t version_v = version_t{}>
using zeros_view_t =
    std::ranges::transform_view<std::ranges::iota_view<uintlen_t, uintlen_t>,
                                zero_transform_of_t<version_v>>;

template <version_t version_v = version_t{}>
MJZ_CX_FN zeros_view_t<version_v> make_zeros_view(uintlen_t n) noexcept {
  return zeros_view_t<version_v>{std::views::iota(uintlen_t{}, n),
                                 zero_transform_of_t<version_v>{}};
}

template <version_t version_v = version_t{}>
// NOT A REAL TYPE ARG , use auto&& index_range
using generic_index_range_placeholder_t =
    std::ranges::transform_view<std::ranges::iota_view<uintlen_t, uintlen_t>,
                                zero_transform_of_t<version_v>>;

template <version_t version_v = version_t{}>
struct dedup_queue_worklist_t
    : basic_dedup_worklist_t<version_v, std::vector<uintlen_t>> {
  MJZ_CX_FN explicit dedup_queue_worklist_t(
      const uintlen_t index_count) noexcept
      : basic_dedup_worklist_t<version_v, std::vector<uintlen_t>>{
            .data = std::vector<uintlen_t>(index_count, 0)} {}
};

template <version_t version_v = version_t{}>
using dedup_worklist_t = dedup_queue_worklist_t<version_v>;

}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_base_FILE_