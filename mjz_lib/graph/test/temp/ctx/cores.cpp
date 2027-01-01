#include "../mjz_lib.hpp"
using namespace mcc;
MJZ_CX_FN uint64_t u64_mask_maker(index_range_t ir) noexcept {
  return shift_left_uintn(shift_left_uintn(uint64_t(1), ir.n) - 1, ir.i);
}

MJZ_CX_FN uint64_t u64_bit_maker(uint8_t i) noexcept {
  return shift_left_uintn(uint64_t(1), i);
}
struct cache_info_t {
  uint64_t m_read{};
  uint64_t m_write{};
  uint64_t m_non_ptr{};

  MJZ_CX_FN uint64_t is_dead_mask() const noexcept {
    return ~(m_non_ptr | m_write | m_read);
  }
  MJZ_CX_FN uint64_t can_read_mask(uint64_t as_ptr_mask) const noexcept {

    return (m_non_ptr ^ as_ptr_mask) & m_read;
  }
  MJZ_CX_FN uint64_t can_write_mask() const noexcept { return m_write; }
  MJZ_CX_FN uint64_t can_execute_mask() const noexcept {
    return m_non_ptr & ~m_write & ~m_read;
  }
};

struct alignas(64) cache_line_t {
  alignas(64) std::array<char, 64> cache{};
};
struct alignas(64) page_info_t {
  std::array<cache_info_t, 64> info{};
};

struct page_t : page_info_t {
  std::array<cache_line_t, 64> cache{};
};
MJZ_MAYBE_UNUSED
constexpr inline static index_range_t byte_lvl_mask{.i = 0, .n = 6};
constexpr inline static index_range_t cache_lvl_mask{.i = 6, .n = 6};
constexpr inline static index_range_t non_zero_page_adress_mask{.i = 12,
                                                                .n = 52};

struct alignas(32) cache_line_command_t : cache_info_t {
  uint64_t page_cache_index{};
};

struct virtual_machine_t;
struct alignas(hardware_destructive_interference_size) core_t {
  MJZ_NO_MV_NO_CPY_DC(core_t);
  virtual_machine_t &vm;
  void *vm_syscall_fnd{};
  void (*vm_syscall_fnp)(virtual_machine_t &, void *fnd,
                         uintlen_t core_index) noexcept {};
  recycling_inline_two_leveled_interning_vector_t<version_v, uint64_t>
      m_cache_tables{};
  std::vector<cache_line_command_t> m_cache_infos{};
  std::vector<cache_line_t> m_caches{};
  std::jthread execution{};
};

struct virtual_machine_t {
  MJZ_NO_MV_NO_CPY_DC(virtual_machine_t);
  recycling_inline_two_leveled_interning_vector_t<version_v, uint64_t>
      m_virtual_to_pyhisical_page{};
  std::vector<page_t> m_pyhisical_pages{};
  std::vector<std::unique_ptr<core_t>> m_cores{};
  alignas(hardware_destructive_interference_size) uintlen_t
      m_active_cores_count{};

  MJZ_CX_FN uintlen_t get_cache_index(uint64_t ptr) const noexcept {
    return uintlen_t(u64_mask_maker(cache_lvl_mask) & ptr);
  }
  MJZ_CX_FN std::optional<uintlen_t>
  get_page_index(uint64_t ptr) const noexcept {
    return m_virtual_to_pyhisical_page.find(ptr >> non_zero_page_adress_mask.i);
  }

  MJZ_CX_FN void syncronize_core(core_t &c) noexcept {
    for (uintlen_t i : std::views::iota(uintlen_t(), c.m_caches.size())) {
      cache_line_t copy_data = c.m_caches[i];
      cache_info_t &copy_info = c.m_cache_infos[i];
      cache_line_command_t &command = c.m_cache_infos[i];
      uintlen_t cache_data = get_cache_index(command.page_cache_index);
      uintlen_t page_index =
          command.page_cache_index >> non_zero_page_adress_mask.i;
      cache_info_t &real_info = m_pyhisical_pages[page_index].info[cache_data];
      cache_line_t &real_data_ref =
          m_pyhisical_pages[page_index].cache[cache_data];
      cache_line_t real_data = real_data_ref;
      uint64_t violation =
          copy_info.m_read & ~real_info.can_read_mask(copy_info.m_non_ptr);
      violation |= copy_info.m_write & ~real_info.m_write;
      uint64_t can_w = copy_info.m_write & ~violation;
      uint64_t can_r = copy_info.m_read & ~violation;
      for (uintlen_t j : std::views::iota(uintlen_t(), uintlen_t(64))) {
        real_data.cache[j] = branchless_teranary(
            nth_bit(can_w, j), copy_data.cache[j], real_data.cache[j]);
        copy_data.cache[j] = branchless_teranary(
            nth_bit(can_r, j), real_data_ref.cache[j], copy_data.cache[j]);
      }

      real_data_ref = real_data;
      c.m_caches[i] = copy_data;

      real_info.m_read |= copy_info.m_write & ~violation;
      copy_info = real_info;
      copy_info.m_write &= ~violation;
      copy_info.m_read &= ~violation;
      copy_info.m_non_ptr &= ~violation;
    }
  }

  MJZ_NCX_FN void run_cores() noexcept {
    uintlen_t c = m_cores.size();
    mjz::threads_ns::atomic_ref_t<uintlen_t> active_cores_count_signal{
        m_active_cores_count};
    active_cores_count_signal.store(c, std::memory_order_release);
    active_cores_count_signal.notify_all();
    std::atomic_thread_fence(std::memory_order_acq_rel);
    while (c) {
      active_cores_count_signal.wait(c, std::memory_order_relaxed);
      c = active_cores_count_signal.load(std::memory_order_acquire);
    };
    for (std::unique_ptr<core_t> &core : m_cores) {
      if (!core)
        continue;
      syncronize_core(*core);
    }
    for (uintlen_t i{}; i < m_cores.size(); i++) {
      if (!m_cores[i])
        continue;
      auto fp = m_cores[i]->vm_syscall_fnp;
      if (!fp)
        continue;
      fp(*this, m_cores[i]->vm_syscall_fnd, i);
    }
  }
};

int main() {
  just_do(&virtual_machine_t::run_cores, &virtual_machine_t::syncronize_core);
}
