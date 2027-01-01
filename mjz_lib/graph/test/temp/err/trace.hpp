
/*MIT License

Copyright (c) 2025 Mjz86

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
#include "../allocs/alloc_ref.hpp"
#include "../byte_str/formatting/common_formatters.hpp"
#include "../byte_str/string.hpp"
#include "../id.hpp"
#include "err.hpp"
#ifndef MJZ_ERR_TRACE_FILE_HPP_
#define MJZ_ERR_TRACE_FILE_HPP_

MJZ_EXPORT namespace mjz::err_ns {
  template <version_t version_v, bool has_alloc_v = true>
  struct MJZ_trivially_relocatable stacktrace_entry_t : void_struct_t {
    using view_t = bstr_ns::basic_string_view_t<version_v>;
    using str_t =
        bstr_ns::basic_str_t<version_v, bstr_ns::basic_str_props_t<version_v>{
                                            .has_null = has_alloc_v}>;

    struct MJZ_trivially_relocatable native_handle_t {
      uintlen_t line_number{};
      str_t src_file{};
      str_t src_description{};
      uintptr_t ptr{};
      MJZ_CX_FN bool
      operator==(const native_handle_t &) const noexcept = default;
      MJZ_CX_FN std::partial_ordering
      operator<=>(const native_handle_t &rhs) const noexcept {
        std::partial_ordering ret{std::partial_ordering::equivalent};
        ret = src_file <=> rhs.src_file;
        if (ret.equivalent != ret)
          return ret;
        ret = line_number <=> rhs.line_number;
        if (ret.equivalent != ret)
          return ret;
        ret = src_description <=> rhs.src_description;
        if (ret.equivalent != ret)
          return ret;
        return ret.equivalent;
      }
    };
    // constructors
    MJZ_CX_FN stacktrace_entry_t() noexcept {}
    MJZ_CX_FN stacktrace_entry_t(native_handle_t handle) noexcept
        : m{std::move(handle)} {};

    MJZ_CX_FN native_handle_t native_handle() const noexcept { return m; }
    MJZ_CX_FN explicit operator bool() const noexcept {
      return !!m.src_file.data();
    }
    MJZ_CX_FN bstr_ns::basic_string_view_t<version_v>
    source_file() const noexcept {
      return m.src_file.to_base_view_pv_fn_(unsafe_ns::unsafe_v);
    }
    MJZ_CX_FN bstr_ns::basic_string_view_t<version_v>
    description() const noexcept {
      return m.src_description.to_base_view_pv_fn_(unsafe_ns::unsafe_v);
    }
    MJZ_CX_FN uintlen_t source_line() const noexcept { return m.line_number; }
    MJZ_CX_FN friend bool operator==(const stacktrace_entry_t &x,
                                     const stacktrace_entry_t &y) noexcept {
      return x.m == y.m;
    }
    MJZ_CX_FN friend std::partial_ordering
    operator<=>(const stacktrace_entry_t &x,
                const stacktrace_entry_t &y) noexcept {
      return x.m <=> y.m;
    }
    MJZ_CX_FN native_handle_t &
    unsafe_handle(unsafe_ns::i_know_what_im_doing_t) noexcept {
      return m;
    }
    MJZ_CX_FN const native_handle_t &
    unsafe_handle(unsafe_ns::i_know_what_im_doing_t) const noexcept {
      return m;
    }

    MJZ_CX_FN friend mjz::bstr_ns::format_ns::common_data_t<version_v> &
    operator<<(mjz::bstr_ns::format_ns::common_data_t<version_v> &ctx,
               const stacktrace_entry_t &s) noexcept {
      return ctx << view_t("(") << s.m.ptr << view_t(")->[ ") << s.m.src_file
                 << view_t(":") << s.m.line_number << view_t("]:")
                 << s.m.src_description;
    }

  private:
    native_handle_t m{};
  };
  template <version_t version_v, bool has_alloc_v = true>
  class basic_stacktrace_t {
    ////////////////////////////////////////

  public:
    using value_type = stacktrace_entry_t<version_v>;
    using const_reference = const value_type &;
    using reference = value_type &;
    using const_iterator =
        bstr_ns::continuos_iterator_of_t<const basic_stacktrace_t>;
    using iterator = const_iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;
    using difference_type = intlen_t;
    using size_type = uintlen_t;
    using allocator_type = allocs_ns::alloc_base_ref_t<version_v>;

  private:
    struct emtpt_ {};
    struct m_t : std::conditional_t<has_alloc_v, allocator_type, emtpt_> {
      struct m1_t {
        uintlen_t no_destroy : 1 {1};
        uintlen_t is_ownerized : 1 {};
        uintlen_t is_sharable : 1 {};
        uintlen_t has_mut : 1 {};
        uintlen_t err : 1 {};
        uintlen_t capacity : 8 * sizeof(uintlen_t) - 5 {};

        // blk[0] is the rc blk
        value_type *blk{};
        std::span<const value_type> ref{};
      };
      m1_t m{};
      MJZ_CX_FN threads_ns::atomic_ref_t<uintlen_t> get_rc() const noexcept {
        return threads_ns::atomic_ref_t<uintlen_t>(
            m.blk[-1].unsafe_handle(unsafe_ns::unsafe_v).line_number);
      }
      MJZ_CX_FN std::span<value_type> make_new_heap(uintlen_t capacity,
                                                    bool sharable) noexcept {
        asserts(asserts.assume_rn, !!capacity);
        capacity += sharable;
        value_type *new_blk{};
        uintlen_t new_cap{};
        if constexpr (!has_alloc_v) {
          std::allocator<value_type> a{};
          MJZ_NOEXCEPT {
            if constexpr (requires() { a.allocate_at_least(capacity); }) {
              auto [ptr, cnt] = a.allocate_at_least(capacity);
              new_blk = ptr;
              new_cap = cnt;
            } else {
              new_blk = a.allocate(capacity);
              new_cap = capacity;
            }
          };
        } else {
          const allocator_type &a = *this;
          auto [ptr, cnt] = a.template allocate<value_type>(capacity);
          new_blk = ptr;
          new_cap = cnt;
        }

        for (value_type &r : std::span{new_blk, new_cap}) {
          std::construct_at(&r);
          if constexpr (has_alloc_v) {
            const allocator_type &a = *this;
            auto &native_handle = r.unsafe_handle(unsafe_ns::unsafe_v);
            native_handle.src_description.set_alloc(a);
            native_handle.src_file.set_alloc(a);
          }
        }
        if (new_blk && sharable) {
          (*(new_blk++)).unsafe_handle(unsafe_ns::unsafe_v).line_number = 1;
          new_cap--;
        }
        return {new_blk, new_cap};
      }
      MJZ_CX_FN void destroy_to_invalid() noexcept {
        if (m.no_destroy)
          return;

        if (m.is_sharable) {
          if (!m.is_ownerized) {
            threads_ns::atomic_ref_t<uintlen_t> rc = get_rc();
            if (1 < rc.load(std::memory_order_acquire) &&
                1 < rc.fetch_sub(1, std::memory_order_acq_rel))
              return;
          }
          m.blk--;
          m.capacity++;
        }

        for (value_type &r : std::span{m.blk, m.capacity}) {
          std::destroy_at(&r);
        }

        if constexpr (!has_alloc_v) {
          std::allocator<value_type> a{};
          a.deallocate(m.blk, m.capacity);
        } else {
          const allocator_type &a = *this;
          asserts(asserts.assume_rn,
                  a.deallocate(allocs_ns::block_info_t<version_v, value_type>{
                      m.blk, m.capacity}));
        }
      }
      MJZ_CX_FN void invalid_init(std::span<const value_type> range,
                                  std::span<value_type> blk_range,
                                  bool no_destroy_, bool is_sharable) noexcept {
        asserts(asserts.assume_rn, !is_sharable || no_destroy_);
        asserts(asserts.assume_rn, !blk_range.size() || range.size());
        m.has_mut = !!blk_range.size();
        m.ref = range;
        m.blk = blk_range.data();
        m.capacity = blk_range.size();
        m.no_destroy = no_destroy_;
        m.is_sharable = is_sharable || !range.size();
      }

      MJZ_CX_FN void invalid_to_empty() noexcept {
        invalid_init({}, {}, true, true);
      }

      MJZ_CX_FN m_t deep_cpy(bool is_sharable = true) const noexcept {
        m_t ret = shallow_cpy();
        std::span<const value_type> old = ret.m.ref;
        std::span<value_type> s = ret.make_new_heap(old.size(), is_sharable);
        std::span<value_type> dest{};
        if (s.size()) {
          dest = s.subspan(s.size() - old.size(), old.size());
          const value_type *optr{old.data()};
          for (value_type &v : dest) {
            v = *optr++;
          }
        } else {
          ret.m.err = true;
        }
        ret.invalid_init(dest, s, !s.size(), is_sharable);
        return ret;
      }
      MJZ_CX_FN m_t share_cpy() const noexcept {
        get_rc().fetch_add(1, std::memory_order_acquire);
        return shallow_cpy();
      }
      MJZ_CX_FN m_t shallow_cpy() const noexcept { return *this; }
      MJZ_CX_FN m_t cpy() const noexcept {
        if (m.is_ownerized)
          return deep_cpy();
        if (m.no_destroy)
          return m.is_sharable ? deep_cpy() : shallow_cpy();
        if (m.is_sharable)
          return share_cpy();
        return deep_cpy();
      }
    };
    m_t m{};

  public:
    // creation and assignment
    MJZ_CX_AL_FN static basic_stacktrace_t
    current(const allocator_type &alloc = allocator_type()) noexcept {
      return current(0, alloc);
    }
    MJZ_CX_AL_FN static basic_stacktrace_t
    current(size_type skip,
            const allocator_type &alloc = allocator_type()) noexcept {
      return current(skip, max_size(), alloc);
    }
    MJZ_CX_AL_FN static basic_stacktrace_t
    current(size_type skip, size_type max_depth,
            const allocator_type &alloc = allocator_type()) noexcept;

    MJZ_CX_FN basic_stacktrace_t() noexcept { m.invalid_to_empty(); }

    template <std::ranges::input_range R>
      requires partial_same_as<std::ranges::range_value_t<R>, value_type>
    MJZ_CX_FN success_t set_to(R &&other_range) noexcept(
        requires(std::ranges::iterator_t<R> i, R &&r) {
          { *i } noexcept -> partial_same_as<value_type>;
          { (void)++i } noexcept;
          { uintlen_t(std::ranges::distance(r)) } noexcept;
        }) {
      m_t ret = m.shallow_cpy();
      ret.invalid_to_empty();
      std::span<value_type> dest{};
      std::span<value_type> s{};
      MJZ_RAII_RELEASE {
        if (dest.size())
          ret.invalid_init(dest, s, !s.size(), true);
        m.destroy_to_invalid();
        m = std::move(ret);
      };
      uintlen_t len = uintlen_t(std::ranges::distance(other_range));
      s = ret.make_new_heap(len, true);
      if (s.size()) {
        dest = s.subspan(s.size() - len, len);

        auto optr{std::ranges::begin(other_range)};

        for (value_type &v : dest) {
          std::destroy_at(&v);

          std::construct_at(&v, *optr);

          (void)++optr;
        }

      } else {
        ret.m.err = true;
      }
      return !ret.m.err;
    }

    MJZ_CX_FN ~basic_stacktrace_t() noexcept { m.destroy_to_invalid(); }

    MJZ_CX_FN basic_stacktrace_t(basic_stacktrace_t &&x) noexcept
        : m{std::move(x.m)} {}
    MJZ_CX_FN basic_stacktrace_t(const basic_stacktrace_t &x) noexcept
        : m{x.m.cpy()} {}
    MJZ_CX_FN basic_stacktrace_t &operator=(basic_stacktrace_t &&x) noexcept {
      if (this == &x)
        return *this;
      asserts.not_optimal("destroy_to_invalid:no reuse");
      m.destroy_to_invalid();
      m = std::move(x.m);
    }
    MJZ_CX_FN basic_stacktrace_t &
    operator=(const basic_stacktrace_t &x) noexcept {
      if (this == &x)
        return *this;
      asserts.not_optimal("destroy_to_invalid:no reuse");
      m.destroy_to_invalid();
      m = x.m.cpy();
    }

    // observers
    MJZ_CX_FN allocator_type get_allocator() const noexcept {
      if constexpr (!has_alloc_v) {
        return {};
      }
      return allocator_type(m);
    }
    MJZ_CX_ND_FN const_iterator begin() const noexcept {
      return const_iterator(*this, 0);
    }
    MJZ_CX_ND_FN const_iterator end() const noexcept {
      return const_iterator(*this, size());
    }
    MJZ_CX_ND_FN const_iterator cbegin() const noexcept { return begin(); }
    MJZ_CX_ND_FN const_iterator cend() const noexcept { return end(); }

    MJZ_CX_ND_FN const_reverse_iterator rbegin() const noexcept {
      return const_reverse_iterator{end()};
    }

    MJZ_CX_ND_FN const_reverse_iterator rend() const noexcept {
      return const_reverse_iterator{begin()};
    }
    MJZ_CX_ND_FN const_reverse_iterator crbegin() const noexcept {
      return rbegin();
    }

    MJZ_CX_ND_FN const_reverse_iterator crend() const noexcept {
      return rend();
    }

    MJZ_CX_ND_FN bool empty() const noexcept { return size() == 0; }
    MJZ_CX_ND_FN size_type size() const noexcept { return m.m.ref.size(); }
    MJZ_CX_ND_FN static size_type max_size() noexcept {
      return uintlen_t(-1) >> 8;
    }

    MJZ_CX_ND_FN optional_of_t<const value_type &>
    operator[](size_type i) const noexcept {
      return at(i);
    }
    MJZ_CX_ND_FN optional_of_t<const value_type &>
    at(size_type i) const noexcept {
      if (i < size())
        MJZ_IS_LIKELY { return data()[i]; }
      return nullopt;
    }
    MJZ_CX_ND_FN const value_type *data() const noexcept {
      return m.m.ref.data();
    }
    // comparisons
    friend bool operator==(const basic_stacktrace_t &x,
                           std::span<const value_type> y) noexcept {
      return std::ranges::equal(std::span<const value_type>(x), y);
    }
    friend std::partial_ordering
    operator<=>(const basic_stacktrace_t &x,
                std::span<const value_type> y) noexcept {
      auto g = std::span<const value_type>(x);
      return std::lexicographical_compare_three_way(g.begin(), g.end(),
                                                    y.begin(), y.end());
    }

    using trace_t = basic_stacktrace_t;
    MJZ_CX_FN static trace_t
    currunt_deafult_fn(MJZ_MAYBE_UNUSED uintlen_t skip,
                       MJZ_MAYBE_UNUSED uintlen_t max_depth,
                       MJZ_MAYBE_UNUSED const typename trace_t::allocator_type
                           &alloc) noexcept {
      trace_t ret{};
      MJZ_IF_CONSTEVAL { return ret; }
#if MJZ_PAINC_TRACE_
      if (has_alloc_v) {
        static_cast<typename trace_t::allocator_type &>(ret.m) = alloc;
      }
      bool good{};

      auto trace = std::basic_stacktrace<allocs_ns::std_alloc_ref_t<
          std::stacktrace_entry, version_v, false, true>>::current(skip,
                                                                   max_depth,
                                                                   alloc);
      good &= ret.set_to(
          std::views::iota(trace.size() ^ trace.size(), trace.size()) |
          std::views::transform([&](auto i) noexcept { return trace[i]; }) |
          std::views::transform(
              [&](const std::stacktrace_entry &entry) noexcept {
                typename trace_t::value_type ret{};

                auto &native_handle = ret.unsafe_handle(unsafe_ns::unsafe_v);
                native_handle.line_number = entry.source_line();
                good &= MJZ_NOEXCEPT {
                  if constexpr (has_alloc_v) {
                    native_handle.src_description.set_alloc(alloc);
                    native_handle.src_file.set_alloc(alloc);
                  }
                  good &= native_handle.src_file.assign_data_with_range(
                      entry.source_file());
                  good &= native_handle.src_description.assign_data_with_range(
                      entry.description());
                  if constexpr (requires() {
                                  std::bit_cast<uintptr_t>(
                                      entry.native_handle());
                                }) {
                    native_handle.ptr =
                        std::bit_cast<uintptr_t>(entry.native_handle());
                  }
                };
                return ret;
              }));

      if (good)
        return ret;
#endif
      return trace_t{};
    };
    ;
    MJZ_CX_FN auto &unsafe_handle(unsafe_ns::i_know_what_im_doing_t) noexcept {
      return m;
    }
    MJZ_CX_FN const auto &
    unsafe_handle(unsafe_ns::i_know_what_im_doing_t) const noexcept {
      return m;
    }
  };

  template <version_t version_v, bool has_alloc_v>
  struct ncx_basic_stacktrace_fnp_t {
    using trace_t = basic_stacktrace_t<version_v, has_alloc_v>;
    static inline std::atomic<
        std::remove_cvref_t<decltype(&trace_t::currunt_deafult_fn)>>
        current_fnp = &trace_t::currunt_deafult_fn;
  };

  template <version_t version_v, bool has_alloc_v>
  MJZ_CX_AL_FN basic_stacktrace_t<version_v, has_alloc_v>
  basic_stacktrace_t<version_v, has_alloc_v>::current(
      size_type skip, size_type max_depth,
      const allocator_type &alloc) noexcept {
    auto ptr = &currunt_deafult_fn;
    MJZ_IFN_CONSTEVAL {
      [&]() noexcept {
        ptr = ncx_basic_stacktrace_fnp_t<version_v, has_alloc_v>::current_fnp
                  .load(std::memory_order_acquire);
      }();
    }
    return ptr(skip, max_depth, alloc);
  }
}; // namespace mjz::err_ns

#endif // MJZ_ERR_TRACE_FILE_HPP_