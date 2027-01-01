#ifndef MJZ_MCC_SRC_LEXER_base_FILE_
#define MJZ_MCC_SRC_LEXER_base_FILE_
#include "../engine/database.hpp"
namespace mcc::lexer_ns {
#define MJZ_CX_LEX_FN MJZ_CX_FN
struct file_path_t {
  str_t path{};
};
struct file_t;
struct minimal_location_t {
  index_range_t section{};
  index_range_t smallsec{};
  uintlen_t line_index{};
  uintlen_t line_count{};
  const file_t &file;
};

struct merr_t {
  str_t err{};
  minimal_location_t loc;
};
template <class T> using result_t = std::expected<T, merr_t>;
struct file_t : file_path_t {
  str_t content{};
  MJZ_NCX_FN merr_t load() noexcept {
    MJZ_DO_PROFILE(" fread to ram ");
    return err_impl(load_impl());
  }
  MJZ_NCX_FN merr_t store() noexcept {
    MJZ_DO_PROFILE(" fwrite to disk ");
    return err_impl(store_impl());
  }
  MJZ_NCX_FN static file_t make_load(str_t &&path_) noexcept {
    file_t ret{};
    ret.path = std::move(path_);
    ret.load();
    return ret;
  }
  MJZ_CX_FN merr_t err_impl(sview_t sw) const noexcept {
    return merr_t{.err{sw}, .loc{.file = *this}};
  }
  MJZ_NCX_FN sview_t load_impl() noexcept;
  MJZ_NCX_FN sview_t store_impl() noexcept;
};

MJZ_NCX_FN sview_t file_t::load_impl() noexcept {

  const char *cpath = path.as_c_str();

  if (!cpath)
    return "no file to be opened";
  if constexpr (false) {

    std::ifstream f{cpath, std::ios::binary | std::ios::in};
    if (!f || !content.append_data_with_range(
                  std::ranges::subrange(std::istreambuf_iterator<char>(f),
                                        std::istreambuf_iterator<char>())))
      return " :( ";
    return "";
  }

  content.clear();
  FILE *fp = nullptr;
  MJZ_MSVC_ONLY_CODE_(std::ignore = fopen_s(&fp, cpath, "rb"))
  MJZ_GCC_ONLY_CODE_(fp = std::fopen(cpath, "rb"));
  if (!fp)
    return "file cannot be opened";

  MJZ_RAII_RELEASE { fclose(fp); };
  if (fseek(fp, 0L, SEEK_END) != 0) {
    return "file cannot be opened";
  }
  intlen_t fz = ftell(fp);

  if (!fz) {
    return "";
  }
  if (fz == -1) {
    return "file cannot be opened";
  }
  char *cdata = content.reserve_data_with_char_unsafe_impl_(uintlen_t(fz), 0,
                                                            uintlen_t(-1));
  if (!cdata) {
    return "file too large to be opened";
  }
  size_t csz = content.size();
  rewind(fp);
  if (fread(cdata, 1, csz, fp) != csz) {
    content.clear();
    return "file cannot be read from";
  }
  return "";
}
MJZ_NCX_FN sview_t file_t::store_impl() noexcept {

  const char *cpath = path.as_c_str();
  size_t csz = content.size();
  const char *cdata = content.data();
  if (!cpath)
    return "no file to be opened";
  if constexpr (false) {

    std::ofstream(cpath, std::ios::binary) << std::string_view{cdata, csz};
    return "";
  }
  FILE *fp = nullptr;
  MJZ_MSVC_ONLY_CODE_(std::ignore = fopen_s(&fp, cpath, "wb"))
  MJZ_GCC_ONLY_CODE_(fp = std::fopen(cpath, "wb"));
  if (!fp)
    return "file cannot be opened";
  MJZ_RAII_RELEASE { fclose(fp); };
  if (csz != fwrite(cdata, 1, csz, fp)) {
    return "file cannot to be stored";
  }
  return "";
}

struct line_t {
  index_range_t content{};
  uintlen_t index{};
  uintlen_t count{};
  MJZ_CX_FN index_range_t lines() const noexcept { return {index, count}; }
  MJZ_CX_FN static line_t from_union(line_t j, line_t i) noexcept {
    auto [i_, n] = index_range_t::from_union(j.lines(), i.lines());
    return {index_range_t::from_union(j.content, i.content), i_, n};
  }
  MJZ_CX_FN static line_t from_insersection(line_t j, line_t i) noexcept {
    auto [i_, n] = index_range_t::from_insersection(j.lines(), i.lines());
    return {index_range_t::from_insersection(j.content, i.content), i_, n};
  }
};

struct expr_t {
  enum kind_e : uintlen_t {
    idk_kind,
    eof_kind,
    newline_kind,
    space_kind,
    single_litteral_kind,
    double_litteral_kind,
    raw_litteral_kind,
    double_comment_kind,
    single_comment_kind,
    raw_comment_kind,
    // dont touch order
    numbry_dec_kind,
    numbry_bin_kind,
    numbry_hex_kind,
    numbry_oct_kind,
    numbry_kind,
    //
    namey_kind,
    mathy_kind,
    litdot_kind,
  };
  line_t line{};
  uintlen_t expr_index : sizeof(uintlen_t) * 8 - 5 {};
  uintlen_t expr_kind : 5 {idk_kind};
};

}; // namespace mcc::lexer_ns

namespace mcc::engine_ns {

using await_transfer_t = mjz::corot_ns::await_transfer_t<version_v>;
using suspend_always_t = mjz::corot_ns::suspend_always_t<version_v>;
using suspend_never_t = mjz::corot_ns::suspend_never_t<version_v>;
using suspend_if_t = mjz::corot_ns::suspend_if_t<version_v>;
using get_promise_tag_t = mjz::corot_ns::get_promise_tag_t;
using mcc::lexer_ns::merr_t;
using mcc::lexer_ns::result_t;

struct error_tag {
  merr_t err;
};
template <> struct claculate_hash_of_t<merr_t> {
  MJZ_CX_FN auto static calc(const merr_t &elem) noexcept {
    hash64xN_engine_t<version_v, sizeof(uinthash_t) / 8> hasher{};
    hasher.feed(elem.loc.section.i);
    hasher.feed(elem.loc.section.n);
    hasher.feed(elem.loc.smallsec.i);
    hasher.feed(elem.loc.smallsec.n);
    hasher.feed(elem.loc.line_index);
    hasher.feed(elem.loc.line_count);
    for (uint64_t ue : claculate_hash_of(elem.err).words) {
      hasher.feed(ue);
    }
    return uinthash_t(hasher.get());
  }
  MJZ_CX_FN uinthash_t operator()(const merr_t &arg) const noexcept {
    return calc(arg);
  }
};
};     // namespace mcc::engine_ns
#endif // MJZ_MCC_SRC_LEXER_base_FILE_