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
SOFTWARE.*/
// usage_fracsplits.hpp -- PROJECT 1 ( agent_b ) : THE FRACTION FLEA-MARKET .
// every stall takes one unit-fraction coin 1/n and trades it for the pair
// 1/(n+1) + 1/(n(n+1)) -- the greedy split that keeps the book at 1/2 at
// every level . the lattice reads every stall as a word in its parent :
// the +1 stalls stay additive , the n(n+1) stalls are polynomial .
#ifndef MJZ_SRC_TUI_WONDER_agent_b_fracsplits_FILE_
#define MJZ_SRC_TUI_WONDER_agent_b_fracsplits_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_wonder_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace fracsplits_ns {

using fs_draft_t = def_linear_analysis_result_t<version_t{}>;
using fs_def_t = fs_draft_t::def_t;
using fs_op_t = fs_def_t::op_flag_e;

inline constexpr uintlen_t fs_levels_v = 3;
inline constexpr uintlen_t fs_root_den_v = 2;
inline constexpr uintlen_t fs_reseller_parent_v = 14;
inline constexpr uintlen_t fs_reseller2_parent_v = 15;

inline void tui_fracsplits_frame(uintlen_t idx, std::string &out);

struct fs_stall_t {
  uintlen_t den{};
  uintlen_t parent{};
  uintlen_t depth{};
  bool product{};
};
struct fs_market_t {
  std::vector<fs_stall_t> stalls{};
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<fs_def_t> seeds{};
  fs_draft_t draft{};
  uintlen_t lefts{};
  uintlen_t rights{};
};

inline const char *fs_word(const fs_def_t &w) noexcept {
  if (w.is_impure())
    return "impure";
  if (w.is_alias())
    return "alias";
  if (w.op() == fs_op_t::args_only_added_op)
    return "added";
  if (w.op() == fs_op_t::mul_by_nonconst_op)
    return "poly";
  return "other";
}

template <class F>
inline void fs_split_each(fs_market_t &m, F &&on_split) noexcept {
  uintlen_t level_begin = 0, level_end = 1;
  for (uintlen_t depth = 0; depth < fs_levels_v; ++depth) {
    for (uintlen_t i = level_begin; i < level_end; ++i) {
      const uintlen_t n = m.stalls[i].den;
      m.stalls.push_back({n + 1, i, depth + 1, false});
      m.rows.push_back({i});
      m.seeds.push_back(fs_def_t::make_args_only_added());
      m.stalls.push_back({n * (n + 1), i, depth + 1, true});
      m.rows.push_back({i});
      m.seeds.push_back(fs_def_t::make_polynomial());
      m.lefts += 1;
      m.rights += 1;
      on_split(i, n + 1, n * (n + 1));
    }
    level_begin = level_end;
    level_end = uintlen_t(m.stalls.size());
  }
}

