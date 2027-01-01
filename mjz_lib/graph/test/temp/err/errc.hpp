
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
#include "../id.hpp"
#include "err.hpp"

#ifndef MJZ_ERRC_FILE_HPP_
#define MJZ_ERRC_FILE_HPP_
MJZ_EXPORT namespace mjz::err_ns {
  template <version_t version_v>
  constexpr static inline bool give_std_error_code_names_v = true;

  template <version_t version_v>
  struct make_error_code_t<version_v, std::errc> {
    using data_t = error_code_data_t<version_v>;
    struct errc_name_t {
      struct entery_t : void_struct_t {
        const char *ptr{};
      };
      MJZ_CX_FN void push_entry(const char *p, size_t i) noexcept {
        asserts(asserts.assume_rn, i < entries.size());
        entries[i] = entery_t{{}, p};
      }
      MJZ_CX_FN errc_name_t() noexcept {
#define MJZ_ADD_ENTRY_srderrc_(X) push_entry(#X, size_t(std::errc::X))
        MJZ_ADD_ENTRY_srderrc_(address_family_not_supported);
        MJZ_ADD_ENTRY_srderrc_(address_in_use);
        MJZ_ADD_ENTRY_srderrc_(address_not_available);
        MJZ_ADD_ENTRY_srderrc_(already_connected);
        MJZ_ADD_ENTRY_srderrc_(argument_list_too_long);
        MJZ_ADD_ENTRY_srderrc_(argument_out_of_domain);
        MJZ_ADD_ENTRY_srderrc_(bad_address);
        MJZ_ADD_ENTRY_srderrc_(bad_file_descriptor);
        MJZ_ADD_ENTRY_srderrc_(bad_message);
        MJZ_ADD_ENTRY_srderrc_(broken_pipe);
        MJZ_ADD_ENTRY_srderrc_(connection_aborted);
        MJZ_ADD_ENTRY_srderrc_(connection_already_in_progress);
        MJZ_ADD_ENTRY_srderrc_(connection_refused);
        MJZ_ADD_ENTRY_srderrc_(connection_reset);
        MJZ_ADD_ENTRY_srderrc_(cross_device_link);
        MJZ_ADD_ENTRY_srderrc_(destination_address_required);
        MJZ_ADD_ENTRY_srderrc_(device_or_resource_busy);
        MJZ_ADD_ENTRY_srderrc_(directory_not_empty);
        MJZ_ADD_ENTRY_srderrc_(executable_format_error);
        MJZ_ADD_ENTRY_srderrc_(file_exists);
        MJZ_ADD_ENTRY_srderrc_(file_too_large);
        MJZ_ADD_ENTRY_srderrc_(filename_too_long);
        MJZ_ADD_ENTRY_srderrc_(function_not_supported);
        MJZ_ADD_ENTRY_srderrc_(host_unreachable);
        MJZ_ADD_ENTRY_srderrc_(identifier_removed);
        MJZ_ADD_ENTRY_srderrc_(illegal_byte_sequence);
        MJZ_ADD_ENTRY_srderrc_(inappropriate_io_control_operation);
        MJZ_ADD_ENTRY_srderrc_(interrupted);
        MJZ_ADD_ENTRY_srderrc_(invalid_argument);
        MJZ_ADD_ENTRY_srderrc_(invalid_seek);
        MJZ_ADD_ENTRY_srderrc_(io_error);
        MJZ_ADD_ENTRY_srderrc_(is_a_directory);
        MJZ_ADD_ENTRY_srderrc_(message_size);
        MJZ_ADD_ENTRY_srderrc_(network_down);
        MJZ_ADD_ENTRY_srderrc_(network_reset);
        MJZ_ADD_ENTRY_srderrc_(network_unreachable);
        MJZ_ADD_ENTRY_srderrc_(no_buffer_space);
        MJZ_ADD_ENTRY_srderrc_(no_child_process);
        MJZ_ADD_ENTRY_srderrc_(no_link);
        MJZ_ADD_ENTRY_srderrc_(no_lock_available);
        MJZ_ADD_ENTRY_srderrc_(no_message);
        MJZ_ADD_ENTRY_srderrc_(no_protocol_option);
        MJZ_ADD_ENTRY_srderrc_(no_space_on_device);
        MJZ_ADD_ENTRY_srderrc_(no_such_device_or_address);
        MJZ_ADD_ENTRY_srderrc_(no_such_device);
        MJZ_ADD_ENTRY_srderrc_(no_such_file_or_directory);
        MJZ_ADD_ENTRY_srderrc_(no_such_process);
        MJZ_ADD_ENTRY_srderrc_(not_a_directory);
        MJZ_ADD_ENTRY_srderrc_(not_a_socket);
        MJZ_ADD_ENTRY_srderrc_(not_connected);
        MJZ_ADD_ENTRY_srderrc_(not_enough_memory);
        MJZ_ADD_ENTRY_srderrc_(not_supported);
        MJZ_ADD_ENTRY_srderrc_(operation_canceled);
        MJZ_ADD_ENTRY_srderrc_(operation_in_progress);
        MJZ_ADD_ENTRY_srderrc_(operation_not_permitted);
        MJZ_ADD_ENTRY_srderrc_(operation_not_supported);
        MJZ_ADD_ENTRY_srderrc_(operation_would_block);
        MJZ_ADD_ENTRY_srderrc_(owner_dead);
        MJZ_ADD_ENTRY_srderrc_(permission_denied);
        MJZ_ADD_ENTRY_srderrc_(protocol_error);
        MJZ_ADD_ENTRY_srderrc_(protocol_not_supported);
        MJZ_ADD_ENTRY_srderrc_(read_only_file_system);
        MJZ_ADD_ENTRY_srderrc_(resource_deadlock_would_occur);
        MJZ_ADD_ENTRY_srderrc_(resource_unavailable_try_again);
        MJZ_ADD_ENTRY_srderrc_(result_out_of_range);
        MJZ_ADD_ENTRY_srderrc_(state_not_recoverable);
        MJZ_ADD_ENTRY_srderrc_(text_file_busy);
        MJZ_ADD_ENTRY_srderrc_(timed_out);
        MJZ_ADD_ENTRY_srderrc_(too_many_files_open_in_system);
        MJZ_ADD_ENTRY_srderrc_(too_many_files_open);
        MJZ_ADD_ENTRY_srderrc_(too_many_links);
        MJZ_ADD_ENTRY_srderrc_(too_many_symbolic_link_levels);
        MJZ_ADD_ENTRY_srderrc_(value_too_large);
        MJZ_ADD_ENTRY_srderrc_(wrong_protocol_type);
#undef MJZ_ADD_ENTRY_srderrc_
      }
      std::array<entery_t, 141> entries{};
    };

    static inline constexpr const errc_name_t err_names{};

    MJZ_CX_FN static auto msg_fn(const data_t &self, const void_struct_t *,
                                 bool) noexcept
        -> bstr_ns::base_lazy_view_t<version_v> {
      auto v0 = self.val.val;
      if (v0 >= 141) {
        return bstr_ns::basic_string_view_t<version_v>{"[Error??]"}
            .to_base_lazy_pv_fn_(unsafe_ns::unsafe_v);
      }
      const uint8_t v = uint8_t(v0);

      bstr_ns::base_lazy_view_t<version_v> ret{};
      if constexpr (give_std_error_code_names_v<version_v>) {
        const char *p{};
        uintlen_t len{};

        p = err_names.entries[v].ptr;
        if (p) {
          len = bstr_ns::byte_traits_t<version_v>::pv_strlen(p);
          ret.data.view = bstr_ns::basic_string_view_t<version_v>{p, len}
                              .to_base_view_pv_fn_(unsafe_ns::unsafe_v);
          ret.state_type = ret.view_se;
          ret.len = len;
          return ret;
        }
      }
      ret.state_type = ret.sso_se;
      static_assert(4 <= sizeof(ret.data.sso));
      constexpr const auto tbl =
          cpy_bitcast<std::array<char, 16>>("0123456789ABCDEF");
      ret.len = 4;
      ret.data.sso[0] = '0';
      ret.data.sso[1] = 'X';
      ret.data.sso[2] = tbl[size_t(v) >> 4];
      ret.data.sso[3] = tbl[size_t(v) & 15];
      return ret;
    }

    struct table_t : error_category_t<version_v> {
      static inline constexpr auto std_errc_id =
          any_ns::actual_name<version_v, std::errc>();
      static inline constexpr auto std_errc_hash =
          any_ns::hash_of_t_nzero_v<version_v, std::errc>;
      MJZ_CX_FN table_t() noexcept {
        this->copy_fnp = nullptr;
        this->destroy_fnp = nullptr;
        this->msg_fnp = &msg_fn;
        this->name_fnp = +[](const data_t &, const void_struct_t *) noexcept
            -> bstr_ns::basic_string_view_t<version_v> { return std_errc_id; };
        this->compare_fnp =
            +[](data_t self, data_t other) noexcept -> std::partial_ordering {
          if (self.ptr != other.ptr) {
            return std::partial_ordering::unordered;
          }
          return self.val.val <=> other.val.val;
        };
        this->default_fnp =
            +[](data_t ret, const void_struct_t *) noexcept -> data_t {
          ret.val.val = uintptr_t(std::errc::bad_message);
          return ret;
        };
        this->hash_fnp = +[](data_t data) noexcept -> uintlen_t {
          return std_errc_hash ^ data.val.val;
        };
        this->to_any_fnp = nullptr;
      }
    };

    static constexpr const inline table_t table{};
    MJZ_CX_FN static error_code_data_t<version_v> make(std::errc err) noexcept {
      static_assert(sizeof(int) <= sizeof(uintptr_t));
      error_code_data_t<version_v> ret{};
      ret.ptr = &table;
      ret.val.val = uintptr_t(err);
      return ret;
    }
    MJZ_CX_FN static std::optional<std::errc>
    move_cast_to(error_code_data_t<version_v> data) noexcept {
      if (data.ptr != &table)
        return std::nullopt;
      return std::errc(data.val.val);
    }
    MJZ_CX_FN static bool
    is_castable(error_code_data_t<version_v> data) noexcept {
      return data.ptr == &table;
    }
  };
}; // namespace mjz::err_ns

#endif // MJZ_ERRC_FILE_HPP_
