

#ifndef MJZ_MCC_SRC_PARSER_parse_FILE_
#define MJZ_MCC_SRC_PARSER_parse_FILE_
#include "../codegen/cgen.hpp"
#include "../lexer/lexer.hpp"
#include "../parser/act.hpp"
#include "../parser/astfmt.hpp"
#include "../sema/sema.hpp"
#include "base.hpp"

namespace mcc::parser_ns {
struct test_folder_node_data_t {

  lexer_ns::file_t file;
  lexer_ns::lexer_output_base_t lex_output;
  parse_output_base_t parse_output;
  str_t folder{};

  MJZ_CX_FN lexer_ns::output_config_t config() const noexcept {
    return lex_output;
  }
  MJZ_CX_FN test_folder_node_data_t(str_t folder_) noexcept
      : file{lexer_ns::file_path_t{folder_ + "/code.txt"_str}},
        folder{folder_} {}
  MJZ_NCX_FN void run() noexcept {
    struct ofile_t : lexer_ns::file_t {
      str_t *buf_out{};
      MJZ_NO_MV_NO_CPY_DC(ofile_t);
      MJZ_CX_FN void operator()(str_t &buf_, str_t path_) noexcept {
        path = std::move(path_);
        buf_out = &buf_;
      }
      MJZ_NCX_FN ~ofile_t() noexcept {
        if (!buf_out)
          return;
        store();
      }
      MJZ_CX_FN ofile_t &operator=(str_t content_) noexcept {
        if (buf_out)
          formatln_to(*buf_out, "{}"_fmt, path);
        content = std::move(content_);
        return *this;
      }
      MJZ_NCX_FN void finish() noexcept {
        if (!buf_out)
          return;
        store();
        buf_out = nullptr;
      }
    };
    static_cast<lexer_ns::output_config_t &>(lex_output) =
        lexer_ns::output_config_t::make_args(
            lexer_ns::file_t::make_load(folder + "/args.txt"_str).content);
    str_t buf_out{};
    ofile_t ids_out;
    ofile_t lex_out;
    ofile_t lexs_out;
    ofile_t ast_out;
    ofile_t out_err;
    ofile_t out_war;
    ofile_t out_pp;
    ofile_t out_sema;
    ofile_t out_c;

    lexer_ns::merr_t err = file.load();
    if (err.err.size()) {
      lex_output.errors.push_back(std::move(err));
      return;
    }
    {
      lex_output = lexer_ns::eval_lex_file(file, config());
      parse_output = eval_parse_file(file, lex_output);
      MJZ_DO_PROFILE(" data formatter to ram ");

      formatln_to(buf_out, "{}"_fmt, folder);
      ids_out(buf_out, folder + "/ids.txt"_str);
      lex_out(buf_out, folder + "/lex.txt"_str);
      lexs_out(buf_out, folder + "/lexs.txt"_str);
      ast_out(buf_out, folder + "/ast.txt"_str);
      out_err(buf_out, folder + "/err.txt"_str);
      out_war(buf_out, folder + "/war.txt"_str);
      if (config().post_parse) {
        out_pp(buf_out, folder + "/pp.dot"_str);
      }
      if (config().semantic_analize) {
        out_sema(buf_out, folder + "/sema.txt"_str);
      }
      if (config().codegen) {
        out_c(buf_out, folder + "/main.c"_str);
      }
      lex_out = formatln("{::nmcfl}\n\n\n"_fmt, lex_output.text_groups);

      if (config().dont_earse_nothing) {
        lexs_out = formatln("{::nmcfle}\n\n\n"_fmt, lex_output.all_text_groups);
      }

      parser_ns::scope_context_t sc{parser_ns::parser_lex_base_t{.file = file}};
      std::swap<parse_output_base_t>(sc, parse_output);

      ids_out =
          formatln("{}\n\n\n\n{}\n\n\n"_fmt, sc.identifiers(), sc.litterals());
      sc.lex_tokens = lex_output.text_groups;
      MJZ_RAII_RELEASE { std::swap<parse_output_base_t>(sc, parse_output); };

      ast_out = formatln("{::nmcf}\n\n\n"_fmt, sc);
      
      if (config().post_parse || config().semantic_analize) {
        sema_ns::fill_scope_names(sc);
      }

      if (config().post_parse) {
        out_pp = post_parse_dot_of(sc);
      }

      if (config().semantic_analize) {
        out_sema = sema_ns::sema_round_t{sc}.run();
      }
      if (config().codegen) {
        out_c = codegen_ns::cgen_t{sc}.run();
      }

      if (config().post_parse || config().semantic_analize) {
        sema_ns::fill_scope_names(sc);
      }

      if (config().post_parse) {
        out_pp = post_parse_dot_of(sc);
      }

      if (config().semantic_analize) {
        out_sema = sema_ns::sema_round_t{sc}.run();
      }
      if (config().codegen) {
        out_c = codegen_ns::cgen_t{sc}.run();
      }

      out_err =
          (lexer_error_massage_in(lex_output.errors, lex_output.line_groups) +
           lexer_error_massage_in(sc.errors, lex_output.line_groups));

      out_war =
          (lexer_error_massage_in(lex_output.warnings, lex_output.line_groups) +
           lexer_error_massage_in(sc.warnings, lex_output.line_groups));
    }
    mcc_log(buf_out);
    if (config().code_run) {
      str_t cmd = format(
          "(clang {0}/main.c -o {0}/run.bin || gcc {0}/main.c -o {0}/run.bin) "
          "> {0}/cc.txt 2>&1 ; [ -f {0}/run.bin ] && {0}/run.bin > {0}/run.txt "
          "2>&1 ; touch {0}/run.txt ; true"_fmt,
          folder);
      out_c.finish();
      std::ignore = std::system(cmd.as_c_str());
    }
  }
};

MJZ_NCX_FN std::vector<test_folder_node_data_t>
find_test_folders(str_t base_path) noexcept {
  MJZ_DO_PROFILE(" find_test_folders ");
  std::vector<test_folder_node_data_t> present_list{};
  const std::filesystem::path sandbox{base_path.as_c_str()};
  for (const std::filesystem::directory_entry &dir_entry :
       std::filesystem::recursive_directory_iterator{
           sandbox,
           std::filesystem::directory_options::skip_permission_denied}) {
    if (!dir_entry.is_directory() ||
        !std::filesystem::exists(
            std::filesystem::path{dir_entry.path() / "code.txt"}))
      continue;
    present_list.emplace_back(format("{:s}"_fmt, dir_entry.path().string()));
  }
  return present_list;
}

MJZ_NCX_FN void
resolve_test_folders(conv_range_of_c<test_folder_node_data_t &> auto &&folders,
                     uintlen_t cuncurency_count = 0) noexcept {
  constexpr auto task_fn = [](test_folder_node_data_t *ptr) noexcept {
    ptr->run();
  };

  if (!cuncurency_count) {
    for (test_folder_node_data_t &s : folders) {
      task_fn(&s);
    }
    return;
  }
  cuncurency_count = std::min<uintlen_t>(
      uintlen_t(std::ranges::distance(folders)), cuncurency_count);
  threads_ns::worker_ns::single_producer_worker_pool_t<
      test_folder_node_data_t *, task_fn>
      pool{cuncurency_count};
  {
    for (test_folder_node_data_t &s : folders) {
      pool.assign(&s);
    }
  }
  pool.shutdown();
}
}; // namespace mcc::parser_ns

#endif // MJZ_MCC_SRC_PARSER_parse_FILE_