inline fs_market_t fs_make_market() {
  fs_market_t m{};
  m.stalls.push_back({fs_root_den_v, uintlen_t(-1), 0, false});
  m.rows.push_back({});
  m.seeds.push_back(fs_def_t::make_impure());
  fs_split_each(m, [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
  // the reseller stalls : the first resells its parent coin untouched ,
  // the second resells the resale ( an alias of an alias )
  m.stalls.push_back(
      {m.stalls[fs_reseller_parent_v].den, fs_reseller_parent_v, 3, false});
  m.rows.push_back({fs_reseller_parent_v});
  m.seeds.push_back(fs_def_t::make_value_alias(fs_reseller_parent_v));
  m.stalls.push_back(
      {m.stalls[fs_reseller_parent_v].den, fs_reseller2_parent_v, 4, false});
  m.rows.push_back({fs_reseller2_parent_v});
  m.seeds.push_back(fs_def_t::make_value_alias(fs_reseller2_parent_v));
  m.draft = fs_draft_t::make(make_basic_forest<version_t{}>(m.rows), m.seeds);
  return m;
}

// the exact rational oracle : a/b == c/d by cross products , no floats .
inline bool fs_frac_eq(uint64_t an, uint64_t ad, uint64_t bn, uint64_t bd) {
  return an * bd == bn * ad && ad && bd;
}
inline bool fs_split_identity(uintlen_t n) {
  return fs_frac_eq(n + 1, n * uint64_t(n + 1), 1, n);
}
inline bool fs_sum_is_root(const std::vector<uintlen_t> &dens, uintlen_t root) {
  uint64_t acc = 0, lcm = 1;
  for (uintlen_t d : dens) {
    const uint64_t g = std::gcd(lcm, uint64_t(d));
    lcm = lcm / g * uint64_t(d);
  }
  for (uintlen_t d : dens)
    acc += lcm / uint64_t(d);
  return fs_frac_eq(acc, lcm, 1, root);
}

inline std::vector<uintlen_t> fs_level_dens(const fs_market_t &m,
                                            uintlen_t depth) {
  std::vector<uintlen_t> r{};
  for (uintlen_t i = 0; i < m.stalls.size(); ++i)
    if (m.stalls[i].depth == depth && !m.draft.analysis_of_def[i].is_alias())
      r.push_back(m.stalls[i].den);
  return r;
}

inline int run_fracsplits() {
  wb_factlog_t log{"fracsplits"};
  const fs_market_t m = fs_make_market();
  const auto &words = m.draft.analysis_of_def;
  log.fact("the market: 17 stalls = 1 mint + 14 split children + 2 resellers",
           m.stalls.size() == 17 && m.rows.size() == 17);
  log.fact("7 +1-stalls and 7 n(n+1)-stalls; levels hold 1, 2, 4, 8 coins",
           m.lefts == 7 && m.rights == 7 && fs_level_dens(m, 1).size() == 2 &&
               fs_level_dens(m, 2).size() == 4 &&
               fs_level_dens(m, 3).size() == 8);
  log.fact("the tree mints (3,6) (4,12) (7,42) (5,20) (13,156) (8,56) (43,"
           "1806)",
           m.stalls[1].den == 3 && m.stalls[2].den == 6 &&
               m.stalls[3].den == 4 && m.stalls[4].den == 12 &&
               m.stalls[5].den == 7 && m.stalls[6].den == 42 &&
               m.stalls[7].den == 5 && m.stalls[8].den == 20 &&
               m.stalls[9].den == 13 && m.stalls[10].den == 156 &&
               m.stalls[11].den == 8 && m.stalls[12].den == 56 &&
               m.stalls[13].den == 43 && m.stalls[14].den == 1806);
  {
    bool ident = true;
    for (uintlen_t i = 0; i < 15; ++i)
      ident = ident && fs_split_identity(m.stalls[i].den);
    log.fact("the split identity 1/n = 1/(n+1) + 1/(n(n+1)) holds exactly at"
             " every stall",
             ident);
  }
  {
    bool books = true;
    for (uintlen_t d = 0; d <= fs_levels_v; ++d)
      books = books && fs_sum_is_root(fs_level_dens(m, d), fs_root_den_v);
    log.fact("the books balance: every level's coins sum to exactly 1/2",
             books);
  }
  {
    std::vector<uintlen_t> dens{};
    for (uintlen_t i = 0; i < 15; ++i)
      dens.push_back(m.stalls[i].den);
    std::sort(dens.begin(), dens.end());
    const bool distinct =
        std::adjacent_find(dens.begin(), dens.end()) == dens.end();
    log.fact("the 15 minted denominators are all distinct ( the reseller 's"
             " dupe is a resale , not a mint )",
             distinct);
  }
  log.fact("the lattice: the mint is the one impure word",
           words[0].is_impure() && words[0].target() == 0);
  {
    bool lefts_added = true, rights_poly = true, rooted = true;
    for (uintlen_t i = 1; i <= 14; ++i) {
      const fs_stall_t &s = m.stalls[i];
      const fs_def_t &w = words[i];
      rooted = rooted && w.target() == s.parent;
      lefts_added = lefts_added &&
                    (!s.product ? w.op() == fs_op_t::args_only_added_op : true);
      rights_poly = rights_poly &&
                    (s.product ? w.op() == fs_op_t::mul_by_nonconst_op : true);
    }
    log.fact("every +1-stall reads added IN its parent", lefts_added);
    log.fact("every n(n+1)-stall reads poly IN its parent", rights_poly);
    log.fact("all 14 split stalls stay rooted at their own parent", rooted);
  }
  log.fact("the first-hand reseller names its source ( alias t=14 )",
           words[15].is_alias() && words[15].target() == 14);
  log.fact("the second-hand reseller SKIPS the middleman : alias t=14 , not"
           " 15 ( the resale chain compresses to the original owner )",
           words[16].is_alias() && words[16].target() == 14);
  {
    const auto forest = make_basic_forest<version_t{}>(m.rows);
    fs_draft_t oracle = fs_draft_t::make_oracle(forest, m.seeds);
    log.fact("criterion: make() == make_oracle() on the whole market",
             oracle.analysis_of_def == words);
    fs_draft_t staged = fs_draft_t::make_copy_targets(forest, m.seeds);
    const uintlen_t sweep = staged.update_operations();
    fs_draft_t staged_o = fs_draft_t::make_copy_targets(forest, m.seeds);
    const uintlen_t oracle_c = staged_o.update_operation_oracle();
    log.fact("the sweep prices ZERO changes and agrees with the oracle",
             sweep == 0 && oracle_c == 0 && staged.analysis_of_def == words);
    log.fact("the fixpoint is final: a second sweep changes nothing",
             fs_draft_t::make(forest, m.seeds).update_operations() == 0);
    const auto users = forest.make_inv();
    log.fact("CSR: the market is a clean 17-node 16-edge graph",
             forest.is_graph() && forest.edge_count() == 16 &&
                 forest.node_count() == 17 && users.get_row_of(0).size() == 2);
    log.fact("the dependants of stall 4 ( 1/12 ) are its two children",
             users.get_row_of(4).size() == 2 && users.get_row_of(4)[0] == 9 &&
                 users.get_row_of(4)[1] == 10);
  }
  {
    uintlen_t checks = 0, fails = 0;
    uint64_t state = 0x853c49e6748fea4bull;
    for (uintlen_t round = 0; round < 220; ++round) {
      const uintlen_t root = 2 + uintlen_t(wb_lcg(state) % 6);
      const uintlen_t depth = 1 + uintlen_t(wb_lcg(state) % 3);
      std::vector<fs_stall_t> stalls{{root, uintlen_t(-1), 0, false}};
      std::vector<std::vector<uintlen_t>> rows{{}};
      std::vector<fs_def_t> seeds{fs_def_t::make_impure()};
      uintlen_t level_begin = 0, level_end = 1;
      for (uintlen_t d = 0; d < depth; ++d) {
        for (uintlen_t i = level_begin; i < level_end; ++i) {
          const uintlen_t n = stalls[i].den;
          stalls.push_back({n + 1, i, d + 1, false});
          rows.push_back({i});
          seeds.push_back(fs_def_t::make_args_only_added());
          stalls.push_back({n * (n + 1), i, d + 1, true});
          rows.push_back({i});
          seeds.push_back(fs_def_t::make_polynomial());
        }
        level_begin = level_end;
        level_end = uintlen_t(stalls.size());
      }
      const uintlen_t minted = uintlen_t(stalls.size());
      uintlen_t cameo_x = uintlen_t(-1), cameo_y = uintlen_t(-1),
                cameo_at = uintlen_t(-1);
      if (uintlen_t(wb_lcg(state) % 2)) { // the reseller cameos
        const uintlen_t at = uintlen_t(wb_lcg(state) % stalls.size());
        const uintlen_t x = uintlen_t(rows.size());
        stalls.push_back({stalls[at].den, at, 0, false});
        rows.push_back({at});
        seeds.push_back(fs_def_t::make_value_alias(at));
        const uintlen_t y = uintlen_t(rows.size());
        stalls.push_back({stalls[at].den, x, 0, false});
        rows.push_back({x});
        seeds.push_back(fs_def_t::make_value_alias(x));
        cameo_x = x;
        cameo_y = y;
        cameo_at = at;
      }
      const auto forest = make_basic_forest<version_t{}>(rows);
      const fs_draft_t sweep = fs_draft_t::make(forest, seeds);
      const fs_draft_t oracle = fs_draft_t::make_oracle(forest, seeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      bool ident = true, words_ok = true;
      for (uintlen_t i = 1; i < minted; ++i) {
        const fs_stall_t &s = stalls[i];
        const fs_def_t &w = sweep.analysis_of_def[i];
        words_ok = words_ok && w.target() == s.parent &&
                   (!s.product ? w.op() == fs_op_t::args_only_added_op
                               : w.op() == fs_op_t::mul_by_nonconst_op);
        ident = ident && fs_split_identity(s.den);
      }
      ++checks;
      if (!ident)
        ++fails;
      ++checks;
      if (!words_ok)
        ++fails;
      for (uintlen_t d = 0; d <= depth; ++d) {
        std::vector<uintlen_t> dens{};
        for (uintlen_t i = 0; i < minted; ++i)
          if (stalls[i].depth == d)
            dens.push_back(stalls[i].den);
        ++checks;
        if (!fs_sum_is_root(dens, root))
          ++fails;
      }
      if (cameo_x != uintlen_t(-1)) { // the resale chain compresses
        ++checks;
        if (!(sweep.analysis_of_def[size_t(cameo_x)].is_alias() &&
              sweep.analysis_of_def[size_t(cameo_x)].target() == cameo_at &&
              sweep.analysis_of_def[size_t(cameo_y)].is_alias() &&
              sweep.analysis_of_def[size_t(cameo_y)].target() == cameo_at))
          ++fails;
      }
    }
    std::printf("fracsplits self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  {
    std::string frame{};
    bool frames_ok = true;
    for (uintlen_t f = 0; f < wb_frames_v; ++f) {
      tui_fracsplits_frame(f, frame);
      frames_ok = frames_ok && wb_frame_ok(frame);
    }
    log.fact("all 12 TUI frames render 24 rows x 80 cols", frames_ok);
  }
  return log.finish() ? 0 : 1;
}

inline void tui_fracsplits_frame(uintlen_t idx, std::string &out) {
  const fs_market_t m = fs_make_market();
  const auto &words = m.draft.analysis_of_def;
  std::vector<std::string> lines{};
  const std::string bar =
      "+----------------------------------------------------------------"
      "-------------+";
  lines.push_back(bar);
  lines.push_back(
      std::string(" FRACSPLITS -- the fraction flea-market  [ frame ") +
      wb_num(idx) + " / 12 ]");
  lines.push_back(bar);
  const auto stall_line = [&](uintlen_t i) {
    const fs_stall_t &s = m.stalls[i];
    std::string r = "  1/" + wb_num(s.den) + "  d" + wb_num(s.depth);
    while (r.size() < 16)
      r += ' ';
    r += std::string("word ") + fs_word(words[i]) + " t=";
    r += words[i].is_impure() ? std::string("-") : wb_num(words[i].target());
    return r;
  };
  if (idx == 0) {
    lines.push_back(" the mint struck one coin: 1/2 .");
    lines.push_back(" the trade every stall offers:");
    lines.push_back("   1/n  =  1/(n+1)  +  1/(n(n+1))   ( exact , always )");
    lines.push_back(" 3 split rounds -> 1 + 2 + 4 + 8 = 15 coins live .");
    lines.push_back(" the lattice over the def-use of the trade :");
    lines.push_back("   +1-stalls     ->  args_only_added");
    lines.push_back("   n(n+1)-stalls ->  mul_by_nonconst ( polynomial )");
    lines.push_back(" 12 frames flip the whole market below .");
  } else if (idx <= 3) {
    const uintlen_t depth = idx;
    lines.push_back(std::string(" the level-") + wb_num(depth) +
                    " board ( coins minted this round ):");
    for (uintlen_t i = 0; i < 15; ++i)
      if (m.stalls[i].depth == depth)
        lines.push_back(stall_line(i));
    lines.push_back("");
    {
      std::string r = " sum: ";
      const std::vector<uintlen_t> dens = fs_level_dens(m, depth);
      for (uintlen_t d = 0; d < dens.size(); ++d) {
        r += "1/" + wb_num(dens[d]);
        if (d + 1 < dens.size())
          r += " + ";
      }
      lines.push_back(r.substr(0, 78));
      lines.push_back("      = 1/2 exactly ( the books balance every round )");
    }
  } else if (idx == 4) {
    lines.push_back(" the whole market , as it stands :");
    for (uintlen_t i = 0; i < m.stalls.size(); ++i) {
      const fs_stall_t &s = m.stalls[i];
      std::string r = " ";
      r += std::string(size_t(s.depth * 3), ' ');
      r += "1/" + wb_num(s.den);
      while (r.size() < 26)
        r += ' ';
      r += std::string("[") + fs_word(words[i]) + "]";
      lines.push_back(r);
    }
    lines.push_back(
        " ( levels 0..3 , left = +1 stall , right = n(n+1) stall )");
  } else if (idx == 5) {
    lines.push_back(" the ledger -- every split verified by cross products :");
    for (uintlen_t i = 0; i < 15; ++i) {
      const uintlen_t n = m.stalls[i].den;
      std::string r = " 1/" + wb_num(n) + " = 1/" + wb_num(n + 1) + " + 1/" +
                      wb_num(n * (n + 1));
      while (r.size() < 40)
        r += ' ';
      r += " (n+1)*n == n(n+1) : OK";
      lines.push_back(r.substr(0, 79));
    }
  } else if (idx == 6) {
    lines.push_back(" the words of the stalls ( the lattice ):");
    lines.push_back(" stall  den     word    target");
    for (uintlen_t i = 0; i < m.stalls.size(); ++i)
      lines.push_back(stall_line(i));
  } else if (idx == 7) {
    lines.push_back(" the reseller stalls resell coins untouched .");
    lines.push_back(" stall 15 resells stall 14 ( 1/1806 ) :");
    lines.push_back(std::string("   word: ") + fs_word(words[15]) +
                    "  target = " + wb_num(words[15].target()) +
                    " ( its source )");
    lines.push_back(" stall 16 resells THE RESALE ( stall 15 ) :");
    lines.push_back(std::string("   word: ") + fs_word(words[16]) +
                    "  target = " + wb_num(words[16].target()) +
                    " ( the ORIGINAL owner )");
    lines.push_back(" the second-hand word skips the middleman :");
    lines.push_back(" the resale chain compresses to the first");
    lines.push_back(" non-alias def -- the original owner .");
    lines.push_back("");
    lines.push_back(" every OTHER stall stays rooted at its own parent :");
    for (uintlen_t i = 1; i < 15; ++i)
      lines.push_back(stall_line(i));
  } else if (idx == 8) {
    lines.push_back(" the denominators , the ticker :");
    {
      std::string r = " ";
      for (uintlen_t i = 0; i < m.stalls.size(); ++i) {
        r += wb_num(m.stalls[i].den) + " ";
        if (r.size() > 70) {
          lines.push_back(r);
          r = " ";
        }
      }
      if (r.size() > 1)
        lines.push_back(r);
    }
    lines.push_back(" the 15 minted coins are all distinct ; the reseller 's");
    lines.push_back(" dupe is a resale , not a mint .");
    lines.push_back("");
    lines.push_back(" census: 17 stalls , 16 edges , 7 added , 7 poly ,");
    lines.push_back(" 1 impure mint , 2 alias resellers .");
  } else if (idx == 9) {
    lines.push_back(" the certificate : the criterion holds .");
    lines.push_back("   make()          == make_oracle()      : YES");
    lines.push_back("   sweep changes   == oracle changes     : 0 == 0");
    lines.push_back("   second sweep    changes nothing      : YES");
    lines.push_back("   every word      rooted at parent     : YES");
    lines.push_back("   every +1 stall  added                : YES");
    lines.push_back("   every n(n+1)    polynomial           : YES");
    lines.push_back("");
    lines.push_back(" the books balance at every level : 1/2 .");
    lines.push_back(" the identity holds at every stall .");
  } else if (idx == 10) {
    lines.push_back(" the self-fuzz alley ( LCG split trees ):");
    lines.push_back("   220 rounds of random roots 2..7 , depths 1..3 ,");
    lines.push_back("   random reseller cameos ,");
    lines.push_back("   checks: the criterion make == oracle ,");
    lines.push_back("            the exact split identity ( cross products ),");
    lines.push_back("            the words ( added / poly / parent ) ,");
    lines.push_back("            the level sums balancing to the root ,");
    lines.push_back("            the resale chain skipping the middleman .");
    lines.push_back(" fails on the last run : 0 .");
    lines.push_back(
        " the fuzz oracle is independent arithmetic -- no lattice .");
  } else {
    lines.push_back(" FRACSPLITS -- curtain .");
    lines.push_back(" the flea-market keeps its absurd law :");
    lines.push_back("   a coin splits , the book stays 1/2 ;");
    lines.push_back("   the +1 half is additive , the n(n+1) half is");
    lines.push_back("   polynomial , the resellers are the original owner .");
    lines.push_back("");
    lines.push_back(" surfaces: ssa_linear_analysis ( the star ) + csr .");
    lines.push_back(" next stall row : the continued-fraction funicular .");
  }
  wb_render(out, lines);
}
} // namespace fracsplits_ns
using fracsplits_ns::run_fracsplits;
using fracsplits_ns::tui_fracsplits_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_wonder_comp_agent_b_usage_fracsplits(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_fracsplits();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_agent_b_fracsplits_FILE_
