#ifndef MJZ_MCC_SRC_DLOAD_base_FILE_
#define MJZ_MCC_SRC_DLOAD_base_FILE_
#include "../mjz_lib.hpp"
#include <stdio.h>
namespace mcc::dload_ns {

struct file_info_t {
  size_t path_len;
  size_t file_size;
  char *path_ptr;
  char *file_data;
};

// horribly bad allocations !! please fix
struct file_t {
  file_info_t info{};
  MJZ_CX_FN reset() noexcept {
    delete[] info.path_ptr;
    delete[] info.file_data;
    info = file_info_t{};
  }
  MJZ_CX_FN ~file_t() noexcept { reset(); }
  MJZ_CX_FN file_t() noexcept {}
  MJZ_CX_FN file_t &operator=(file_t &&other) noexcept {
    if (&other == this) {
      return *this;
    }
    reset();
    info = std::exchange(other.info, {});
    return *this;
  }
  MJZ_CX_FN file_t(file_t &&other) noexcept
      : info(std::exchange(other.info, {})) {}
  MJZ_CX_FN std::span<char> data() noexcept {
    return {info.file_data, info.file_size};
  }

  MJZ_CX_FN void set_path(std::string_view path) noexcept {
    delete[] std::exchange(
        info.path_ptr = new char[1 + (info.path_len = path.size())], nullptr);
    memcpy(info.path_ptr, path.data(), info.path_len);
    info.path_ptr[info.path_len] = '\0';
  }
  MJZ_CX_FN std::string_view get_path() const noexcept {
    return {info.path_ptr, info.path_len};
  }
  MJZ_CX_FN void alloc_data(size_t file_size) noexcept {
    delete[] std::exchange(
        info.file_data = new char[info.file_size = file_size], nullptr);
  }
  template <int = 0> MJZ_NCX_FN stview_t load() noexcept {
    if (!info.path_ptr)
      return "no file to be opened";
    FILE *fp = fopen(info.path_ptr, "rb");
    if (!fp)
      return "file cannot be opened";

    MJZ_RAII_RELEASE { fclose(fp); };
    if (fseek(fp, 0L, SEEK_END) != 0) {
      return "file cannot be opened";
    }
    int64_t fz{};
    if constexpr (requires() { _ftelli64(fp); }) {
      fz = _ftelli64(fp);
    } else {
      fz = ftell(fp);
    }
    if (fz == -1) {
      return "file cannot be opened";
    }
    alloc_data(size_t(fz));

    rewind(fp);
    if (fread(info.file_data, 1, info.file_size, fp) != info.file_size) {
      return "file cannot be read from";
    }

    return {};
  }
  MJZ_NCX_FN stview_t store() noexcept {
    if (!info.path_ptr)
      return "no file to be opened";
    if (!info.file_data)
      return "no data to be stored";
    FILE *fp = fopen(info.path_ptr, "wb");
    if (!fp)
      return "file cannot be opened";
    MJZ_RAII_RELEASE { fclose(fp); };
    if (info.file_size != fwrite(info.file_data, 1, info.file_size, fp)) {
      return "file cannot to be stored";
    }
    return {};
  }
};

using uauint256_t = std::array<uint64_t, 4>;
struct dll_header_base_t {
  uauint256_t linker_abi_hash;
  uauint256_t dll_abi_hash;
  uintptr_t loader_init;
  uintptr_t syscall_fn;
  uintptr_t symbol_count;
  uintptr_t dll_count;
};
struct loader_base_t {
  uint256_t linker_abi_hash{};
};
struct loader_init_t {
  uintptr_t mayde_initialization_fn;
  loader_base_t *global_loader;
  uint32_t dll_priority;
  uint32_t _pad;
};

struct dll_file_info_t {
  // in 64 bit mode is aligned to 64 bytes and is 64 bytes , in 32 bit mode is
  // aligned to 8 bytes and is 48 bytes.
  alignas(sizeof(uintptr_t) < 8 ? 8 : 64) uauint256_t dll_abi_hash;
  // if its 0 then we know that the dll is not inlined, if not the inner dll is
  // in the dllmap file itself
  size_t path_len;
  size_t file_size;
  // relative to the parent dll's offset zero
  uintptr_t path_offset;
  // if dll is inlined this is the offset of the inner dll relative to  the
  // parent dll's offset zero, if it has a path its the offset  from that
  // files beginning
  uintptr_t offset_zero;

