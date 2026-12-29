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
// usage_marblefall.hpp -- the marble adder : the museum 's gravity computer ,
// a hopper of marbles , brass rails and adding gates , and the def-use lattice
// reading every gate 's dependence word off one fixpoint sweep .
#ifndef MJZ_TUI_WONDER_agent_h_marblefall_FILE_
#define MJZ_TUI_WONDER_agent_h_marblefall_FILE_
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

// the machine : 14 brass parts , one fire ( the hopper ) .
inline constexpr uintlen_t mf_parts = 14;

inline std::vector<std::vector<uintlen_t>> mf_rows_() noexcept {
  return {{}, {0}, {1},    {1},    {2},  {3}, {5, 2},
          {}, {6}, {1, 2}, {8, 9}, {10}, {1}, {12, 10}};
}

inline std::array<const char *, mf_parts> mf_names_() noexcept {
  return {"HOPPER the fire",    "RAIL_A brass rail", "RAIL_B rail chain",
          "GATE_A adding gate", "GATE_C carry gate", "GEAR_2 doubling gear",
          "GATE_B adding gate", "WEIGHT brass 7g",   "SPRING iron spring",
          "CARRY the chooser",  "TOP crown node",    "SPLIT the wye",
          "DEAD rail ( dead )", "LEDGER the tally"};
}

using mf_draft_t = def_linear_analysis_result_t<version_t{}>;
using mf_def_t = mf_draft_t::def_t;
using mf_op_t = mf_draft_t::op_flag_e;

inline std::vector<mf_def_t> mf_seeds_() noexcept {
  return {
      mf_def_t::make_impure(),
      mf_def_t::make_value_alias(0),
      mf_def_t::make_value_alias(1),
      mf_def_t::make_def(mf_def_t::invalid_target, mf_op_t::args_only_added_op),
      mf_def_t::make_def(mf_def_t::invalid_target, mf_op_t::select_merge_op),
      mf_def_t::make_def(mf_def_t::invalid_target,
                         mf_op_t::args_mult_by_consts_op),
      mf_def_t::make_def(mf_def_t::invalid_target, mf_op_t::args_only_added_op),
      mf_def_t::make_const(7),
      mf_def_t::make_def(mf_def_t::invalid_target, mf_op_t::mul_by_nonconst_op),
      mf_def_t::make_def(mf_def_t::invalid_target, mf_op_t::select_merge_op),
      mf_def_t::make_def(mf_def_t::invalid_target,
                         mf_op_t::general_pure_function_op),
      mf_def_t::make_value_alias(10),
      mf_def_t::make_uninitialized(),
      mf_def_t::make_def(mf_def_t::invalid_target, mf_op_t::args_only_added_op),
  };
}

inline mf_draft_t mf_light_() noexcept {
  return mf_draft_t::make(make_basic_forest<version_t{}>(mf_rows_()),
                          mf_seeds_());
}

inline void tui_marblefall_frame(uintlen_t idx, std::string &out) noexcept;

// the harness : facts , fuzz , frames -- the museum 's little contract .
inline void mf_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("marblefall: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline std::string mf_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
  return std::string(buf);
}

// the brute : an independent dom-dataflow + closure-join evaluator of the
// whole make() pipeline ( the museum 's own hand-cranked oracle ) .
struct mf_brute_t_ {
  std::vector<std::vector<uintlen_t>> args{};
  std::vector<mf_def_t> seeds{};
  uintlen_t n{};
  std::vector<mf_def_t> defs{};

