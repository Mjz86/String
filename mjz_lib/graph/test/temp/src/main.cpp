
#include "parser/parse.hpp"

int main(int argc, const char *const *argv) {

  using namespace mcc;
  str_t base_path =
#ifdef __linux__
      "/mnt/c/Users/Mehdi/Documents/code_projects/generic_string_class/mcc/tests"_str
#else
      "C:/Users/Mehdi/Documents/code_projects/generic_string_class/mcc/tests"_str
#endif
      ;
  uintlen_t cuncurency_count{std::thread::hardware_concurrency()};
  if (1 < argc) {
    auto opt =
        format("{:s}"_fmt, std::string_view(argv[1])).to_integral<uintlen_t>();
    if (opt) {
      cuncurency_count = *opt;
    } else {
      std::cout << " first argument is not a number  \n";
    }
  }
  if (2 < argc) {
    base_path = format("{:s}"_fmt, std::string_view(argv[2]));
  }

  using namespace parser_ns;
  auto folders = find_test_folders(base_path);
  resolve_test_folders(folders, cuncurency_count);
  mcc_log(formatln(" {} folders "_fmt, folders.size()));

  return 0;
}