  constexpr static inline size_t val_n_bit = 256;
  constexpr static inline auto asu256 =
      [](dll_file_info_t info) noexcept -> uint256_t {
    return info.dll_abi_hash;
  };
};
struct dll_info_t {
  alignas(sizeof(uintptr_t) < 8 ? 8 : 64) uint256_t dll_abi_hash;
  file_t data;

  constexpr static inline size_t val_n_bit = 256;
  constexpr static inline auto asu256 =
      [](dll_info_t info) noexcept -> uint256_t { return info.dll_abi_hash; };
};
struct dll_header_t {
  uint256_t linker_abi_hash;
  uint256_t dll_abi_hash;
  file_t info;
  const void *syscall_fn;
  char *loader_init;
  size_t symbol_count;
  size_t dll_count;
  const void *mayde_initialization_fn;
  loader_base_t **global_loader_ptr;
  uint32_t *dll_priority;
  const uint256_t *sorted_symbols;
  uintptr_t *symbol_ptr_offset_and_mask;
  uintptr_t *dll_info_index;
  dll_file_info_t *dll_infoes;
  // 4 low bit is reserved
  uint32_t *dll_prioritis;
  char *offset_zero;
  loader_base_t *global_loader;
};

MJZ_NCX_FN stview_t load_dll_header(dll_header_t &return_ref) noexcept {
  dll_header_t ret = std::move(return_ref);
  char *offset_zero = ret.info.data.ptr.file_data;
  size_t sz = ret.info.file_size;
  uintptr_t mask_align = alignof(uint512_t) - 1;
  uintptr_t uoffset_zero = reinterpret_cast<uintptr_t>(offset_zero);
  uintptr_t offset_end = sz + uoffset_zero;
  if (uoffset_zero & mask_align)
    return "bad dll header alignment";
  if (sz < sizeof(dll_header_base_t))
    return "dll header not found in file";
  dll_header_base_t base =
      cpy_bitcast<dll_header_base_t>(reinterpret_cast<char *>(uoffset_zero));
  ret.linker_abi_hash = base.linker_abi_hash;
  if (ret.linker_abi_hash != ret.global_loader->linker_abi_hash) {
    return "incompatible linker abi hash";
  }
  ret.dll_abi_hash = base.dll_abi_hash;
  ret.symbol_count = base.symbol_count;
  ret.dll_count = base.dll_count;
  ret.offset_zero = offset_zero;
  ret.syscall_fn =
      reinterpret_cast<const void *>(uoffset_zero + base.syscall_fn);
  if (base.loader_init) {
    uintptr_t uload_init = uoffset_zero + base.loader_init;
    ret.loader_init = reinterpret_cast<char *>(uload_init);
    if (offset_end < uload_init + sizeof(loader_init_t))
      return "dll load init not found in file";

    loader_init_t *lip = reinterpret_cast<loader_init_t *>(uload_init);
    ret.global_loader_ptr = &lip->global_loader;
    ret.dll_priority = &lip->dll_priority;
    ret.mayde_initialization_fn = reinterpret_cast<const void *>(
        reinterpret_cast<uintptr_t>(lip->mayde_initialization_fn) +
        uoffset_zero);
    if (1 < ret.dll_count)
      return "dllmap(on) mode conflicts with load init(on) ";
  } else {
    if (ret.dll_count < 2)
      return "dll mode needs load init ";
  }

  //////
  uintptr_t uoffset_last = uoffset_zero + sizeof(dll_header_base_t);
  mask_align = alignof(uint256_t) - 1;
  uoffset_last += mask_align;
  uoffset_last &= ~mask_align;
  ret.sorted_symbols = reinterpret_cast<const uint256_t *>(uoffset_last);

  uoffset_last += ret.symbol_count * sizeof(uint256_t);
  if (offset_end < uoffset_last)
    return "dll sorted_symbols  not found in file";
  ret.symbol_ptr_offset_and_mask = reinterpret_cast<uintptr_t *>(uoffset_last);
  uoffset_last += ret.symbol_count * sizeof(uintptr_t);
  if (offset_end < uoffset_zero)
    return "dll symbol_ptr_offset_and_mask  not found in file";

  if (1 < ret.dll_count) {
    ret.dll_info_index = reinterpret_cast<const uint32_t *>(uoffset_last);
    uoffset_last += ret.symbol_count * sizeof(uint32_t);
    if (offset_end < uoffset_zero)
      return "dllmap dll_info_index  not found in file";
    ret.dll_prioritis = reinterpret_cast<const uint32_t *>(uoffset_last);
    uoffset_last += ret.dll_count * sizeof(uint32_t);
    if (offset_end < uoffset_zero)
      return "dllmap dll_prioritis  not found in file";
    mask_align = alignof(dll_file_info_t) - 1;
    uoffset_last += mask_align;
    uoffset_last &= ~mask_align;
    ret.dll_infoes = reinterpret_cast<const dll_file_info_t *>(uoffset_last);
    uoffset_last += ret.dll_count * sizeof(dll_file_info_t);
    if (offset_end < uoffset_zero)
      return "dllmap dll_infoes  not found in file";
  }
  if (!ret.dll_count)
    return "dll file has no count";
  return_ref = std::move(ret);
  return {};
}

/*
unoptimized rn it should be SOA and have less ptrs
*/
struct symbol_t {
  uauint256_t hash;
  uint32_t priority : 28;
  uint32_t is_absolotue : 1;
  uint32_t is_ptr_offset : 1;
  uint32_t tag : 3;
  uint32_t dll_index : 28;
  uint32_t mask : 4;
  uintptr_t *ptr;
  MJZ_CX_FN uint512_t comp_val() const noexcept {
    return (uint512_t{std::bit_cast<uint256_t>(hash)} << 28) |
           uint512_t(priority);
  }

