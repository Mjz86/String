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
// usage_wicksight.hpp -- PROJECT 4 : the wick sight . the keepers read
// the WORDS themselves -- every op code x the four target shapes sweep
// ( the packing + the getters + the setters + the class-family
// predicates ) , the vocabulary discipline of the new surface .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_wicksight_FILE_
#define MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_wicksight_FILE_

namespace mjz::graph_ns::test_ns {

using ws_draft_t = def_linear_analysis_result_t<version_t{}>;
using ws_def_t = ws_draft_t::def_t;
using ws_op_t = ws_def_t::op_flag_e;

inline int ws_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("wicksight: %s ... FAIL\n", desc);
  } else {
    std::printf("wicksight: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_wicksight() {
  int total = 0;
  int failed = 0;

  // the word sweep : every op code x the four target shapes
  {
    bool packing = true;
    for (uintlen_t op{}; op < 8; ++op) {
      const uintlen_t shapes[4] = {ws_def_t::invalid_target, 0, 3,
                                   uintlen_t(1) << 20};
      for (uintlen_t s{}; s < 4; ++s) {
        const ws_def_t w = ws_def_t::make_def(shapes[s], ws_op_t(op));
        packing = packing && w.op() == ws_op_t(op) &&
                  w.target() == (shapes[s] & ws_def_t::invalid_target) &&
                  w.raw() == w.packed_target_op_;
        const ws_def_t round = ws_def_t::make_def(w.target(), w.op());
        packing = packing && round == w;
      }
    }
    ws_fact(packing,
            "the word sweep : every op x the four target shapes "
            "pack + unpack + round-trip",
            total, failed);
  }
  // the setters
  {
    bool setters = true;
    for (uintlen_t op{}; op < 8; ++op) {
      ws_def_t w = ws_def_t::make_def(5, ws_op_t(op));
      w.set_target(9);
      setters = setters && w.target() == 9 && w.op() == ws_op_t(op);
      w.set_op(ws_op_t((op + 3) % 8));
      setters = setters && w.op() == ws_op_t((op + 3) % 8) && w.target() == 9;
    }
    ws_fact(setters, "the setters keep the other half of the word intact",
            total, failed);
  }
  // the class-family predicates vs the join-table oracle
  {
    bool fams = true;
    for (uintlen_t op{}; op < 8; ++op) {
      const ws_def_t w = ws_def_t::make_def(2, ws_op_t(op));
      const auto in_class = [&](ws_op_t c) noexcept {
        return ws_def_t::join_op(c, w.op()) == c;
      };
      fams = fams && w.is_additive() == in_class(ws_op_t::args_only_added_op);
      fams = fams &&
             w.is_multiplicative() == in_class(ws_op_t::args_mult_by_consts_op);
      fams = fams && w.is_phi() == in_class(ws_op_t::select_merge_op);
      fams =
          fams && w.is_affine() == in_class(ws_op_t::linear_transformation_op);
      fams = fams && w.is_pure_function() ==
                         in_class(ws_op_t::general_pure_function_op);
    }
    ws_fact(fams,
            "the family predicates answer the join-table oracle "
            "( the subclass spelling )",
            total, failed);
  }
  // the unpredictable override : the impure + the uninit answer the base
  {
    const ws_def_t impure = ws_def_t::make_impure();
    const ws_def_t uninit = ws_def_t::make_uninitialized();
    ws_fact((impure.is_impure() && !impure.is_const()) &&
                (uninit.is_uninitialized() && !uninit.is_alias()),
            "the terminal words : the impure + the uninit answer their own "
            "base cases",
            total, failed);
  }
  // the lattice faces : get_lattice == make_lattice ( op ) , the
  // set_lattice round-trip through the folded join
  {
    bool lattice = true;
    for (uintlen_t op{}; op < 8; ++op)
      lattice = lattice && ws_def_t::make_def(1, ws_op_t(op)).get_lattice() ==
                               uint8_t(uint8_t(1) << op);
    for (uintlen_t bits{}; bits < 256; ++bits) {
      ws_def_t w = ws_def_t::make_impure();
      w.set_lattice(uint8_t(bits));
      ws_op_t acc = ws_op_t::value_alias_op;
      for (uintlen_t bit{}; bit < 8; ++bit)
        if ((bits >> bit) & 1)
          acc = ws_def_t::join_op(acc, ws_op_t(bit));
      lattice = lattice && w.op() == acc && w.target() == 0;
    }
    ws_fact(lattice,
            "the lattice faces : the byte folds through the pairwise "
            "join on every one of the 256 wicks",
            total, failed);
  }

  // the self-fuzz : the word sweep + the families on LCG draws
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261234ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const ws_def_t w =
          ws_def_t::make_def(uintlen_t(next() % 40), ws_op_t(next() % 8));
      ++checks;
      if (ws_def_t::make_def(w.target(), w.op()) != w)
        ++fails;
      ++checks;
      if (w.is_unreducible_or_alias() != (w.is_unreducible() || w.is_alias()))
        ++fails;
      ++checks;
      if (w.has_target() != (w.target() != ws_def_t::invalid_target))
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("wicksight: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the wick reading .
inline void wc_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t wc_frames = 12;

inline void tui_wicksight_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % wc_frames;
  wc_pane("WICKSIGHT -- the word reading", "the sight:", out);
  wc_pane("every op x every target", "the families answer", out);
  wc_pane("", "", out);
  const char *sight[9] = {"the ash word",  "the sum word",  "the mul word",
                          "the lin word",  "the cpy word",  "the sel word",
                          "the poly word", "the sage word", "the sight closes"};
  for (uintlen_t i = 0; i < 9; ++i)
    wc_pane(std::string(i == frame % 9 ? "> " : "  ") + sight[i], "", out);
  wc_pane("", "", out);
  wc_pane("the 256 wicks fold", "the packing holds", out);
  wc_pane("the round-trips", "the setters split", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      wc_pane("", "", out);
      ++lines;
    }
  }
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_lattice_comp_agent_a_usage_wicksight(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_wicksight();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_lattice_comp_agent_a_usage_wicksight_FILE_
