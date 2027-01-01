#pragma once
#ifndef MJZ_LIB_INCLUDER_FILE_MCC_
#define MJZ_LIB_INCLUDER_FILE_MCC_
#define MJZ_TRUST_LEVEL_ 10
#include "../../mjz_lib/alllib_import.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <execution>
#include <expected>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <limits>
#include <map>
#include <mutex>
#include <numeric>
#include <queue>
#include <random>
#include <ranges>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#define MCC_SAD_ERR(X) ::mcc::sview_t(MJZ_DEBUG_LOCATION " (sorry)-> " X)
MJZ_EXPORT namespace mcc {
  using namespace mjz;
  using namespace bstr_ns;
  using namespace litteral_ns;
  using namespace allocs_ns;
  using namespace format_ns;
  using namespace fmt_litteral_ns;
  using namespace any_ns;
  using namespace err_ns;
  inline static constexpr version_t version_v{};
  using uint128_t = uintN_t<version_v, 128>;
  using uint256_t = uintN_t<version_v, 256>;
  using uint512_t = uintN_t<version_v, 512>;
  using uint1024_t = uintN_t<version_v, 1024>;
  using sview_t = static_string_view_t<version_v>;
  using dview_t = dynamic_string_view_t<version_v>;
  using view_t = basic_string_view_t<version_v>;
  using str_t = basic_str_t<version_v, basic_str_props_t<version_v>{}>;
  using mstr_t =
      basic_str_t<version_v,
                  basic_str_props_t<version_v>{.is_ownerized = true}>;

  using stview_t = status_view_t<version_v>;

  template <size_t n>
  MJZ_CX_FN uintN_t<version_v, n * 64> claculate_hashN_of_bytes(
      std::span<const char> range) noexcept {
    return uintN_t<version_v, n * 64>(
        claculate_hash64xN_of<version_v, n>(range));
  }

  using uinthash_t = uint256_t;
  MJZ_CX_FN uinthash_t hash_of_bytes(std::span<const char> range) noexcept {
    // TODO: use a better algo
    return claculate_hashN_of_bytes<sizeof(uinthash_t) / 8>(range);
  }
};
MJZ_EXPORT namespace mcc {

  MJZ_CX_FN void mcc_log(const str_t &value) noexcept {
    MJZ_IF_CONSTEVAL { return; }
    [&]() noexcept {
      static std::mutex m;
      std::lock_guard l{m};
      std::ignore = l;
      std::cout << value;
    }();
  }

  struct scoped_timer_t {
    MJZ_NO_MV_NO_CPY(scoped_timer_t);
    int64_t nanos{};
    uintlen_t count{};
    basic_str_t<version_v> view{nullopt};
    MJZ_CX_FN scoped_timer_t(basic_str_t<version_v> name,
                             uintlen_t count_ = 10000000ull) noexcept
        : view{std::move(name)} {
      MJZ_IF_CONSTEVAL {
        count_ = 3;
        return;
      }
      count = count_;
      nanos =
          std::chrono::high_resolution_clock::now().time_since_epoch().count();
    }
    MJZ_CX_FN ~scoped_timer_t() noexcept {
      MJZ_IF_CONSTEVAL { return; }
      nanos -=
          std::chrono::high_resolution_clock::now().time_since_epoch().count();
      nanos = -nanos;
      // idk why but number formatting is broken
      mcc_log(formatln("[{}:{}ps]"_fmt, view, nanos * 1000 / int64_t(count)));
    }

    struct iter {
      scoped_timer_t *ptr{};
      uintlen_t i{};
      MJZ_CX_FN auto &operator++() noexcept {
        i++;
        return *this;
      }
      MJZ_CX_FN auto &operator*() noexcept { return *ptr; }
      MJZ_CX_FN bool operator==(uintlen_t count_) const noexcept {
        return count_ == i;
      }
    };

    MJZ_CX_FN auto begin() noexcept { return iter{this, 0}; }
    MJZ_CX_FN uintlen_t end() const noexcept { return count; }
  };
#define MJZ_BENCHMARK(X)                                                       \
  MJZ_UNUSED mcc::scoped_timer_t X##_benchmarker{                              \
      mcc::basic_str_t<mcc::version_v>(#X), 1}

#define MJZ_DO_PROFILE(X)                                                      \
  MJZ_UNUSED mcc::scoped_timer_t MJZ_UNIQUE_VAR_NAME(profmarker) {             \
    mcc::basic_str_t<mcc::version_v>(MJZ_DEBUG_LOCATION "->" X), 1             \
  }

#define MJZ_BENCHMARK_FOR(X, CNT)                                              \
  for (MJZ_UNUSED auto &X :                                                    \
       mcc::scoped_timer_t{mcc::basic_str_t<mcc::version_v>(#X), CNT})

  MJZ_EXPORT struct rand_t_obj_ {
    std::array<uint64_t, 1024 * 16> u64_s{};
    uint64_t u64_v{};
    std::mt19937_64 gen64{};
    MJZ_NCX_FN void refill() noexcept {
      u64_v = u64_s.size() << 6;
      for (auto &elem : u64_s)
        elem = gen64();
    }
    MJZ_NCX_FN uint64_t uNrand(const uint8_t un) noexcept {
      asserts(asserts.assume_rn, un < 64);
      uint64_t mask = u64_v & 63;
      u64_v ^= mask < un ? mask : 0;
      if (u64_v < un) {
        refill();
      }
      u64_v -= un;
      uint64_t &ref = u64_s[u64_v >> 6];
      mask = ref;
      mask ^= (ref >>= un) << un;
      return mask;
    }
    MJZ_NCX_FN uint64_t u64rand() noexcept {
      u64_v &= uint64_t(-1) << 6;
      if (!u64_v) {
        refill();
      }
      u64_v -= 64;
      return u64_s[u64_v >> 6];
    }
    template <std::unsigned_integral T> MJZ_NCX_FN T urand() noexcept {
      if constexpr (sizeof(T) == 8) {
        return u64rand();
      }
      return T(uNrand(sizeof(T) * 8));
    }
  };

  using index_range_t = basic_index_range_t<version_v>;
};
#endif
