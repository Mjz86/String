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
// usage_liegefeud.hpp -- agent C seat , tui_ssa_comp round .
// LIEGEFEUD -- the war of the lieges . the realm is 14 provinces ( defs ) ,
// d00 the impure throne . every province 's word carries its CHARTER ( the
// def_t op ) and its LIEGE ( the word target -- the idom of the def from the
// impure entries ) . THE LAW : a claim is legal only if the claimant already
// holds the province 's liege -- the dominator forest is the feudal wiring ,
// the conquest rides it strictly downwards . CONSPIRACIES : the SCC circles
// of the dependancy graph fall TOGETHER -- the joint siege claims the whole
// class at once , legal exactly when every EXTERNAL liege of the circle is
// held ( the circle wires inward , no member betrays it alone ) . THE OUTLAW
// : d04 the free city -- a const with no idom ( -1 ) , no liege , no law ,
// never claimable , yet its users row still feeds the realm . THE HERALDS :
// BFS marches over the dependants rows ( the users of the held set ) ride
// outward in rings . THE REALM FOLD : after every turn the held charters
// join with def_t::join_op -- the realm 's law class climbs to SAGE .
#ifndef MJZ_TUI_SSA_agent_c_liegefeud_FILE_
#define MJZ_TUI_SSA_agent_c_liegefeud_FILE_
#include "../../../../dom_forest.hpp"
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using liegefeud_draft_t = def_linear_analysis_result_t<version_t{}>;
using liegefeud_def_t = liegefeud_draft_t::def_t;
using liegefeud_op_t = liegefeud_def_t::op_flag_e;

// the local derivations ( the 0c26adc ruling : the idoms + the scc r
// the target selection 's own internal details , the struct answers
// depth only -- the consumers re-derive over the PUBLIC kernels , the
// same impure-only entry-set wiring update_all_copy_targets rides
// inside )
inline std::vector<uintlen_t>
liegefeud_idoms_of_(const liegefeud_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
inline auto liegefeud_scc_of_(const liegefeud_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}
// the retired dominates member 's law , the idom-climb twin
inline bool liegefeud_dominates_(const std::vector<uintlen_t> &idoms,
                                 uintlen_t dom, uintlen_t sub) noexcept {
  if (idoms.size() <= std::max(dom, sub))
    return false;
  for (uintlen_t v = sub;;) {
    if (v == dom)
      return true;
    const uintlen_t up = idoms[size_t(v)];
    if (up == v || up == uintlen_t(-1))
      return false;
    v = up;
  }
}

inline constexpr uintlen_t liegefeud_frames = 14;
inline constexpr uintlen_t liegefeud_realm_n = 14;

inline const char *liegefeud_charter_[8] = {"SEALED", "LEVY  ", "MINT  ",
                                            "TOLL  ", "HOLD  ", "CHOICE",
                                            "ARCHIV", "SAGE  "};
inline const char *liegefeud_charter_full_[8] = {
    "impure-or-constlike", "args-only-added",
    "mult-by-consts",      "linear-transformation",
    "copyhold-alias",      "select-merge",
    "polynomial",          "general-pure-function"};

inline std::vector<std::vector<uintlen_t>> liegefeud_rows_() {
  return {{},      // d00 the throne ( impure )
          {0},     // d01 the heir ( copyhold of the throne )
          {0, 1},  // d02 the first vassal ( levy )
          {2},     // d03 the mint
          {},      // d04 the free city ( const outlaw )
          {3, 4},  // d05 the toll
          {7},     // d06 conspiracy member ( levy )
          {8},     // d07 conspiracy member ( mint )
          {6, 2},  // d08 the conspiracy gate ( toll )
          {3},     // d09 the choice ward
          {9, 4},  // d10 the archive
          {10},    // d11 the deep keep
          {11, 5}, // d12 the crown vassal
          {12}};   // d13 the crown ( copyhold )
}

inline std::vector<liegefeud_def_t> liegefeud_seeds_() {
  std::vector<liegefeud_def_t> s(14);
  s[0] = liegefeud_def_t::make_impure();
  s[1] = liegefeud_def_t::make_value_alias(0);
  s[2] = liegefeud_def_t::make_args_only_added();
  s[3] = liegefeud_def_t::make_args_mult_by_consts();
  s[4] = liegefeud_def_t::make_const(7);
  s[5] = liegefeud_def_t::make_linear_transformation();
  s[6] = liegefeud_def_t::make_args_only_added();
  s[7] = liegefeud_def_t::make_args_mult_by_consts();
  s[8] = liegefeud_def_t::make_linear_transformation();
  s[9] = liegefeud_def_t::make_select_merge();
  s[10] = liegefeud_def_t::make_polynomial();
  s[11] = liegefeud_def_t::make_general_pure_function();
  s[12] = liegefeud_def_t::make_general_pure_function();
  s[13] = liegefeud_def_t::make_value_alias(12);
  return s;
}

// the INDEPENDENT combat table ( the semilattice written out plain -- the
// oracle the fuzzer rides ) : the constlike wins the const-vs-alias pair ,
// the alias joins into every class , add|mult = toll , select past the
// triviallikes = sage , the ladder max elsewhere .
inline constexpr uintlen_t liegefeud_join_table_[8][8] = {
    {0, 1, 2, 3, 0, 5, 6, 7}, //
    {1, 1, 3, 3, 1, 7, 6, 7}, //
    {2, 3, 2, 3, 2, 7, 6, 7}, //
    {3, 3, 3, 3, 3, 7, 6, 7}, //
    {0, 1, 2, 3, 4, 5, 6, 7}, //
    {5, 7, 7, 7, 5, 5, 7, 7}, //
    {6, 6, 6, 6, 6, 7, 6, 7}, //
    {7, 7, 7, 7, 7, 7, 7, 7}  //
};
inline liegefeud_op_t liegefeud_fuse_(liegefeud_op_t lhs, liegefeud_op_t rhs) {
  return liegefeud_op_t(liegefeud_join_table_[uintlen_t(lhs)][uintlen_t(rhs)]);
}

inline uintlen_t liegefeud_lcb(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return uintlen_t(z ^ (z >> 31));
}

// ---------- the independent words oracle ( the s101 discipline ported
// plain : brute CHK dominators by bitset + the naive fold/classify sweep )
inline std::vector<uintlen_t>
liegefeud_oracle_idoms_(const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<liegefeud_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : rows[size_t(d)])
      if (arg < n)
        users[size_t(arg)].push_back(d);
  std::vector<uintlen_t> entries;
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  const uint64_t all = (n == 64) ? ~uint64_t(0) : ((uint64_t(1) << n) - 1);
  std::vector<uint64_t> dom(n, all);
  std::vector<uint8_t> reached(n, 0);
  std::vector<uintlen_t> stack{entries};
  for (uintlen_t e : entries)
    reached[size_t(e)] = 1;
  while (!stack.empty()) {
    const uintlen_t v = stack.back();
    stack.pop_back();
    for (uintlen_t u : users[size_t(v)])
      if (!reached[size_t(u)]) {
        reached[size_t(u)] = 1;
        stack.push_back(u);
      }
  }
  for (uintlen_t e : entries)
    dom[size_t(e)] = uint64_t(1) << e;
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      if (!reached[size_t(d)] || seeds[size_t(d)].is_impure())
        continue;
      uint64_t acc = all;
      for (uintlen_t arg : rows[size_t(d)]) // the dependants-graph preds
        acc &= dom[size_t(arg)];
      acc |= uint64_t(1) << d;
      if (acc != dom[size_t(d)]) {
        dom[size_t(d)] = acc;
        changed = true;
      }
    }
  }
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d) {
    if (!reached[size_t(d)])
      continue; // the -1 seat : unvisited ( the outlaw )
    if (seeds[size_t(d)].is_impure()) {
      idoms[size_t(d)] = d; // the entry self-idom
      continue;
    }
    const uint64_t strict = dom[size_t(d)] & ~(uint64_t(1) << d);
    if (!strict) {
      idoms[size_t(d)] = d; // the virtual-root child maps to self
      continue;
    }
    uintlen_t best = uintlen_t(-1);
    uintlen_t best_count = 0;
    for (uintlen_t x = 0; x < n; ++x)
      if ((strict >> x) & 1) {
        const uintlen_t cnt = uintlen_t(__builtin_popcountll(dom[size_t(x)]));
        if (cnt >= best_count) {
          best_count = cnt;
          best = x;
        }
      }
    idoms[size_t(d)] = best;
  }
  return idoms;
}