  constexpr static inline size_t val_n_bit = 28 + 256;

  constexpr static inline auto asu512 = [](symbol_t sym) noexcept -> uint512_t {
    return sym.comp_val();
  };
};

/*
unoptimized rn it should be SOA and have less allocations ect and not be
recursive  maybe have radix sort fallback .
*/
template <class T>
MJZ_CX_FN std::vector<T> merge_vecs(std::span<std::vector<T>> sorted_symbols,
                                    auto &&as_value) noexcept {
  size_t sz = sorted_symbols.size();
  if (2 < sz) {
    std::array<std::vector<T>, 2> arr{};
    auto &[lhs, rhs] = arr;
    lhs = merge_vecs(sorted_symbols.subspan(0, sz >> 1), as_value);
    rhs = merge_vecs(sorted_symbols.subspan(sz >> 1), as_value);
    return merge_vecs(arr, as_value);
  }
  if (!sz) {
    return {};
  }
  if (sz == 1) {
    return std::move(sorted_symbols[0]);
  }
  std::array<std::vector<T>, 2> arr{std::move(sorted_symbols[0]),
                                    std::move(sorted_symbols[1])};
  auto &[lhs, rhs] = arr;

  auto comp = [&as_value](const auto &l, const auto &r) noexcept -> bool {
    return uintN_t(as_value(l)) < uintN_t(as_value(r));
  };

  std::ranges::merge(std::move(lhs), std::move(rhs),
                     std::back_insert_iterator(ret), comp);
  return ret;
}

struct symbol_table_map_t {
  std::vector<dll_info_t> ordered_dlls{};
  std::vector<symbol_t> symbols{};
};
struct symbol_table_t {
  std::vector<uint32_t> dll_order{};
  std::vector<dll_info_t> dlls{};
  std::vector<symbol_t> symbols{};

  ////
  MJZ_CX_FN static symbol_table_t make(symbol_table_map_t map) noexcept {
    symbol_table_t ret{.dll_order(map.dlls.size()),
                       .dlls(std::move(map.ordered_dlls)),
                       .symbols(std::move(map.symbols))};
    size_t i{};
    for (uint32_t &x : ret.dll_order)
      x = i++;
    return ret;
  }

