/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// the per-iteration shared state : the prologue of fuzz_iteration
// builds it ( the cfg draw and its derived views ) , every section
// driver takes it by reference . the s1 round fills the dominator
// reference ; the s4 round fills the rename reference .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_state_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_state_FILE_

#include "fuzz_graph_gen.hpp"
#include "fuzz_oracles.hpp"
#include <cstdint>
#include <random>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

struct fuzz_state_t {
  std::mt19937_64 &rng;
  uint64_t seed{};
  fuzz_cfg_t c{};
  uintlen_t n{};
  uintlen_t first_entry{};
  ref_dominators_t ref{std::vector<std::vector<uintlen_t>>{},
                       std::vector<uintlen_t>{}};
  ref_rename_t rr{};
};

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