  void run_() noexcept {
    n = uintlen_t(args.size());
    std::vector<std::vector<uintlen_t>> succ(n);
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b : args[a])
        succ[b].push_back(a);
    std::vector<uintlen_t> fires{};
    for (uintlen_t d = 0; d < n; ++d)
      if (seeds[d].is_impure())
        fires.push_back(d);
    std::vector<char> reach(n, 0);
    std::vector<uintlen_t> stack = fires;
    for (uintlen_t e : fires)
      reach[e] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : succ[u])
        if (!reach[v]) {
          reach[v] = 1;
          stack.push_back(v);
        }
    }
    std::vector<char> is_fire(n, 0);
    for (uintlen_t e : fires)
      is_fire[e] = 1;
    std::vector<std::vector<char>> dom(n, std::vector<char>(n, 0));
    for (uintlen_t v = 0; v < n; ++v)
      if (reach[v]) {
        if (is_fire[v])
          dom[v][v] = 1;
        else
          std::fill(dom[v].begin(), dom[v].end(), 1);
      }
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t v = 0; v < n; ++v) {
        if (!reach[v] || is_fire[v])
          continue;
        std::vector<char> nd(n, 1);
        bool any = false;
        for (uintlen_t p : args[v]) {
          if (!reach[p])
            continue;
          any = true;
          for (uintlen_t k = 0; k < n; ++k)
            nd[k] = nd[k] && dom[p][k];
        }
        if (!any)
          continue;
        nd[v] = 1;
        if (nd != dom[v]) {
          dom[v] = nd;
          changed = true;
        }
      }
    }
    std::vector<uintlen_t> idom(n, uintlen_t(-1));
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reach[v])
        continue;
      if (is_fire[v]) {
        idom[v] = v;
        continue;
      }
      bool found = false;
      for (uintlen_t w = 0; w < n; ++w) {
        if (w == v || !dom[v][w])
          continue;
        bool same = true;
        for (uintlen_t k = 0; k < n; ++k)
          if (dom[w][k] != ((k == v) ? 0 : dom[v][k]))
            same = false;
        if (same) {
          idom[v] = w;
          found = true;
          break;
        }
      }
      if (!found)
        idom[v] = v;
    }
    defs = seeds;
    for (uintlen_t i = 0; i < n; ++i) {
      const mf_def_t old = seeds[i];
      if (old.is_impure() || old.is_uninitialized())
        continue;
      const uintlen_t t = idom[i];
      if (t == i) {
        defs[i] = mf_def_t::make_def(mf_def_t::invalid_target, old.op());
        continue;
      }
      const bool non_visited = (t == uintlen_t(-1));
      if (old.is_alias() && !non_visited && args[i].size() != 1) {
        defs[i] = mf_def_t::make_uninitialized();
        continue;
      }
      if (non_visited) {
        if (!old.is_constlike())
          defs[i] = mf_def_t::make_dependent_const();
        continue;
      }
      if (old.is_constlike()) {
        defs[i] = mf_def_t::make_uninitialized();
        continue;
      }
      defs[i] = mf_def_t::make_def(t, old.op());
    }
    for (uintlen_t i = 0; i < n; ++i) {
      uintlen_t at = i;
      while (defs[at].is_alias() && defs[defs[at].target()].is_alias())
        at = defs[at].target();
      if (defs[i].is_alias())
        defs[i].set_target(defs[at].target());
    }
    for (uintlen_t i = 0; i < n; ++i) {
      const mf_def_t d = defs[i];
      if (d.is_unreducible_or_alias() || !d.has_target() ||
          !defs[d.target()].is_alias())
        continue;
      defs[i].set_target(defs[d.target()].target());
    }
    std::vector<uintlen_t> depth(n, 0);
    for (uintlen_t i = 0; i < n; ++i) {
      if (idom[i] == uintlen_t(-1))
        continue;
      uintlen_t dpt = 0;
      uintlen_t at = i;
      while (idom[at] != at) {
        ++dpt;
        at = idom[at];
      }
      depth[i] = dpt + 1;
    }
    uintlen_t nonconst = 0;
    for (uintlen_t i = 0; i < n; ++i)
      nonconst += uintlen_t(!defs[i].is_constlike());
    if (!nonconst)
      return;
    std::vector<mf_def_t> out = defs;
    for (uintlen_t i = 0; i < n; ++i) {
      mf_def_t cur = defs[i];
      if (cur.is_unreducible_or_alias())
        continue;
      const uintlen_t diving =
          cur.has_target() ? depth[cur.target()] : uintlen_t(0);
      std::vector<char> seen(n, 0);
      std::vector<uintlen_t> work{i};
      seen[i] = 1;
      std::vector<uintlen_t> members{};
      while (!work.empty()) {
        const uintlen_t arg = work.back();
        work.pop_back();
        if (arg != i && arg != cur.target())
          members.push_back(arg);
        for (uintlen_t dep : args[arg]) {
          if (seen[dep])
            continue;
          if (defs[dep].is_unreducible() || depth[dep] <= diving)
            continue;
          seen[dep] = 1;
          work.push_back(dep);
        }
      }
      for (uintlen_t m : members)
        cur.set_op(mf_def_t::join_op(cur.op(), defs[m].op()));
      out[i] = cur;
    }
    defs = out;
  }
};