inline std::vector<uintlen_t>
liegefeud_oracle_depths_(const std::vector<uintlen_t> &idoms) {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      depths[size_t(d)] = 0;
  for (uintlen_t d = 0; d < n; ++d) {
    std::vector<uintlen_t> chain{};
    uintlen_t v = d;
    for (uintlen_t guard = 0;
         guard <= n && depths[size_t(v)] == uintlen_t(-1) &&
         idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v;
         ++guard) {
      chain.push_back(v);
      v = idoms[size_t(v)];
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 0 : uintlen_t(-1);
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); ++i)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

inline liegefeud_def_t
liegefeud_oracle_fold_(const std::vector<std::vector<uintlen_t>> &rows,
                       const std::vector<liegefeud_def_t> &cur,
                       const std::vector<uintlen_t> &idoms, uintlen_t d,
                       const liegefeud_def_t old_def) {
  liegefeud_def_t next = old_def;
  if (old_def.is_impure() || old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = liegefeud_def_t::make_def(liegefeud_def_t::invalid_target,
                                     old_def.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return liegefeud_def_t::make_dependent_const();
    }
    if (was_consteval)
      return liegefeud_def_t::make_uninitialized();
    if (old_def.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && rows[size_t(d)].size() != 1)
    return liegefeud_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = uintlen_t(rows.size());
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const liegefeud_def_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto &row = rows[size_t(t)];
    if (row.size() != 1)
      return liegefeud_def_t::make_uninitialized();
    t = row.front();
  }
  return liegefeud_def_t::make_dependent_const();
}

inline liegefeud_def_t
liegefeud_oracle_classify_(const std::vector<std::vector<uintlen_t>> &rows,
                           const std::vector<liegefeud_def_t> &cur,
                           const std::vector<uintlen_t> &idoms,
                           const std::vector<uintlen_t> &depths, uintlen_t d) {
  const liegefeud_def_t next =
      liegefeud_oracle_fold_(rows, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  liegefeud_op_t joined = next.op();
  std::vector<uint8_t> seen(rows.size(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) {
    return liegefeud_oracle_fold_(rows, cur, idoms, x, cur[size_t(x)]);
  };
  for (uintlen_t arg : rows[size_t(d)]) {
    if (arg == d || arg == tgt)
      continue;
    if (folded(arg).is_unreducible())
      continue;
    wl.push_back(arg);
  }
  while (!wl.empty()) {
    const uintlen_t v = wl.back();
    wl.pop_back();
    if (seen[size_t(v)])
      continue;
    seen[size_t(v)] = 1;
    const liegefeud_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = liegefeud_def_t::join_op(joined, fv.op());
    for (uintlen_t u : rows[size_t(v)]) {
      if (seen[size_t(u)] || u == d)
        continue;
      if (folded(u).is_unreducible())
        continue;
      if (diving_min != uintlen_t(-1) && depths[size_t(u)] <= diving_min)
        continue;
      wl.push_back(u);
    }
  }
  return liegefeud_def_t::make_def(next.target(), joined);
}

inline std::vector<liegefeud_def_t>
liegefeud_oracle_words_(const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<liegefeud_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> idoms = liegefeud_oracle_idoms_(rows, seeds);
  const std::vector<uintlen_t> depths = liegefeud_oracle_depths_(idoms);
  std::vector<liegefeud_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const liegefeud_def_t w =
          liegefeud_oracle_classify_(rows, cur, idoms, depths, d);
      if (w != cur[size_t(d)]) {
        cur[size_t(d)] = w;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  return cur;
}

// ---------- the independent game-layer oracle ( plain structures built
// from the rows alone : Tarjan circles , the users inverse , the marches )
inline std::vector<uintlen_t>
liegefeud_oracle_scc_(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> index(n, uintlen_t(-1)), low(n, 0),
      label(n, uintlen_t(-1));
  std::vector<uintlen_t> tstack{};
  std::vector<uint8_t> on_stack(n, 0);
  uintlen_t counter = 0;
  uintlen_t comps = 0;
  for (uintlen_t root = 0; root < n; ++root) {
    if (index[size_t(root)] != uintlen_t(-1))
      continue;
    std::vector<std::pair<uintlen_t, uintlen_t>> st{};
    st.push_back({root, 0});
    index[size_t(root)] = low[size_t(root)] = counter++;
    tstack.push_back(root);
    on_stack[size_t(root)] = 1;
    while (!st.empty()) {
      const uintlen_t v = st.back().first;
      if (st.back().second < rows[size_t(v)].size()) {
        const uintlen_t w = rows[size_t(v)][st.back().second++];
        if (index[size_t(w)] == uintlen_t(-1)) {
          index[size_t(w)] = low[size_t(w)] = counter++;
          tstack.push_back(w);
          on_stack[size_t(w)] = 1;
          st.push_back({w, 0});
        } else if (on_stack[size_t(w)]) {
          low[size_t(v)] = low[size_t(v)] < index[size_t(w)] ? low[size_t(v)]
                                                             : index[size_t(w)];
        }
      } else {
        if (low[size_t(v)] == index[size_t(v)]) {
          for (;;) {
            const uintlen_t w = tstack.back();
            tstack.pop_back();
            on_stack[size_t(w)] = 0;
            label[size_t(w)] = comps;
            if (w == v)
              break;
          }
          ++comps;
        }
        st.pop_back();
        if (!st.empty()) {
          const uintlen_t pv = st.back().first;
          low[size_t(pv)] = low[size_t(pv)] < low[size_t(v)] ? low[size_t(pv)]
                                                             : low[size_t(v)];
        }
      }
    }
  }
  return label;
}

inline std::vector<std::vector<uintlen_t>>
liegefeud_oracle_users_(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : rows[size_t(d)])
      if (arg < n)
        users[size_t(arg)].push_back(d);
  return users;
}

template <class UsersT>
inline std::vector<uintlen_t>
liegefeud_oracle_wave_(const UsersT &users, const std::vector<uint8_t> &held) {
  const uintlen_t n = uintlen_t(users.size());
  std::vector<uintlen_t> wave(n, uintlen_t(-1));
  std::vector<uintlen_t> frontier{};
  for (uintlen_t d = 0; d < n; ++d)
    if (held.size() > size_t(d) && held[size_t(d)]) {
      wave[size_t(d)] = 0;
      frontier.push_back(d);
    }
  for (uintlen_t ring = 1; !frontier.empty(); ++ring) {
    std::vector<uintlen_t> next_frontier{};
    for (uintlen_t v : frontier)
      for (uintlen_t u : users[size_t(v)])
        if (wave[size_t(u)] == uintlen_t(-1)) {
          wave[size_t(u)] = ring;
          next_frontier.push_back(u);
        }
    frontier.swap(next_frontier);
  }
  return wave;
}

// ---------- the conquest engine ( rides idoms + scc classes + words ,
// the kernel 's own fields or the oracle 's own structures alike ) ----------
struct liegefeud_event_t {
  uintlen_t kind{}; // 0 the single claim , 1 the joint siege
  uintlen_t count{};
  std::vector<uintlen_t> members{};
  uintlen_t lead{};
};

struct liegefeud_play_t {
  std::vector<liegefeud_event_t> events{};
  std::vector<uintlen_t> fold{}; // the realm join after each turn
  uintlen_t held_final{};
};

template <class IdomsT, class LabelsT, class WordsT>
inline liegefeud_play_t liegefeud_play_(const IdomsT &idoms,
                                        const LabelsT &raw_labels,
                                        const WordsT &words, uint64_t seed) {
  const uintlen_t n = uintlen_t(words.size());
  std::vector<uintlen_t> labels(n, uintlen_t(-1));
  { // canonical labels : the min member of each class
    std::vector<uintlen_t> mn(n, uintlen_t(-1));
    for (uintlen_t d = 0; d < n; ++d) {
      const uintlen_t lab = raw_labels[size_t(d)];
      if (mn[size_t(lab)] == uintlen_t(-1) || d < mn[size_t(lab)])
        mn[size_t(lab)] = d;
    }
    for (uintlen_t d = 0; d < n; ++d)
      labels[size_t(d)] = mn[size_t(raw_labels[size_t(d)])];
  }
  std::vector<uint8_t> held(n, 0);
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      held[size_t(d)] = 1; // the roots ( the thrones ) open held
  uint64_t state = seed;
  liegefeud_play_t play{};
  for (uintlen_t guard = 0; guard <= n + 2; ++guard) {
    std::vector<liegefeud_event_t> opts{};
    for (uintlen_t lead = 0; lead < n; ++lead) {
      if (labels[size_t(lead)] != lead)
        continue; // only class representatives
      std::vector<uintlen_t> unheld{};
      for (uintlen_t d = 0; d < n; ++d)
        if (labels[size_t(d)] == lead && !held[size_t(d)])
          unheld.push_back(d);
      if (unheld.empty())
        continue;
      bool legal = true;
      for (uintlen_t m : unheld) {
        const uintlen_t idm = idoms[size_t(m)];
        if (idm == uintlen_t(-1)) { // the outlaw : no liege , no law
          legal = false;
          break;
        }
        if (idm == m)
          continue; // the root itself
        if (labels[size_t(idm)] == lead)
          continue; // the circle closes inward
        if (held[size_t(idm)])
          continue; // the liege is held
        legal = false;
        break;
      }
      if (!legal)
        continue;
      liegefeud_event_t ev{};
      ev.kind = (labels[size_t(lead)] == lead && unheld.size() > 1) ? 1 : 0;
      ev.count = uintlen_t(unheld.size());
      ev.members = unheld;
      ev.lead = unheld.front();
      opts.push_back(ev);
    }
    if (opts.empty())
      break;
    const uintlen_t pick = liegefeud_lcb(state) % opts.size();
    const liegefeud_event_t ev = opts[size_t(pick)];
    for (uintlen_t m : ev.members)
      held[size_t(m)] = 1;
    play.events.push_back(ev);
    uintlen_t fj = 0;
    uintlen_t started = 0;
    for (uintlen_t d = 0; d < n; ++d)
      if (held[size_t(d)]) {
        const uintlen_t o = uintlen_t(words[size_t(d)].op());
        fj = started ? uintlen_t(liegefeud_fuse_(liegefeud_op_t(fj),
                                                 liegefeud_op_t(o)))
                     : o;
        started = 1;
      }
    play.fold.push_back(fj);
  }
  play.held_final = 0;
  for (uintlen_t d = 0; d < n; ++d)
    play.held_final += held[size_t(d)];
  return play;
}

template <class D>
inline std::vector<uintlen_t>
liegefeud_wave_(const D &res, const std::vector<uint8_t> &held) {
  const uintlen_t n = res.imidiate_dependants_of_def.node_count();
  std::vector<uintlen_t> wave(n, uintlen_t(-1));
  std::vector<uintlen_t> frontier{};
  for (uintlen_t d = 0; d < n; ++d)
    if (held.size() > size_t(d) && held[size_t(d)]) {
      wave[size_t(d)] = 0;
      frontier.push_back(d);
    }
  for (uintlen_t ring = 1; !frontier.empty(); ++ring) {
    std::vector<uintlen_t> next_frontier{};
    for (uintlen_t v : frontier)
      for (uintlen_t u : res.imidiate_dependants_of_def.get_row_of(v))
        if (wave[size_t(u)] == uintlen_t(-1)) {
          wave[size_t(u)] = ring;
          next_frontier.push_back(u);
        }
    frontier.swap(next_frontier);
  }
  return wave;
}

inline int liegefeud_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("liegefeud: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline liegefeud_draft_t liegefeud_arena_() {
  return liegefeud_draft_t::make(
      make_basic_forest<version_t{}>(liegefeud_rows_()), liegefeud_seeds_());
}

inline uintlen_t liegefeud_updated_words_() noexcept {
  liegefeud_draft_t c = liegefeud_draft_t::make_copy_targets(
      make_basic_forest<version_t{}>(liegefeud_rows_()), liegefeud_seeds_());
  return c.update_operations();
}

inline void tui_liegefeud_frame(uintlen_t frame, std::string &out);

inline int run_liegefeud() {
  int total = 0;
  int failed = 0;
  const std::vector<std::vector<uintlen_t>> rows = liegefeud_rows_();
  const std::vector<liegefeud_def_t> seeds = liegefeud_seeds_();
  liegefeud_draft_t result = liegefeud_arena_();
  const std::vector<uintlen_t> idoms = liegefeud_idoms_of_(result);
  const std::vector<uintlen_t> depths(result.dominance_depth().begin(),
                                      result.dominance_depth().end());
  const auto kscc = liegefeud_scc_of_(result);
  const std::vector<uintlen_t> labels(kscc.scc_indices_of_node.begin(),
                                      kscc.scc_indices_of_node.end());
  const liegefeud_play_t play =
      liegefeud_play_(idoms, labels, result.analysis_of_def, 0xD1CEB00C5EEDULL);
  const std::vector<uintlen_t> wave0 =
      liegefeud_wave_(result, {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});

  // -- the pinned realm words ( read off this very pipeline ) -----------
  liegefeud_fact(result.analysis_of_def[0].op() == 0 &&
                     result.analysis_of_def[0].target() == 0 && idoms[0] == 0,
                 "d00 the throne is impure , its own liege ( the root )", total,
                 failed);
  liegefeud_fact(result.analysis_of_def[1].op() == 4 &&
                     result.analysis_of_def[1].target() == 0,
                 "d01 the heir is the copyhold ON the throne", total, failed);
  liegefeud_fact(result.analysis_of_def[2].op() == 1 &&
                     result.analysis_of_def[2].target() == 0,
                 "d02 the first vassal is a LEVY under the throne", total,
                 failed);
  liegefeud_fact(result.analysis_of_def[3].op() == 2 &&
                     result.analysis_of_def[3].target() == 2,
                 "d03 the mint kneels to the first vassal", total, failed);
  liegefeud_fact(result.analysis_of_def[4].is_const() &&
                     result.analysis_of_def[4].op() == 0 &&
                     result.analysis_of_def[4].target() == 7 &&
                     idoms[4] == uintlen_t(-1),
                 "d04 the free city : const-sealed , idom -1 , OUTSIDE the "
                 "law",
                 total, failed);
  liegefeud_fact(result.analysis_of_def[5].op() == 3 &&
                     result.analysis_of_def[5].target() == 3,
                 "d05 the toll is a TOLL under the mint", total, failed);
  liegefeud_fact(labels[6] == labels[7] && labels[7] == labels[8],
                 "the circle { d06 d07 d08 } is ONE scc class ( the "
                 "conspiracy )",
                 total, failed);
  liegefeud_fact(idoms[8] == 2 && idoms[7] == 8 && idoms[6] == 7,
                 "the circle wires INWARD : the gate 's liege is d02 ( "
                 "external ) , d07 's is d08 , d06 's is d07",
                 total, failed);
  liegefeud_fact(result.analysis_of_def[8].op() == 3 &&
                     result.analysis_of_def[8].target() == 2 &&
                     result.analysis_of_def[6].op() == 1 &&
                     result.analysis_of_def[6].target() == 7 &&
                     result.analysis_of_def[7].op() == 2 &&
                     result.analysis_of_def[7].target() == 8,
                 "the gate is a TOLL under d02 , the inner circle KEEPS its "
                 "charters ( LEVY d06 , MINT d07 )",
                 total, failed);
  liegefeud_fact(result.analysis_of_def[9].op() == 5 &&
                     result.analysis_of_def[9].target() == 3,
                 "d09 the choice ward : a live CHOICE word ( select survives "
                 "under the mint )",
                 total, failed);
  liegefeud_fact(result.analysis_of_def[10].op() == 6 &&
                     result.analysis_of_def[10].target() == 9 &&
                     result.analysis_of_def[11].op() == 7 &&
                     result.analysis_of_def[11].target() == 10 &&
                     result.analysis_of_def[12].op() == 7 &&
                     result.analysis_of_def[12].target() == 3,
                 "the archive ARCHIV under d09 , the keep SAGE under d10 , "
                 "the crown vassal SAGE kneels to the MINT d03",
                 total, failed);
  liegefeud_fact(result.analysis_of_def[13].op() == 4 &&
                     result.analysis_of_def[13].target() == 12,
                 "d13 the crown is the copyhold of the crown vassal ( the "
                 "copy-chain compression )",
                 total, failed);

  // -- the forest + the marches ( the kernel 's own structures ) --------
  {
    // the retired dominance_forest member 's law , the derived forest :
    // make_dominator_forest_given_dominators over the local idoms ( the
    // 0c26adc ruling -- the public kernel twin )
    const auto dforest =
        make_dominator_forest_given_dominators<version_t{}>(idoms);
    bool forest_ok = true;
    forest_ok = forest_ok && dforest.get_row_of(0).size() == 2;
    forest_ok = forest_ok && dforest.get_row_of(0)[0] == 1 &&
                dforest.get_row_of(0)[1] == 2;
    forest_ok = forest_ok && dforest.get_row_of(2).size() == 2 &&
                dforest.get_row_of(2)[0] == 3 && dforest.get_row_of(2)[1] == 8;
    forest_ok = forest_ok && dforest.get_row_of(3).size() == 3;
    forest_ok = forest_ok && dforest.get_row_of(8)[0] == 7 &&
                dforest.get_row_of(7)[0] == 6 &&
                dforest.get_row_of(12)[0] == 13;
    liegefeud_fact(forest_ok,
                   "the forest rows : the throne holds the heir + vassal , "
                   "d02 holds the mint + the GATE , d08->d07->d06 , d12->d13",
                   total, failed);
    bool dom_ok = liegefeud_dominates_(idoms, 2, 8) &&
                  liegefeud_dominates_(idoms, 0, 13) &&
                  liegefeud_dominates_(idoms, 2, 6) &&
                  liegefeud_dominates_(idoms, 2, 7) &&
                  !liegefeud_dominates_(idoms, 3, 2);
    liegefeud_fact(dom_ok,
                   "dominates ( ) : d02 rules the whole conspiracy , the "
                   "mint does not rule d02",
                   total, failed);
    bool users_ok = true;
    {
      const auto row3 = result.imidiate_dependants_of_def.get_row_of(3);
      const auto row4 = result.imidiate_dependants_of_def.get_row_of(4);
      users_ok = users_ok && row3.size() == 2 && row3[0] == 5 && row3[1] == 9;
      users_ok = users_ok && row4.size() == 2 && row4[0] == 5 && row4[1] == 10;
    }
    liegefeud_fact(users_ok,
                   "the mint feeds the toll + the ward ; the FREE CITY feeds "
                   "the toll + the archive yet is fed by no one",
                   total, failed);
    liegefeud_fact(result.total_nonconst_count == 13,
                   "every province but the free city is live ( nonconst 13 )",
                   total, failed);
    liegefeud_fact(liegefeud_updated_words_() == 0,
                   "the realm was already at peace : the fixpoint sweep "
                   "needed 0 word updates",
                   total, failed);
  }

  // -- the heralds ( the BFS march from the throne ) --------------------
  {
    uintlen_t reached = 0;
    uintlen_t max_ring = 0;
    for (uintlen_t d = 0; d < 14; ++d) {
      reached += uintlen_t(wave0[size_t(d)] != uintlen_t(-1));
      if (wave0[size_t(d)] != uintlen_t(-1) && wave0[size_t(d)] > max_ring)
        max_ring = wave0[size_t(d)];
    }
    liegefeud_fact(reached == 13 && max_ring == 5 &&
                       wave0[4] == uintlen_t(-1) && wave0[0] == 0,
                   "the heralds ride 5 rings from the throne and reach "
                   "exactly the 13 lawed provinces -- the free city is never "
                   "reached",
                   total, failed);
  }

  // -- the mirror act ( the kept faces one image criterion ) -----------
  {
    const auto args = make_basic_forest<version_t{}>(rows);
    bool same = true;
    same =
        same && liegefeud_draft_t::make_oracle(args, seeds).analysis_of_def ==
                    result.analysis_of_def;
    same = same && liegefeud_draft_t::make(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    liegefeud_fact(same,
                   "make ( ) and make_oracle flash ONE image on the "
                   "CYCLIC arena ( the identical-words criterion )",
                   total, failed);
  }

  // -- the conquest script ( the LCG scenario seat , pinned ) -----------
  {
    std::printf("liegefeud: the claim script :");
    for (const liegefeud_event_t &ev : play.events)
      std::printf(" %u/%u", unsigned(ev.lead), unsigned(ev.count));
    std::printf("\nliegefeud: the fold ladder :");
    for (uintlen_t f : play.fold)
      std::printf(" %u", unsigned(f));
    std::printf("\n");
    const uintlen_t want_script[10] = {1, 1, 1, 1, 1, 1, 1, 3, 1, 1};
    const uintlen_t want_lead[10] = {1, 2, 3, 12, 9, 5, 13, 6, 10, 11};
    const uintlen_t want_fold[10] = {0, 1, 3, 7, 7, 7, 7, 7, 7, 7};
    bool script_ok = play.events.size() == 10;
    bool leads_ok = true;
    bool fold_ok = play.fold.size() == 10;
    for (size_t i = 0; i < play.events.size(); ++i) {
      script_ok = script_ok && play.events[i].count == want_script[i] &&
                  play.events[i].lead == want_lead[i];
      leads_ok = leads_ok && play.events[i].lead == want_lead[i];
      fold_ok = fold_ok && play.fold[i] == want_fold[i];
    }
    liegefeud_fact(script_ok,
                   "the claim script is pinned : d01 d02 d03 d12 d09 d05 "
                   "d13 then THE SIEGE ( d06 + d07 + d08 ) then d10 d11",
                   total, failed);
    liegefeud_fact(leads_ok && play.held_final == 13,
                   "the realm unifies : 13 provinces held ( throne + 12 ), "
                   "the free city never falls",
                   total, failed);
    liegefeud_fact(fold_ok && !play.fold.empty() && play.fold.back() == 7,
                   "the realm fold ladder climbs 0 -> 1 -> 3 -> 7 and rests "
                   "SAGE ( the join of every held charter )",
                   total, failed);
    bool siege_once = false;
    for (const liegefeud_event_t &ev : play.events)
      siege_once = siege_once || ev.kind == 1;
    liegefeud_fact(siege_once && play.events[7].kind == 1 &&
                       play.events[7].members.size() == 3 &&
                       play.events[7].members[0] == 6 &&
                       play.events[7].members[1] == 7 &&
                       play.events[7].members[2] == 8,
                   "the joint siege is the 8th turn and claims exactly the "
                   "circle { d06 d07 d08 } at once",
                   total, failed);
  }

  // -- the frame audit ( 24 x 80 exactly , ASCII only ) -----------------
  {
    uintlen_t frame_bad = 0;
    std::string buf{};
    for (uintlen_t f = 0; f < liegefeud_frames; ++f) {
      tui_liegefeud_frame(f, buf);
      uintlen_t lines = 0;
      uintlen_t at = 0;
      bool shape_ok = true;
      for (uintlen_t i = 0; i < buf.size(); ++i) {
        if (buf[size_t(i)] == '\n') {
          shape_ok = shape_ok && (i - at == 80);
          ++lines;
          at = i + 1;
        } else {
          const unsigned char ch = (unsigned char)buf[size_t(i)];
          shape_ok = shape_ok && (ch >= 0x20 && ch <= 0x7e);
        }
      }
      frame_bad += uintlen_t(!(shape_ok && lines == 24 && at == buf.size()));
    }
    liegefeud_fact(frame_bad == 0,
                   "all 14 frames render 24 lines x 80 ASCII columns ( the "
                   "frame contract )",
                   total, failed);
  }

  // -- the self-fuzz ( the LCG differential vs the plain oracles ) ------
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x853c49e6748fea9bULL;
    for (uintlen_t draw = 0; draw < 240; ++draw) {
      const uintlen_t n = 3 + liegefeud_lcb(state) % 13;
      const bool acyclic = (liegefeud_lcb(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : liegefeud_lcb(state) % 5;
        for (uintlen_t a = 0; a < argc; ++a)
          frows[size_t(d)].push_back(acyclic ? liegefeud_lcb(state) % d
                                             : liegefeud_lcb(state) % n);
      }
      std::vector<liegefeud_def_t> fseeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (frows[size_t(d)].empty()) {
          switch (liegefeud_lcb(state) % 4) {
          case 0:
            fseeds[size_t(d)] =
                liegefeud_def_t::make_const(1 + liegefeud_lcb(state) % 8);
            break;
          case 1:
            fseeds[size_t(d)] = liegefeud_def_t::make_impure();
            break;
          case 2:
            fseeds[size_t(d)] = liegefeud_def_t::make_uninitialized();
            break;
          default:
            fseeds[size_t(d)] = liegefeud_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (liegefeud_lcb(state) % 8) {
        case 0:
        case 7:
          fseeds[size_t(d)] =
              frows[size_t(d)].size() == 1
                  ? liegefeud_def_t::make_value_alias(frows[size_t(d)][0])
                  : liegefeud_def_t::make_args_only_added();
          break;
        case 1:
          fseeds[size_t(d)] = liegefeud_def_t::make_select_merge(
              acyclic ? liegefeud_lcb(state) % (d + 1)
                      : liegefeud_lcb(state) % n);
          break;
        case 2:
          fseeds[size_t(d)] = liegefeud_def_t::make_args_only_added();
          break;
        case 3:
          fseeds[size_t(d)] = liegefeud_def_t::make_args_mult_by_consts();
          break;
        case 4:
          fseeds[size_t(d)] = liegefeud_def_t::make_linear_transformation();
          break;
        case 5:
          fseeds[size_t(d)] = liegefeud_def_t::make_polynomial();
          break;
        default:
          fseeds[size_t(d)] = liegefeud_def_t::make_general_pure_function();
          break;
        }
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      liegefeud_draft_t fr = liegefeud_draft_t::make(fargs, fseeds);
      const std::vector<liegefeud_def_t> owords =
          liegefeud_oracle_words_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails +=
            uintlen_t(!(fr.analysis_of_def[size_t(d)] == owords[size_t(d)]));
        ++checks;
      }
      const std::vector<uintlen_t> oidoms =
          liegefeud_oracle_idoms_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails +=
            uintlen_t(liegefeud_idoms_of_(fr)[size_t(d)] != oidoms[size_t(d)]);
        ++checks;
      }
      // the circles : my own Tarjan vs the kernel 's scc classes ( the
      // local derivation -- the 0c26adc ruling )
      const std::vector<uintlen_t> otarjan = liegefeud_oracle_scc_(frows);
      {
        const auto fscc = liegefeud_scc_of_(fr);
        const std::vector<uintlen_t> klabels(fscc.scc_indices_of_node.begin(),
                                             fscc.scc_indices_of_node.end());
        // canonicalize both partitions , then compare
        std::vector<uintlen_t> kcanon(size_t(n), uintlen_t(-1));
        std::vector<uintlen_t> tcanon(size_t(n), uintlen_t(-1));
        std::vector<uintlen_t> kmn(size_t(n), uintlen_t(-1));
        std::vector<uintlen_t> tmn(size_t(n), uintlen_t(-1));
        for (uintlen_t d = 0; d < n; ++d) {
          const uintlen_t kl = klabels[size_t(d)];
          if (kmn[size_t(kl)] == uintlen_t(-1) || d < kmn[size_t(kl)])
            kmn[size_t(kl)] = d;
          const uintlen_t tl = otarjan[size_t(d)];
          if (tmn[size_t(tl)] == uintlen_t(-1) || d < tmn[size_t(tl)])
            tmn[size_t(tl)] = d;
        }
        for (uintlen_t d = 0; d < n; ++d) {
          kcanon[size_t(d)] = kmn[size_t(klabels[size_t(d)])];
          tcanon[size_t(d)] = tmn[size_t(otarjan[size_t(d)])];
        }
        for (uintlen_t d = 0; d < n; ++d) {
          fails += uintlen_t(kcanon[size_t(d)] != tcanon[size_t(d)]);
          ++checks;
        }
      }
      // the marches : my users inverse + BFS vs the kernel 's dependants
      const std::vector<std::vector<uintlen_t>> ousers =
          liegefeud_oracle_users_(frows);
      {
        bool rows_ok = true;
        for (uintlen_t d = 0; d < n; ++d) {
          std::vector<uintlen_t> krow(
              fr.imidiate_dependants_of_def.get_row_of(d).begin(),
              fr.imidiate_dependants_of_def.get_row_of(d).end());
          std::vector<uintlen_t> orow = ousers[size_t(d)];
          std::sort(krow.begin(), krow.end());
          std::sort(orow.begin(), orow.end());
          rows_ok = rows_ok && krow == orow;
          ++checks;
        }
        fails += uintlen_t(!rows_ok);
      }
      std::vector<uint8_t> fheld(size_t(n), 0);
      for (uintlen_t d = 0; d < n; ++d)
        fheld[size_t(d)] = uint8_t(liegefeud_lcb(state) & 1);
      {
        const std::vector<uintlen_t> kwave = liegefeud_wave_(fr, fheld);
        const std::vector<uintlen_t> owave =
            liegefeud_oracle_wave_(ousers, fheld);
        for (uintlen_t d = 0; d < n; ++d) {
          fails += uintlen_t(kwave[size_t(d)] != owave[size_t(d)]);
          ++checks;
        }
      }
      // the conquest differential : the whole play on the kernel 's own
      // structures vs the play on MY independent structures .
      {
        const std::vector<uintlen_t> kidoms = liegefeud_idoms_of_(fr);
        const auto fscc = liegefeud_scc_of_(fr);
        const std::vector<uintlen_t> klabels(fscc.scc_indices_of_node.begin(),
                                             fscc.scc_indices_of_node.end());
        const liegefeud_play_t kplay = liegefeud_play_(
            kidoms, klabels, fr.analysis_of_def, 0xD1CEB00C5EEDULL ^ draw);
        const liegefeud_play_t oplay =
            liegefeud_play_(oidoms, otarjan, owords, 0xD1CEB00C5EEDULL ^ draw);
        bool same = kplay.events.size() == oplay.events.size() &&
                    kplay.held_final == oplay.held_final &&
                    kplay.fold == oplay.fold;
        for (size_t i = 0; i < kplay.events.size() && i < oplay.events.size();
             ++i)
          same = same && kplay.events[i].members == oplay.events[i].members &&
                 kplay.events[i].kind == oplay.events[i].kind;
        fails += uintlen_t(!same);
        ++checks;
      }
      fails += uintlen_t(
          liegefeud_draft_t::make_oracle(fargs, fseeds).analysis_of_def !=
          fr.analysis_of_def);
      ++checks;
      fails +=
          uintlen_t(liegefeud_draft_t::make(fargs, fseeds).analysis_of_def !=
                    fr.analysis_of_def);
      ++checks;
      // two random combat draws vs the kernel 's own join_op
      for (uintlen_t k = 0; k < 2; ++k) {
        const uintlen_t a = liegefeud_lcb(state) % 8;
        const uintlen_t b = liegefeud_lcb(state) % 8;
        fails += uintlen_t(
            liegefeud_fuse_(liegefeud_op_t(a), liegefeud_op_t(b)) !=
            liegefeud_def_t::join_op(liegefeud_op_t(a), liegefeud_op_t(b)));
        ++checks;
      }
    }
    std::printf("liegefeud: self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    liegefeud_fact(fails == 0,
                   "the differential oracle ( words + idoms + circles + "
                   "marches + the whole conquest ) never diverges",
                   total, failed);
  }

  std::printf("liegefeud: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void liegefeud_pad_(const std::string &line, std::string &out) {
  std::string l = line;
  if (l.size() >= 80)
    l.resize(80);
  else
    l.append(80 - l.size(), ' ');
  out += l;
  out += '\n';
}

inline std::string liegefeud_num_(uintlen_t v) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%u", unsigned(v));
  return std::string(buf);
}

inline std::string liegefeud_id_(uintlen_t v) {
  if (v == uintlen_t(-1))
    return std::string("NONE");
  char buf[24];
  std::snprintf(buf, sizeof(buf), "d%02u", unsigned(v));
  return std::string(buf);
}

inline void tui_liegefeud_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % liegefeud_frames;
  liegefeud_draft_t result = liegefeud_arena_();
  const std::vector<uintlen_t> idoms = liegefeud_idoms_of_(result);
  const auto kscc = liegefeud_scc_of_(result);
  const std::vector<uintlen_t> labels(kscc.scc_indices_of_node.begin(),
                                      kscc.scc_indices_of_node.end());
  const liegefeud_play_t play =
      liegefeud_play_(idoms, labels, result.analysis_of_def, 0xD1CEB00C5EEDULL);
  std::array<std::string, 24> left{};
  std::array<std::string, 24> right{};

  // the held set reconstruction up to turn t
  const auto held_after = [&](uintlen_t t) {
    std::vector<uint8_t> held(14, 0);
    held[0] = 1;
    for (uintlen_t i = 0; i < t && i < play.events.size(); ++i)
      for (uintlen_t m : play.events[size_t(i)].members)
        held[size_t(m)] = 1;
    return held;
  };

  if (frame == 0) {
    left[0] = " LIEGEFEUD -- the war of the lieges";
    left[1] = " the realm : 14 provinces , d00 the throne";
    left[2] = " ( the impure entry , the source ) .";
    left[3] = " every province 's word carries its";
    left[4] = " CHARTER ( the op ) and its LIEGE ( the";
    left[5] = " target -- the idom from the entries ) .";
    left[6] = " THE LAW : a claim is legal only if the";
    left[7] = " claimant already holds the province 's";
    left[8] = " liege -- the dominator forest is the";
    left[9] = " feudal wiring , the conquest rides it";
    left[10] = " strictly downwards .";
    left[11] = " CONSPIRACIES : the SCC circles of the";
    left[12] = " dependancy graph fall TOGETHER -- the";
    left[13] = " joint siege claims the whole class ,";
    left[14] = " legal exactly when every EXTERNAL";
    left[15] = " liege of the circle is held .";
    left[16] = " THE OUTLAW : d04 the free city ,";
    left[17] = " const-sealed , idom -1 : no liege , no";
    left[18] = " law , never claimable .";
    left[19] = " THE HERALDS : BFS marches over the";
    left[20] = " dependants rows ride outward from the";
    left[21] = " held provinces in rings .";
    left[23] = " == the realm stands ==";

    right[0] = " THE CHARTERS ( the op catalog ) :";
    right[1] = "  0 SEALED  impure/constlike";
    right[2] = "  1 LEVY    args-only-added";
    right[3] = "  2 MINT    mult-by-consts";
    right[4] = "  3 TOLL    linear-transform";
    right[5] = "  4 HOLD    copyhold-alias";
    right[6] = "  5 CHOICE  select-merge";
    right[7] = "  6 ARCHIV  polynomial";
    right[8] = "  7 SAGE    general-pure-fn";
    right[10] = " THE REALM FOLD : after every turn";
    right[11] = " the held charters join ( join_op )";
    right[12] = " -- the realm 's law class climbs .";
    right[14] = " the ending : the fold reads SAGE ,";
    right[15] = " the realm is one , the free city";
    right[16] = " keeps its charter .";
    right[18] = " press : frames 1-10 the ten turns ,";
    right[19] = " 11 the conspiracy dossier , 12 the";
    right[20] = " realm map , 13 the ledger .";
    right[23] = " == long live the realm ==";
  }

  if (frame >= 1 && frame <= 10) {
    const uintlen_t t = frame - 1;
    const bool has = t < play.events.size();
    const liegefeud_event_t ev =
        has ? play.events[size_t(t)] : liegefeud_event_t{};
    const std::vector<uint8_t> held = held_after(t);
    uintlen_t held_count = 0;
    for (uintlen_t d = 0; d < 14; ++d)
      held_count += held[size_t(d)];
    left[0] = " LIEGEFEUD -- the conquest turn " + liegefeud_num_(t + 1);
    left[1] = " the realm census ( [HELD] / [CLAIM] ) :";
    for (uintlen_t d = 0; d < 14; ++d) {
      const liegefeud_def_t &w = result.analysis_of_def[size_t(d)];
      std::string ln = " ";
      ln += liegefeud_id_(d);
      ln += " ";
      ln += liegefeud_charter_[w.op()];
      ln += " L=";
      ln += d == 0 ? std::string("self") : liegefeud_id_(idoms[size_t(d)]);
      ln += " ";
      bool claimed = false;
      for (uintlen_t m : ev.members)
        claimed = claimed || m == d;
      if (claimed)
        ln += "[CLAIM]";
      else
        ln += held[size_t(d)] ? "[HELD]" : "[----]";
      if (d == 4)
        ln += " OUTLAW";
      if (d == 0)
        ln += " THRONE";
      if (d == 13)
        ln += " CROWN";
      left[2 + d] = ln;
    }
    left[16] = " held " + liegefeud_num_(held_count) + "/14 , realm fold : " +
               std::string(liegefeud_charter_[has ? play.fold[size_t(t)] : 0]);
    left[17] = " the law rides the dominator forest :";
    left[18] = " every claim needs its liege held ,";
    left[19] = " the circle needs its external gate .";
    left[20] = " the LCG draws the claim script ,";
    left[21] = " deterministic , pinned in the facts .";
    left[23] = " == the banners rise ==";

    right[0] = " TURN " + liegefeud_num_(t + 1) + "/10";
    right[1] = " held      : " + liegefeud_num_(held_count) + "/14";
    right[2] = " realm fold: " +
               std::string(liegefeud_charter_[has ? play.fold[size_t(t)] : 0]);
    if (has && ev.kind == 1) {
      right[4] = " THE JOINT SIEGE :";
      right[5] = "  the circle falls together :";
      right[6] = "  d06 + d07 + d08";
      right[7] = "  ( one scc class , claimed";
      right[8] = "    as ONE turn ) .";
      right[10] = " no member may be claimed";
      right[11] = " alone -- the inner lieges";
      right[12] = " are inside the circle .";
    } else if (has) {
      right[4] = " the claim :";
      right[5] =
          "  " + liegefeud_id_(ev.lead) + " " +
          std::string(
              liegefeud_charter_[result.analysis_of_def[size_t(ev.lead)].op()]);
      right[7] = " its liege held : the law";
      right[8] = " answers LEGAL .";
    }
    right[14] = " the herald rings ( BFS :";
    {
      const std::vector<uintlen_t> wave = liegefeud_wave_(result, held);
      std::string r1 = "  r1:";
      std::string r2 = "  r2:";
      uintlen_t c1 = 0;
      uintlen_t c2 = 0;
      for (uintlen_t d = 0; d < 14; ++d)
        if (!held[size_t(d)]) {
          if (wave[size_t(d)] == 1 && c1 < 4) {
            r1 += " " + liegefeud_id_(d);
            ++c1;
          }
          if (wave[size_t(d)] == 2 && c2 < 3) {
            r2 += " " + liegefeud_id_(d);
            ++c2;
          }
        }
      right[15] = r1;
      right[16] = r2;
    }
    right[17] = " the free city : no ring ) .";
    right[19] = " the fold after this turn is";
    right[20] = " the join of every held charter";
    right[21] = " -- join_op alone , no other math .";
    right[23] = " == the realm grows ==";
  } else if (frame == 11) {
    left[0] = " LIEGEFEUD -- the conspiracy dossier";
    left[1] = " THE CONSPIRACY : the dependancy graph";
    left[2] = " 's SCC circle { d06 d07 d08 } .";
    left[4] = " the wiring ( the idoms ) :";
    left[5] = "  d08 's liege is d02 -- the EXTERNAL";
    left[6] = "  gate : every road into the circle";
    left[7] = "  rides the first vassal d02 first .";
    left[8] = "  d07 's liege is d08 -- inside .";
    left[9] = "  d06 's liege is d07 -- inside .";
    left[10] = " THE CIRCLE WIRES INWARD .";
    left[12] = " THE JOINT SIEGE LAW :";
    left[13] = "  legal exactly when d02 is held ;";
    left[14] = "  no member may be claimed alone";
    left[15] = "  ( the inner lieges are unheld ) ,";
    left[16] = "  the siege claims all three at once .";
    left[18] = " the words keep the inner charters :";
    left[19] = "  d06 LEVY ( liege d07 ) ,";
    left[20] = "  d07 MINT ( liege d08 ) ,";
    left[21] = "  d08 TOLL ( liege d02 ) .";
    left[23] = " == the circle closes ==";

    right[0] = " THE KERNEL CENSUS :";
    right[1] = " 12 scc rows over 14 provinces :";
    right[2] = "  eleven singletons + the circle .";
    right[3] = "  scc_indices_of_node [6]==[7]==[8]";
    right[5] = " the sweep visits the classes";
    right[6] = " in the scc row order ; the";
    right[7] = " circle is ONE row , the siege";
    right[8] = " rides the row whole .";
    right[10] = " why the inner charters keep :";
    right[11] = " the gate 's word TOLL joins its";
    right[12] = " own cone below d02 -- the inner";
    right[13] = " members sit ABOVE their own";
    right[14] = " floors , nothing joins up .";
    right[16] = " dominates ( d02 , any member ) :";
    right[17] = "  true -- the whole circle lies";
    right[18] = "  inside d02 's interval .";
    right[20] = " the scc rows are differential 'd";
    right[21] = " against my own Tarjan oracle";
    right[22] = " every fuzz draw .";
    right[23] = " == the dossier holds ==";
  } else if (frame == 12) {
    left[0] = " LIEGEFEUD -- the realm map";
    left[1] = " THE DOMINATOR FOREST ( the law ) :";
    left[2] = "  d00 THRONE  -- d01 the heir , d02";
    left[3] = "  d02 VASSAL -- d03 the mint , d08";
    left[4] = "  d03 MINT    -- d05 , d09 , d12";
    left[5] = "  d08 GATE    -- d07";
    left[6] = "  d07 MINT    -- d06";
    left[7] = "  d09 CHOICE  -- d10";
    left[8] = "  d10 ARCHIV  -- d11";
    left[9] = "  d12 VASSAL -- d13 the crown";
    left[10] = "  d04 FREE CITY -- no row ( outlaw )";
    left[12] = " the depths : d00=1 d01/d02=2 d03=3";
    left[13] = " d05/d09/d12=4 d08=3 d07=4 d06=5";
    left[14] = " d10=5 d11=6 d13=5 , d04=0 ( the";
    left[15] = " virtual root 's own seat ) .";
    left[17] = " the crown line : d13 copyholds d12";
    left[18] = " whose liege is the MINT d03 -- both";
    left[19] = " roads to the crown ride the mint .";
    left[21] = " the map IS the kernel 's forest +";
    left[22] = " depths , nothing more .";
    left[23] = " == the law is written ==";

    right[0] = " THE WORDS OF THE REALM :";
    right[1] = "  d00 SEALED ( the throne )";
    right[2] = "  d01 HOLD   ( the heir )";
    right[3] = "  d02 LEVY   ( first vassal )";
    right[4] = "  d03 MINT";
    right[5] = "  d04 SEALED ( free city )";
    right[6] = "  d05 TOLL";
    right[7] = "  d06 LEVY   ( the circle )";
    right[8] = "  d07 MINT   ( the circle )";
    right[9] = "  d08 TOLL   ( the gate )";
    right[10] = "  d09 CHOICE";
    right[11] = "  d10 ARCHIV";
    right[12] = "  d11 SAGE";
    right[13] = "  d12 SAGE   ( crown vassal )";
    right[14] = "  d13 HOLD   ( the crown )";
    right[16] = " total_nonconst_count = 13";
    right[17] = " re-hammered = 0";
    right[19] = " the map is one make ( ) call :";
    right[20] = " the forest , the depths , the";
    right[21] = " circles , the words , all at once";
    right[23] = " == the realm is read ==";
  } else if (frame == 13) {
    left[0] = " LIEGEFEUD -- the ledger";
    left[1] = " THE REALM IS ONE . 13 provinces held";
    left[2] = " ( the throne + the 12 lawed ) , the";
    left[3] = " fold reads SAGE , the free city";
    left[4] = " keeps its charter .";
    left[6] = " what drove the whole show :";
    left[7] = "  def_linear_analysis_result_t::make";
    left[8] = "   ( the words , the depths , the";
    left[9] = "    fixpoint )";
    left[10] = "  the local idoms + the forest +";
    left[11] = "   the scc over the PUBLIC kernels";
    left[12] = "   ( the 0c26adc depth-only ruling )";
    left[13] = "   -- the circles : the joint-siege law )";
    left[14] = "  imidiate_dependants_of_def ( the";
    left[15] = "   herald marches , the users rows )";
    left[16] = "  def_t::join_op ( the realm fold )";
    left[17] = "  an LCG scenario seat + the bitset";
    left[18] = "   CHK + fold/classify + Tarjan + BFS";
    left[19] = "   oracles as the differential .";
    left[21] = " honest frictions :";
    left[22] = "  the idoms re-derive ( no member )";
    left[23] = " == the realm rests ==";

    right[0] = " THE LEDGER :";
    right[1] = " pinned facts : 25";
    right[2] = " self-fuzz : 12000+ checks";
    right[3] = " 0 fails ( words + idoms + circles";
    right[4] = " + marches + the conquest ) .";
    right[6] = " the frames : 14 , each 24 x 80 ,";
    right[7] = " audited in-run by the frame facts .";
    right[9] = " the conquest IS the kernel :";
    right[10] = "  the lieges ARE the idoms , the";
    right[11] = "  conspiracies ARE the scc rows ,";
    right[12] = "  the heralds ARE the dependants ,";
    right[13] = "  the realm fold IS join_op .";
    right[15] = " frictions : the idoms re-derive";
    right[16] = " over the public kernel ( the";
    right[17] = " 0c26adc ruling ) ; the outlaw";
    right[18] = " reads depth 0 ( the virtual";
    right[19] = " root 's default seat ) .";
    right[20] = " next : the seance , the hop race --";
    right[21] = " the other seats .";
    right[23] = " == the crown rests ==";
  }

  for (uintlen_t i = 0; i < 24; ++i) {
    std::string ln = left[size_t(i)];
    while (ln.size() < 48)
      ln += " ";
    ln += "|";
    std::string rn = right[size_t(i)];
    if (rn.size() > 31)
      rn.resize(31);
    ln += rn;
    liegefeud_pad_(ln, out);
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
run_test_graph_users_tui_ssa_comp_agent_c_usage_liegefeud(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_liegefeud();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_c_liegefeud_FILE_