  MJZ_CX_FN static symbol_table_map_t make_map(symbol_table_t map) noexcept {
    std::vector<uint32_t> inv_dll_order(map.dll_order.size());
    for (size_t i{}; i < map.dll_order.size(); i++) {
      inv_dll_order[map.dll_order[i]] = i;
    }
    for (symbol_t &s : map.symbols) {
      s.dll_index = inv_dll_order[s.dll_index];
    }
    mcc::reorganize(map.dll_order, map.dlls.begin());
    symbol_table_map_t ret{};
    ret.ordered_dlls = std::move(map.dlls);
    ret.symbols = std::move(map.symbols);
    return ret;
  }
  MJZ_CX_FN
  void offset_dll_index(uint32_t offset) noexcept {
    for (symbol_t &s : symbols) {
      s.dll_index += offset;
    }
    for (uint32_t &dll_i : dll_order) {
      dll_i += offset;
    }
  }
  MJZ_CX_FN auto dll_i_asu256() const noexcept {
    return [infos = std::span<const dll_info_t>(dlls)](uint32_t i) noexcept {
      return dll_info_t::asu256(infos[i]);
    };
  }
};

MJZ_CX_FN symbol_table_t
merge_tables_to_one(std::vector<symbol_table_t> tables) noexcept {
  symbol_table_t ret{};
  uint32_t offset_last{};
  std::vector<std::vector<uint32_t>> more_orders{};
  std::vector<std::vector<symbol_t>> more_symbols{};
  for (symbol_table_t &st : tables) {
    st.offset_dll_index(offset_last);
    offset_last += uint32_t(st.dlls.size());
  }
  std::ranges::move(
      tables | std::views::transform([](symbol_table_t &st) noexcept {
        return std::move(st.dlls);
      }) | std::views::join,
      std::back_insert_iterator(ret.dlls));
  std::ranges::move(tables |
                        std::views::transform([](symbol_table_t &st) noexcept {
                          return std::move(st.dll_order);
                        }),
                    std::back_insert_iterator(more_orders));
  std::ranges::move(tables |
                        std::views::transform([](symbol_table_t &st) noexcept {
                          return std::move(st.symbols);
                        }),
                    std::back_insert_iterator(more_symbols));

  ret.symbols = merge_vecs(more_symbols, symbol_t::asu512);
  ret.dll_order = merge_vecs(more_orders, ret.dll_i_asu256());
  return ret;
}

struct loader_t : loader_base_t {
  symbol_table_t symbol_table{};
  stview_t status{};