inline int run_marblefall() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const mf_draft_t r = mf_light_();

  // the lattice itself : the join is a true join .
  {
    uintlen_t bad = 0;
    for (uintlen_t a = 0; a < 8; ++a)
      for (uintlen_t b = 0; b < 8; ++b)
        for (uintlen_t c = 0; c < 8; ++c) {
          const mf_op_t ab = mf_def_t::join_op(mf_op_t(a), mf_op_t(b));
          const mf_op_t bc = mf_def_t::join_op(mf_op_t(b), mf_op_t(c));
          if (mf_def_t::join_op(ab, mf_op_t(c)) !=
              mf_def_t::join_op(mf_op_t(a), bc))
            ++bad;
        }
    mf_fact_("the lattice join is associative over all 512 triples", bad == 0,
             pass, fail);
  }
  {
    bool alias_id = true, fire_bot = true;
    for (uintlen_t x = 0; x < 8; ++x) {
      alias_id =
          alias_id &&
          mf_def_t::join_op(mf_op_t(x), mf_op_t::value_alias_op) == mf_op_t(x);
      if (x == uintlen_t(mf_op_t::value_alias_op))
        continue; // the alias word itself yields to the fire below
      fire_bot = fire_bot &&
                 mf_def_t::join_op(
                     mf_op_t(x), mf_op_t::impure_or_constlike_op) == mf_op_t(x);
    }
    mf_fact_("the alias word is the join identity , the fire the bottom",
             alias_id && fire_bot, pass, fail);
  }

  // the rails : pure copies retarget to the hopper through the chain .
  mf_fact_("RAIL_A rides the hopper ( alias word , target the fire )",
           r.analysis_of_def[1].is_alias() &&
               r.analysis_of_def[1].target() == 0,
           pass, fail);
  mf_fact_("RAIL_B retargets through RAIL_A to the ROOTED hopper",
           r.analysis_of_def[2].is_alias() &&
               r.analysis_of_def[2].target() == 0 && r.get_def_alias(2) == 0,
           pass, fail);

  // the gates : the dependence words , read off the one sweep .
  mf_fact_("GATE_A keeps its ADD word ( marbles pile additively )",
           r.analysis_of_def[3].op() == mf_op_t::args_only_added_op, pass,
           fail);
  mf_fact_("GATE_C keeps its SELECT word ( the carry chooses )",
           r.analysis_of_def[4].op() == mf_op_t::select_merge_op, pass, fail);
  mf_fact_("GEAR_2 stays MUL-in-GATE_A ( the arg RIDES the target )",
           r.analysis_of_def[5].op() == mf_op_t::args_mult_by_consts_op &&
               r.analysis_of_def[5].target() == 3,
           pass, fail);
  mf_fact_("GATE_B folds ADD x MULC into the LINEAR word",
           r.analysis_of_def[6].op() == mf_op_t::linear_transformation_op, pass,
           fail);
  mf_fact_("the WEIGHT stays a CONST ( unvisited constlike keeps its word )",
           r.analysis_of_def[7].is_const() &&
               r.analysis_of_def[7].target() == 7,
           pass, fail);
  mf_fact_("the SPRING keeps its POLY word over the linear run",
           r.analysis_of_def[8].op() == mf_op_t::mul_by_nonconst_op &&
               r.analysis_of_def[8].target() == 6,
           pass, fail);
  mf_fact_("CARRY over two rails keeps its SELECT word",
           r.analysis_of_def[9].op() == mf_op_t::select_merge_op, pass, fail);
  mf_fact_("TOP folds POLY x SELECT into the PURE crown",
           r.analysis_of_def[10].op() == mf_op_t::general_pure_function_op,
           pass, fail);
  mf_fact_("SPLIT is a pure alias of TOP",
           r.analysis_of_def[11].is_alias() &&
               r.analysis_of_def[11].target() == 10,
           pass, fail);
  mf_fact_("the DEAD rail answers the UNINIT barrier ( the museum 's cut )",
           r.analysis_of_def[12].is_uninitialized(), pass, fail);
  mf_fact_("the LEDGER closes around the dead rail to the PURE crown",
           r.analysis_of_def[13].op() == mf_op_t::general_pure_function_op,
           pass, fail);
  mf_fact_("the fire , the dead rail and the weight sit out the count",
           r.total_nonconst_count == 13, pass, fail);
  mf_fact_("the dom tree of the works is four rails deep",
           r.dominance_max_depth == 4, pass, fail);

  // the criterion : the sweep and the oracle flash ONE image .
  {
    const auto args = make_basic_forest<version_t{}>(mf_rows_());
    mf_fact_("the criterion : make == make_oracle on the whole machine",
             mf_draft_t::make_oracle(args, mf_seeds_()).analysis_of_def ==
                 r.analysis_of_def,
             pass, fail);
    mf_draft_t staged = mf_draft_t::make_copy_targets(args, mf_seeds_());
    const std::vector<mf_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    mf_draft_t staged2 = mf_draft_t::make_copy_targets(args, mf_seeds_());
    const uintlen_t oc = staged2.update_operation_oracle();
    uintlen_t diff = 0;
    for (uintlen_t d = 0; d < mf_parts; ++d)
      diff += uintlen_t(staged.analysis_of_def[d].op() != pre[d].op());
    mf_fact_("the counts : sweep == oracle == the re-dyed gates ( 2 )",
             sc == oc && sc == diff && sc == 2, pass, fail);
    mf_draft_t again = r;
    mf_fact_("the valves : a second pass over the lit machine moves nothing",
             !again.update_operations() && !again.update_operation_oracle(),
             pass, fail);
  }

  // the self-fuzz : LCG machines , sweep vs oracle vs the hand-cranked brute .
  {
    std::uint64_t st = 0x85a308d3243f6a88ull;
    const auto nxt = [&st]() noexcept {
      st = st * 6364136223846793005ull + 1442695040888963407ull;
      return st >> 33;
    };
    for (uintlen_t round = 0; round < 420; ++round) {
      const uintlen_t n = 3 + uintlen_t(nxt() % 13);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<mf_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? uintlen_t(nxt() % 3) : uintlen_t(0);
        for (uintlen_t a = 0; a < argc; ++a)
          rows[d].push_back(uintlen_t(nxt() % d));
        const uintlen_t pick = uintlen_t(nxt() % 3);
        const uintlen_t op = uintlen_t(nxt() % 8);
        seeds[d] = pick == 0   ? mf_def_t::make_def(0, mf_op_t(op))
                   : pick == 1 ? mf_def_t::make_def(d ? d - 1 : 0, mf_op_t(op))
                               : mf_def_t::make_def(mf_def_t::invalid_target,
                                                    mf_op_t(op));
      }
      rows[0].clear();
      seeds[0] = mf_def_t::make_impure();
      if (n > 4 && (round & 1))
        seeds[n / 2] = mf_def_t::make_impure();
      const auto args = make_basic_forest<version_t{}>(rows);
      const mf_draft_t sweep = mf_draft_t::make(args, seeds);
      const mf_draft_t oracle = mf_draft_t::make_oracle(args, seeds);
      ++fz;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fz_fail;
      mf_brute_t_ br{rows, seeds};
      br.run_();
      ++fz;
      if (sweep.analysis_of_def != br.defs)
        ++fz_fail;
      mf_draft_t staged = mf_draft_t::make_copy_targets(args, seeds);
      const std::vector<mf_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      mf_draft_t staged2 = mf_draft_t::make_copy_targets(args, seeds);
      const uintlen_t oc = staged2.update_operation_oracle();
      uintlen_t diff = 0;
      for (uintlen_t d = 0; d < n; ++d)
        diff += uintlen_t(staged.analysis_of_def[d].op() != pre[d].op());
      ++fz;
      if (sc != oc || sc != diff)
        ++fz_fail;
      ++fz;
      if (staged.analysis_of_def != sweep.analysis_of_def)
        ++fz_fail;
    }
    std::printf("marblefall: self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)fz, (unsigned long long)fz_fail);
    if (fz_fail)
      ++fail;
  }

  // the frames : 24 lines x 80 columns , twelve distinct plaques .
  {
    bool dims = true, distinct = true;
    std::array<std::string, 12> seen{};
    for (uintlen_t k = 0; k < 12; ++k) {
      std::string out;
      tui_marblefall_frame(k, out);
      if (out.size() != 24 * 81)
        dims = false;
      uintlen_t lines = 0;
      for (char c : out)
        lines += uintlen_t(c == '\n');
      if (lines != 24)
        dims = false;
      for (uintlen_t ln = 0; ln < 24 && dims; ++ln)
        if (out.substr(ln * 81, 80).size() != 80)
          dims = false;
      seen[k] = out;
      for (uintlen_t j = 0; j < k; ++j)
        if (seen[j] == out)
          distinct = false;
    }
    mf_fact_("the twelve plaques carve 24 lines of 80 columns , all distinct",
             dims && distinct, pass, fail);
  }

  std::printf("marblefall: %llu facts, %llu failed\n",
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

// the frames : the cutaway , the falling marbles , the brass counter .
inline void mf_pad_(std::string &line) noexcept {
  if (line.size() >= 80)
    line.resize(80);
  else
    line.append(80 - line.size(), ' ');
}

inline void mf_emit_(std::string &out,
                     const std::array<std::string, 24> &rows) noexcept {
  out.clear();
  for (const auto &raw : rows) {
    std::string line = raw;
    mf_pad_(line);
    out += line;
    out += '\n';
  }
}

inline const char *mf_op_name_(uintlen_t op) noexcept {
  static constexpr const char *const names[8] = {
      "CONST", "ADD", "MULC", "LIN", "ALIAS", "SELECT", "POLY", "PURE"};
  return names[op & 7];
}

inline void tui_marblefall_frame(uintlen_t idx, std::string &out) noexcept {
  if (idx > 11)
    idx = 11;
  const mf_draft_t r = mf_light_();
  const auto names = mf_names_();
  std::array<std::string, 24> rows{};

  const uintlen_t dropped = idx == 0    ? 0
                            : idx == 1  ? 2
                            : idx == 11 ? 22
                                        : 2 * idx;
  const char *act = idx == 0    ? "REST"
                    : idx < 8   ? "DROP"
                    : idx == 8  ? "GEAR"
                    : idx == 9  ? "CARRY"
                    : idx == 10 ? "TALLY"
                                : "VERDICT";
  rows[0] = "MARBLEFALL == the museum 's marble adder";
  rows[1] = "thirteen marbles plus nine , by gravity alone";
  {
    std::string a = "act: ";
    a += act;
    a += "  hopper:";
    a += mf_num_(22 - dropped);
    rows[2] = a;
  }
  rows[3] = "+---- THE MACHINE CUTAWAY ( def-use lattice words ) ----+";
  for (uintlen_t d = 0; d < mf_parts; ++d) {
    std::string ln = " ";
    ln += mf_num_(d);
    ln += d < 10 ? "  " : " ";
    ln += names[d];
    while (ln.size() < 41)
      ln += " ";
    const mf_def_t w = r.analysis_of_def[d];
    std::string word = w.is_uninitialized()
                           ? std::string("UNINIT")
                           : std::string(mf_op_name_(uintlen_t(w.op())));
    if (w.has_target() && !w.is_alias())
      word += " in d" + mf_num_(w.target());
    else if (w.is_alias() && w.has_target())
      word += " -> d" + mf_num_(w.target());
    ln += idx >= 3 || d < 4 ? "[" + word + "]" : "[........]";
    while (ln.size() < 66)
      ln += " ";
    ln += idx > uintlen_t(d) + 2 ? "lit" : "seated";
    rows[4 + d] = ln;
  }
  rows[18] = "+---- THE BRASS COUNTER ----------------------------+";
  {
    const uintlen_t a = dropped < 13 ? dropped : 13;
    const uintlen_t b = dropped > 13 ? dropped - 13 : 0;
    std::string l1 = " tray A : ";
    for (uintlen_t m = 0; m < 13; ++m)
      l1 += m < a ? 'o' : '.';
    l1 += "   tray B : ";
    for (uintlen_t m = 0; m < 9; ++m)
      l1 += m < b ? 'o' : '.';
    rows[19] = l1;
    std::string l2 = " marbles ";
    l2 += mf_num_(a);
    l2 += "            marbles ";
    l2 += mf_num_(b);
    while (l2.size() < 40)
      l2 += " ";
    l2 += " SUM : ";
    l2 += mf_num_(a + b);
    rows[20] = l2;
    rows[21] = " the counter reads " + mf_num_(a + b) +
               (idx == 11 ? " : gravity computes" : " : the crank turns");
  }
  rows[22] = " criterion : sweep == oracle == brute ( one image )";
  rows[23] = " plaque 6 of the museum of small machines -- [frame " +
             mf_num_(idx) + "/12]";
  for (auto &row : rows)
    mf_pad_(row);
  mf_emit_(out, rows);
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
run_test_graph_users_tui_wonder_comp_agent_h_usage_marblefall(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_marblefall();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_WONDER_agent_h_marblefall_FILE_
