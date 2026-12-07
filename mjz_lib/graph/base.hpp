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

MJZ_EXPORT
//
namespace mjz::graph_ns {

using dummy_lambda_t = decltype([](auto &&...) noexcept {});
template <typename T>
concept random_access_iterator_c =
    std::random_access_iterator<std::remove_cvref_t<T>>;

template <typename T, class U>
concept usable_type_iter_exact_c = random_access_iterator_c<T> &&
    std::convertible_to<std::iter_reference_t<T>, U>;

template <typename T, class U>
concept usable_type_iter_c =
    usable_type_iter_exact_c<std::remove_cvref_t<T>, U>;

template <typename T, version_t version_v>
concept usable_range_exact_c =
    std::ranges::random_access_range<T> && std::ranges::sized_range<T>;
template <typename T, class U, version_t version_v>
concept usable_type_range_exact_c = usable_range_exact_c<T, version_v> &&
    std::convertible_to<std::ranges::range_reference_t<T>, U>;
template <typename T, class U, version_t version_v>
concept usable_type_range_c =
    usable_type_range_exact_c<std::remove_cvref_t<T>, U, version_v>;

template <typename T, version_t version_v>
concept index_range_of_c = std::ranges::range<T> &&
    std::convertible_to<std::ranges::range_reference_t<T>, uintlen_t>;

template <typename T, version_t version_v>
concept usable_index_range_exact_c =
    usable_type_range_exact_c<T, uintlen_t, version_v>;
template <typename T, version_t version_v>
concept usable_index_range_c =
    usable_index_range_exact_c<std::remove_cvref_t<T>, version_v>;

template <typename T, version_t version_v>
concept mutable_index_range_exact_c =
    usable_type_range_exact_c<T, uintlen_t &, version_v>;
template <typename T, version_t version_v>
concept mutable_index_range_c =
    mutable_index_range_exact_c<std::remove_cvref_t<T>, version_v>;

template <version_t version_v, usable_index_range_c<version_v> R>
MJZ_CX_FN std::vector<uintlen_t> range_bijective_inv(R &&index_range) noexcept {
  uintlen_t sz = std::ranges::size(index_range);
  std::vector<uintlen_t> inverse_index_range(sz, uintlen_t(-1));
  for (uintlen_t i : std::views::iota(uintlen_t(0), sz)) {
    uintlen_t invi = index_range[i];
    if (uintlen_t(-1) == invi)
      continue;
    inverse_index_range[invi] = i;
  }
  return inverse_index_range;
}

template <version_t version_v> struct basic_iota_forest_t {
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
    return *(data + intlen_t(index));
  };
  MJZ_CX_FN decltype(auto) word(uintlen_t index) const noexcept {
    return *(data + intlen_t(index));
  };
  MJZ_CX_FN decltype(auto) frame_word(uintlen_t index) noexcept {
    return word(base_pointer + index);
  };
  MJZ_CX_FN decltype(auto) frame_word(uintlen_t index) const noexcept {
    return word(base_pointer + index);
  };
  MJZ_CX_FN void push(uintlen_t wrd) noexcept { word(stack_pointer++) = wrd; };

  MJZ_CX_FN uintlen_t sized_push(uintlen_t count) noexcept {
    stack_pointer += count;
    return stack_pointer - count - base_pointer;
  };

  MJZ_CX_FN uintlen_t abs_sized_push(uintlen_t count) noexcept {
    return sized_push(count) + base_pointer;
  }
  MJZ_CX_FN uintlen_t sized_pop(uintlen_t count) noexcept {
    stack_pointer -= count;
    return stack_pointer - base_pointer;
  };

  MJZ_CX_FN uintlen_t abs_sized_pop(uintlen_t count) noexcept {
    return sized_pop(count) + base_pointer;
  }
  MJZ_CX_FN bool has_frame() const noexcept { return !!base_pointer; }
  MJZ_CX_FN bool has_data() const noexcept { return !!stack_pointer; }

  MJZ_CX_FN uintlen_t frame_size() const noexcept {
    return stack_pointer - base_pointer;
  }

  MJZ_CX_FN uintlen_t pop() noexcept { return word(--stack_pointer); };

  MJZ_CX_FN uintlen_t push_frame(uintlen_t reserve_after = 0) noexcept {
    push(base_pointer);
    base_pointer = stack_pointer;
    return sized_push(reserve_after);
  };

  MJZ_CX_FN uintlen_t abs_push_frame(uintlen_t reserve_after = 0) noexcept {
    return push_frame(reserve_after) + base_pointer;
  }
  MJZ_CX_FN void pop_frame() noexcept {
    stack_pointer = base_pointer;
    base_pointer = pop();
  };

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

  // the storage is untouched so refrences in T r valid until next push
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
}; // namespace mjz::graph_ns

#endif // MJZ_SRC_GRAPH_base_FILE_