  ///
private:
  MJZ_NCX_FN
  std::vector<dll_header_t>
      validate_headers(std::vector<dll_header_t>) noexcept;
  MJZ_NCX_FN
  std::vector<dll_header_t> to_headers(std::vector<file_t> file) noexcept;
  MJZ_NCX_FN std::vector<file_t>
  to_files(std::vector<std::string_view> path) noexcept;
  MJZ_NCX_FN std::vector<symbol_table_map_t>
  to_table_maps(std::vector<dll_header_t>,
                std::vector<uint32_t> priorities) noexcept;
  MJZ_NCX_FN std::vector<symbol_table_t>
  to_tables(std::vector<symbol_table_map_t> arg) noexcept;
  MJZ_NCX_FN optional_ref_t<symbol_table_t>
      merge_tables(std::vector<symbol_table_t>) noexcept;
  MJZ_NCX_FN stview_t load_table(optional_ref_t<symbol_table_t>) noexcept;

public:
  MJZ_NCX_FN stview_t load_dlls(std::vector<std::string_view> paths,
                                std::vector<uint32_t> priorities) noexcept {
    return load_table(merge_tables(to_tables(
        to_table_maps(validate_headers(to_headers(to_files(std::move(paths)))),
                      std::move(priorities)))));
  }
};

MJZ_NCX_FN std::vector<file_t>
loader_t::to_files(std::vector<std::string_view> paths) noexcept {
  if (!paths.size())
    return {};
  if (!status)
    return {};
  std::vector<file_t> files;
  for (std::string_view path : paths) {
    files.emplace_back().set_path(path);
    status = files.back().load();
    if (!status)
      return {};
  }
  return files;
}

MJZ_NCX_FN
std::vector<dll_header_t>
loader_t::to_headers(std::vector<file_t> files) noexcept {
  if (!files.size())
    return {};
  if (!status)
    return {};
  std::vector<dll_header_t> heads;
  for (file_t &file : files) {
    heads.emplace_back().info = std::move(file);
    heads.back().global_loader = this;
    status = load_dll_header(heads.back());
    if (!status)
      return {};
  }
  return heads;
}

MJZ_NCX_FN
std::vector<dll_header_t>
loader_t::validate_headers(std::vector<dll_header_t> heads) noexcept {
  if (!heads.size())
    return {};
  if (!status)
    return {};
  for (dll_header_t &head : heads) {
    if (!std::ranges::is_sorted(
            std::span{head.sorted_symbols, head.symbol_count})) {
      status = "the dll file symbols must be sorted"_view;
      return {};
    }
    if (head.dll_infoes) {

      if (!std::ranges::is_sorted(std::span{head.dll_infoes, head.dll_count},
                                  std::ranges::less(),
                                  [](const dll_file_info_t &info) noexcept {
                                    return info.asu256(info);
                                  }) ||
          std::ranges::any_of(
              std::span{head.dll_infoes, head.dll_count}, std::ranges::less(),
              [&](const dll_file_info_t &info) noexcept {
                return info.offset_zero > info.offset_zero + info.path_len ||
                       head.info.info.file_size <
                           info.offset_zero + info.path_len;
              })) {
        status = "the dll file infos must be sorted"_view;
        return {};
      }
      std::vector<bool> flags(head.dll_count + 1, false);
      for (uintptr_t indexdll :
           std::span{head.dll_info_index, head.symbol_count}) {
        flags[std::min(indexdll, head.dll_count)] = true;
      }
      flags[head.dll_count] = !flags[head.dll_count];

      if (!std::ranges::all_of(flags)) {
        status = "the dll file infos must be in bounds and used"_view;
        return {};
      }
    }
  }

  return heads;
}

MJZ_NCX_FN std::vector<symbol_table_map_t>
loader_t::to_table_maps(std::vector<dll_header_t> headers,
                        std::vector<uint32_t> priorities) noexcept {
  if (!headers.size() || headers.size() != priorities.size())
    return {};
  if (!status)
    return {};
  size_t i{};
  symbol_table_map_t ret{};
  for (dll_header_t &header : headers) {

    std::vector<dll_info_t> dlls(header.dll_count);
    std::vector<symbol_t> symbols(header.symbol_count);

    if (1 < header.dll_count) {
      size_t i{};
      for (dll_info_t &dll : dlls) {
        dll_file_info_t finfo = header.dll_infoes[i++];
        dll.dll_abi_hash = finfo.dll_abi_hash;

        file_t file{};
        if (!finfo.path_offset) {
          status = " inline dlls unsupported rn"_view;
          return {};
        }
        file.set_path(std::string_view{finfo.path_offset + header.offset_zero,
                                       finfo.path_len});
        status = file.load();
        if (!status)
          return {};
        dll.data = std::move(file);
      }
    } else {
      dll_info_t &dll{dlls.back()};
      dll.dll_abi_hash = header.dll_abi_hash;
      dll.data = std::move(header.info);
      header.dll_prioritis = header.dll_priority;
    }

    size_t i{};
    for (symbol_t &s : symbols) {
      s.hash = header.sorted_symbols[i];
      s.ptr = header.symbol_ptr_offset_and_mask + i;
      s.is_absolotue = 0;
      s.is_ptr_offset = (1 < header.dll_count);
      s.tag = 0;
      s.mask = (*s.ptr) & 0xf;
      s.dll_index = header.dll_info_index[i];
      s.priority = header.dll_prioritis[s.dll_index];
      i++;
    }
    ret.push_back({std::move(dlls), std::move(symbols)});
  }

  return ret;
}

MJZ_NCX_FN std::vector<symbol_table_t>
loader_t::to_tables(std::vector<symbol_table_map_t> arg) noexcept {
  if (!arg.size())
    return {};
  if (!status)
    return {};
  std::vector<symbol_table_t> ret;
  ret.reserve(arg.size() + 1);
  ret.push_back(std::move(symbol_table));
  for (symbol_table_map_t &r : arg) {
    ret.push_back(symbol_table_t::make(std::move(r)));
  }
  return ret;
}

MJZ_NCX_FN optional_ref_t<symbol_table_t>
loader_t::merge_tables(std::vector<symbol_table_t> arg) noexcept {
  if (!arg.size())
    return {};
  if (!status)
    return {};
  symbol_table = merge_tables_to_one(std::move(arg));
  return symbol_table;
}
}; // namespace mcc::dload_ns

#endif // MJZ_MCC_SRC_DLOAD_base_FILE_