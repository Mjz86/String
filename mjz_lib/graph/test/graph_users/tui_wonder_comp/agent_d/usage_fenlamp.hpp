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
// usage_fenlamp.hpp -- THE FEN LAMP ( the cartographer 's garret , project
// three ) : the lamplighter 's round over the fenlands . the fens are the
// dominance frontiers ( idf_frontiers.hpp ) : a lamp lit on the north dike
// spills to the confluence , the lamp on the inner fen pours over the outer
// weir AND the lock gate , and the lamp on the outer weir lights the weir
// itself -- THE ETERNAL FEN , the frontier that feeds its own header . the
// iterated frontiers ( idf_iterated.hpp ) are the light 's reach , the
// post-dominance twin is the ferry 's control chart , and the naive bitset
// oracle re-walks every fen from raw scratch .
#ifndef MJZ_SRC_TUI_WONDER_AGENT_D_fenlamp_FILE_
#define MJZ_SRC_TUI_WONDER_AGENT_D_fenlamp_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../../idf_frontiers.hpp"
#include "../../../../idf_iterated.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {

/* the fen network : nine blocks , eleven lanes . the lock house opens the
   fork mere ; the dikes join at the confluence ; the outer weir 5 loops
   its body 6 back over itself ; the lantern isle 7 gathers the bypass . */
inline constexpr uintlen_t fl_blocks_v = 9;
inline const char *const fl_names_v[fl_blocks_v] = {
    "the lock house", "the fork mere",  "north dike",
    "south dike",     "the confluence", "the outer weir",
    "the inner fen",  "lantern isle",   "the open lock"};
inline const char *const fl_short_v[fl_blocks_v] = {
    "lock", "fork", "ndike", "sdike", "confl", "weir", "inner", "lant", "gate"};
inline std::vector<std::vector<uintlen_t>> fl_succ_rows() {
  return {{1},    // 0 lock house
          {2, 3}, // 1 fork mere
          {4},    // 2 north dike
          {4},    // 3 south dike
          {5},    // 4 confluence
          {6, 8}, // 5 outer weir ( the bypass )
          {5, 7}, // 6 inner fen ( the back lane 6->5 : the outer lap )
          {8},    // 7 lantern isle
          {}};    // 8 open lock
}
inline traversal_result_t<> fl_fen() {
  return make_basic_forest<version_t{}>(fl_succ_rows());
}

/* the naive bitset oracle : dom sets by dataflow , idoms by popcount , the
   frontiers by the definition , the spill by a plain worklist . */
template <uintlen_t n_v> struct fl_oracle_t {
  bool pred[n_v][n_v]{};
  unsigned dom[n_v]{};
  unsigned pdf_dom[n_v]{};
  unsigned df[n_v]{};
  uintlen_t idom[n_v]{};
  uintlen_t pidom[n_v]{};

  explicit fl_oracle_t(
      const std::vector<std::vector<uintlen_t>> &succs) noexcept {
    for (uintlen_t y = 0; y < n_v; ++y)
      for (uintlen_t s : succs[size_t(y)])
        pred[s][y] = true;
    for (uintlen_t v = 0; v < n_v; ++v)
      dom[v] = (v == 0) ? 1u : ((1u << n_v) - 1u);
    for (bool go = true; go;) { // dom(v) = {v} u INTERSECTION dom(preds(v))
      go = false;
      for (uintlen_t v = 1; v < n_v; ++v) {
        unsigned d = 0u;
        bool first = true;
        for (uintlen_t p = 0; p < n_v; ++p)
          if (pred[v][p]) {
            d = first ? dom[p] : (d & dom[p]);
            first = false;
          }
        if (d)
          d |= (1u << v);
        if (d != dom[v] && d) {
          dom[v] = d;
          go = true;
        }
      }
    }
    for (uintlen_t v = 0; v < n_v; ++v) {
      uintlen_t best = v, cnt = 0;
      for (uintlen_t d = 0; d < n_v; ++d) {
        if (d == v || !((dom[v] >> d) & 1u))
          continue;
        const uintlen_t c = uintlen_t(__builtin_popcount(dom[d]));
        if (c >= cnt) {
          cnt = c;
          best = d;
        }
      }
      idom[v] = best;
    }
    for (uintlen_t x = 0; x < n_v; ++x) // DF(x) = { y : x dom a pred of y ,
      // x not strictly dom y ( the self-frontier allowed ) }
      for (uintlen_t y = 0; y < n_v; ++y)
        for (uintlen_t p = 0; p < n_v; ++p)
          if (pred[y][p] && ((dom[p] >> x) & 1u) &&
              (x == y || !((dom[y] >> x) & 1u))) {
            df[x] |= (1u << y);
            break;
          }
    // the post twin : the reversed fen from the open lock
    bool succ2[n_v][n_v]{};
    for (uintlen_t v = 0; v < n_v; ++v)
      for (uintlen_t s : succs[size_t(v)])
        succ2[v][s] = true;
    for (uintlen_t v = 0; v < n_v; ++v)
      pdf_dom[v] = (v == n_v - 1) ? (1u << v) : ((1u << n_v) - 1u);
    for (bool go = true; go;) {
      go = false;
      for (uintlen_t v = 0; v + 1 < n_v; ++v) {
        unsigned d = 0u;
        bool first = true;
        for (uintlen_t s = 0; s < n_v; ++s)
          if (succ2[v][s]) {
            d = first ? pdf_dom[s] : (d & pdf_dom[s]);
            first = false;
          }
        if (d)
          d |= (1u << v);
        if (d != pdf_dom[v] && d) {
          pdf_dom[v] = d;
          go = true;
        }
      }
    }
    for (uintlen_t v = 0; v < n_v; ++v) {
      uintlen_t best = v, cnt = 0;
      for (uintlen_t d = 0; d < n_v; ++d) {
        if (d == v || !((pdf_dom[v] >> d) & 1u))
          continue;
        const uintlen_t c = uintlen_t(__builtin_popcount(pdf_dom[d]));
        if (c >= cnt) {
          cnt = c;
          best = d;
        }
      }
      pidom[v] = best;
    }
  }

  /* the spill : IDF(defs) = the worklist closure over the fen table */
  std::vector<uintlen_t> spill(const uintlen_t *defs,
                               uintlen_t dn) const noexcept {
    bool in[n_v]{}, emit[n_v]{};
    uintlen_t q[n_v]{}, qh = 0, qt = 0;
    auto enq = [&](uintlen_t v) noexcept {
      if (!in[v]) {
        in[v] = true;
        q[qt++] = v;
      }
    };
    for (uintlen_t i = 0; i < dn; ++i)
      enq(defs[i]);
    while (qh < qt) {
      const uintlen_t x = q[qh++];
      for (uintlen_t y = 0; y < n_v; ++y)
        if ((df[x] >> y) & 1u) {
          emit[y] = true;
          enq(y);
        }
    }
    std::vector<uintlen_t> out{};
    for (uintlen_t v = 0; v < n_v; ++v)
      if (emit[v])
        out.push_back(v);
    return out; // sorted by construction
  }
};

inline bool fl_vec_is(const std::vector<uintlen_t> &got,
                      std::initializer_list<uintlen_t> want) noexcept {
  if (got.size() != want.size())
    return false;
  uintlen_t i{};
  for (uintlen_t v : got)
    if (v != want.begin()[i++])
      return false;
  return true;
}

inline bool fl_row_is(const traversal_result_t<> &forest, uintlen_t node,
                      std::initializer_list<uintlen_t> want) noexcept {
  auto row = forest.range()[node];
  if (row.size() != want.size())
    return false;
  uintlen_t i{};
  for (uintlen_t v : row)
    if (v != want.begin()[i++])
      return false;
  return true;
}

/* ------------------------------------------------------------------ the suite
 */
inline int run_fenlamp() {
  wd_facts_t facts{"fenlamp"};
  const traversal_result_t<> succ = fl_fen();
  const traversal_result_t<> preds = succ.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry<version_t{}>(0, succ, preds);
  const fl_oracle_t<fl_blocks_v> oracle(fl_succ_rows());

  facts.check_val("the fen network owns nine blocks", succ.node_count(), 9);
  facts.check_val("wired by eleven lanes", succ.edge_count(), 11);
  facts.check("the lane table is a clean graph (is_graph)", succ.is_graph());
  facts.check("the lamplighter 's ladder ( library idoms ) == hand",
              fl_vec_is(idoms, {0, 0, 1, 1, 1, 4, 5, 6, 5}));
  facts.check("the bitset oracle draws the same ladder", [&] {
    for (uintlen_t b = 0; b < fl_blocks_v; ++b)
      if (oracle.idom[b] != idoms[b])
        return false;
    return true;
  }());
  {
    const traversal_result_t<> df =
        calculate_dominance_frontiers_given_dominators<version_t{}>(idoms,
                                                                    preds);
    facts.check("DF : the dikes both spill into the confluence",
                fl_row_is(df, 2, {4}) && fl_row_is(df, 3, {4}));
    facts.check("DF : the inner fen pours over the weir AND the lock gate",
                fl_row_is(df, 6, {5, 8}));
    facts.check("DF : the lantern isle spills to the lock gate",
                fl_row_is(df, 7, {8}));
    facts.check("THE ETERNAL FEN : the weir lights itself ( DF(5) = {5} )",
                fl_row_is(df, 5, {5}));
    facts.check("the still blocks keep dry rows",
                fl_row_is(df, 0, {}) && fl_row_is(df, 1, {}) &&
                    fl_row_is(df, 4, {}) && fl_row_is(df, 8, {}));
    {
      bool ok = true;
      for (uintlen_t b = 0; b < fl_blocks_v; ++b) {
        std::vector<uintlen_t> want{};
        for (uintlen_t v = 0; v < fl_blocks_v; ++v)
          if ((oracle.df[b] >> v) & 1u)
            want.push_back(v);
        auto row = df.range()[b];
        ok = ok && row.size() == want.size();
        uintlen_t i{};
        for (uintlen_t v : row)
          ok = ok && i < want.size() && v == want[i++];
      }
      facts.check("the bitset oracle matches the library fen table", ok);
    }
    /* the lamps : the iterated frontiers are the light 's reach */
    const auto idf_of = [&](const std::vector<uintlen_t> &d) noexcept {
      return calculate_iterated_dominance_frontiers_given_dominance_frontiers<
          version_t{}>(df, d);
    };
    facts.check("a lamp on the north dike lights the confluence",
                fl_vec_is(idf_of({2}), {4}));
    facts.check("twin lamps on the dikes still light ONE confluence",
                fl_vec_is(idf_of({2, 3}), {4}));
    facts.check("a lamp on the inner fen reaches the weir AND the gate",
                fl_vec_is(idf_of({6}), {5, 8}));
    facts.check("THE ETERNAL FEN : the weir 's lamp lights the weir itself",
                fl_vec_is(idf_of({5}), {5}));
    facts.check("the whole round { dikes + inner fen } lights three fens",
                fl_vec_is(idf_of({2, 3, 6}), {4, 5, 8}));
    facts.check("the lock house 's lamp dies dry ( entry owns nothing )",
                fl_vec_is(idf_of({0}), {}));
    facts.check("a lamp on the lantern isle wets the gate alone",
                fl_vec_is(idf_of({7}), {8}));
    {
      bool ok = true;
      const uintlen_t sets[6][3] = {{2, 0, 0}, {2, 3, 0}, {6, 0, 0},
                                    {5, 0, 0}, {2, 6, 0}, {2, 6, 7}};
      const uintlen_t counts[6] = {1, 2, 1, 1, 2, 3};
      for (uintlen_t s = 0; s < 6; ++s) {
        const std::vector<uintlen_t> defs(sets[s], sets[s] + counts[s]);
        ok = ok && idf_of(defs) == oracle.spill(defs.data(), counts[s]);
      }
      facts.check("the worklist oracle matches every lamp 's reach", ok);
    }
  }
  {
    /* the ferry 's control chart : the post-dominance twin */
    const std::vector<uintlen_t> ipdoms =
        calculate_post_dominators_from_exit<version_t{}>(8, succ, preds);
    facts.check("the post twin ladder == hand [ 1 4 4 4 5 8 8 8 8 ]",
                fl_vec_is(ipdoms, {1, 4, 4, 4, 5, 8, 8, 8, 8}));
    facts.check("the oracle 's ferry ladder agrees", [&] {
      for (uintlen_t b = 0; b < fl_blocks_v; ++b)
        if (oracle.pidom[b] != ipdoms[b])
          return false;
      return true;
    }());
    const traversal_result_t<> pdf =
        calculate_post_dominance_frontiers_given_post_dominators<version_t{}>(
            ipdoms, succ);
    facts.check("the control chart : the dikes answer the fork ( rows 2,3 )",
                fl_row_is(pdf, 2, {1}) && fl_row_is(pdf, 3, {1}));
    facts.check("the control chart : the inner fen answers the weir",
                fl_row_is(pdf, 6, {5}));
  }

  /* the self-fuzz : random fens vs the bitset oracle ( doms , frontiers ,
     spills , the ferry twin ) */
  {
    wd_fuzz_t fuzz;
    wd_rng_t rng;
    for (uintlen_t trial = 0; trial < 300; ++trial) {
      const uintlen_t n = 3 + rng.pick(7);
      std::vector<std::vector<uintlen_t>> fsucc(n);
      for (uintlen_t v = 0; v + 1 < n; ++v) {
        fsucc[size_t(v)].push_back(v + 1); // the spine keeps all dry + wet
        const uintlen_t extra = rng.pick(3);
        for (uintlen_t k = 0; k < extra; ++k)
          fsucc[size_t(v)].push_back(rng.pick(n));
        std::ranges::sort(fsucc[size_t(v)]);
        fsucc[size_t(v)].erase(
            std::unique(fsucc[size_t(v)].begin(), fsucc[size_t(v)].end()),
            fsucc[size_t(v)].end());
      }
      const traversal_result_t<> fg = make_basic_forest<version_t{}>(fsucc);
      const traversal_result_t<> fpreds = fg.make_inv();
      const std::vector<uintlen_t> fidoms =
          calculate_dominators_from_entry<version_t{}>(0, fg, fpreds);
      const traversal_result_t<> fdf =
          calculate_dominance_frontiers_given_dominators<version_t{}>(fidoms,
                                                                      fpreds);
      /* the oracle on the raw rows ( fixed n smalls ) */
      bool pred[10][10]{};
      unsigned dom[10]{};
      unsigned dfb[10]{};
      uintlen_t oidom[10]{};
      for (uintlen_t y = 0; y < n; ++y)
        for (uintlen_t s : fsucc[size_t(y)])
          pred[s][y] = true;
      for (uintlen_t v = 0; v < n; ++v)
        dom[v] = (v == 0) ? 1u : ((1u << n) - 1u);
      for (bool go = true; go;) {
        go = false;
        for (uintlen_t v = 1; v < n; ++v) {
          unsigned d = 0u;
          bool first = true;
          for (uintlen_t p = 0; p < n; ++p)
            if (pred[v][p]) {
              d = first ? dom[p] : (d & dom[p]);
              first = false;
            }
          if (d)
            d |= (1u << v);
          if (d != dom[v] && d) {
            dom[v] = d;
            go = true;
          }
        }
      }
      for (uintlen_t v = 0; v < n; ++v) {
        uintlen_t best = v, cnt = 0;
        for (uintlen_t d = 0; d < n; ++d) {
          if (d == v || !((dom[v] >> d) & 1u))
            continue;
          const uintlen_t c = uintlen_t(__builtin_popcount(dom[d]));
          if (c >= cnt) {
            cnt = c;
            best = d;
          }
        }
        oidom[v] = best;
        fuzz.note(oidom[v] == fidoms[v]);
      }
      for (uintlen_t x = 0; x < n; ++x)
        for (uintlen_t y = 0; y < n; ++y)
          for (uintlen_t p = 0; p < n; ++p)
            if (pred[y][p] && ((dom[p] >> x) & 1u) &&
                (x == y || !((dom[y] >> x) & 1u))) {
              dfb[x] |= (1u << y);
              break;
            }
      for (uintlen_t x = 0; x < n; ++x) {
        std::vector<uintlen_t> want{};
        for (uintlen_t v = 0; v < n; ++v)
          if ((dfb[x] >> v) & 1u)
            want.push_back(v);
        auto row = fdf.range()[x];
        fuzz.note(row.size() == want.size());
        uintlen_t i = 0;
        for (uintlen_t v : row)
          fuzz.note(i < want.size() && v == want[i++]);
      }
      /* the spills : three lamp sets per fen */
      for (uintlen_t lamp = 0; lamp < 3; ++lamp) {
        std::vector<uintlen_t> defs{};
        const uintlen_t dn = rng.pick(3) + 1;
        for (uintlen_t k = 0; k < dn; ++k)
          defs.push_back(rng.pick(n));
        std::ranges::sort(defs);
        defs.erase(std::unique(defs.begin(), defs.end()), defs.end());
        const std::vector<uintlen_t> reach =
            calculate_iterated_dominance_frontiers_given_dominance_frontiers<
                version_t{}>(fdf, defs);
        /* the oracle worklist */
        bool in[10]{}, emit[10]{};
        uintlen_t q[10]{}, qh = 0, qt = 0;
        auto enq = [&](uintlen_t v) noexcept {
          if (!in[v]) {
            in[v] = true;
            q[qt++] = v;
          }
        };
        for (uintlen_t d : defs)
          enq(d);
        while (qh < qt) {
          const uintlen_t x = q[qh++];
          for (uintlen_t y = 0; y < n; ++y)
            if ((dfb[x] >> y) & 1u) {
              emit[y] = true;
              enq(y);
            }
        }
        std::vector<uintlen_t> want{};
        for (uintlen_t v = 0; v < n; ++v)
          if (emit[v])
            want.push_back(v);
        fuzz.note(reach == want);
      }
      /* the ferry twin */
      {
        const std::vector<uintlen_t> fpidoms =
            calculate_post_dominators_from_exit<version_t{}>(n - 1, fg, fpreds);
        bool succ2[10][10]{};
        unsigned pdom[10]{};
        for (uintlen_t v = 0; v < n; ++v)
          for (uintlen_t s : fsucc[size_t(v)])
            succ2[v][s] = true;
        for (uintlen_t v = 0; v < n; ++v)
          pdom[v] = (v + 1 == n) ? (1u << v) : ((1u << n) - 1u);
        for (bool go = true; go;) {
          go = false;
          for (uintlen_t v = 0; v + 1 < n; ++v) {
            unsigned d = 0u;
            bool first = true;
            for (uintlen_t s = 0; s < n; ++s)
              if (succ2[v][s]) {
                d = first ? pdom[s] : (d & pdom[s]);
                first = false;
              }
            if (d)
              d |= (1u << v);
            if (d != pdom[v] && d) {
              pdom[v] = d;
              go = true;
            }
          }
        }
        for (uintlen_t v = 0; v < n; ++v) {
          uintlen_t best = v, cnt = 0;
          for (uintlen_t d = 0; d < n; ++d) {
            if (d == v || !((pdom[v] >> d) & 1u))
              continue;
            const uintlen_t c = uintlen_t(__builtin_popcount(pdom[d]));
            if (c >= cnt) {
              cnt = c;
              best = d;
            }
          }
          fuzz.note(best == fpidoms[v]);
        }
      }
    }
    fuzz.finish("fenlamp");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
}

/* ------------------------------------------------------------------ the frames
 */
inline void tui_fenlamp_frame(uintlen_t idx, std::string &out) {
  out.clear();
  idx = idx % wd_frame_count_v;
  const traversal_result_t<> succ = fl_fen();
  const traversal_result_t<> preds = succ.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry<version_t{}>(0, succ, preds);
  const traversal_result_t<> df =
      calculate_dominance_frontiers_given_dominators<version_t{}>(idoms, preds);
  const char *const story[wd_frame_count_v] = {
      "the lamplighter leaves the lock house at dusk , nine blocks to walk",
      "the ladder of the fens : who hangs from whom ( the idom tree )",
      "the dikes both spill into the confluence ( the first wet lands )",
      "the inner fen pours over the outer weir AND the open lock",
      "THE ETERNAL FEN : the weir 's frontier feeds the weir itself",
      "the lantern isle wets the lock gate alone ( the quiet spill )",
      "the light 's reach : IDF({dikes}) = the confluence alone",
      "the light 's reach : IDF({inner fen}) = { the weir , the gate }",
      "the round of all lamps wets three fens : 4 , 5 , 8",
      "the ferry 's control chart : the dikes answer the fork mere",
      "the oracle re-walks every fen with raw bitsets : ONE chart",
      "the lamplighter sleeps : every lamp verified , every fen dry"};
  char buf[96];
  std::snprintf(buf, sizeof buf,
                "THE FEN LAMP -- frame %2llu/12 -- the cartographer 's garret",
                (unsigned long long)idx);
  wd_row(out, buf);
  wd_row(out, "the fen network : 9 blocks / 11 lanes / entry 0 / exit 8");
  wd_row(out, "");
  /* the water map : each block with its idom parent + its spill row */
  for (uintlen_t b = 0; b < fl_blocks_v; ++b) {
    std::snprintf(buf, sizeof buf,
                  "  b%1llu %-14s idom:%1llu  spill:", (unsigned long long)b,
                  fl_names_v[b], (unsigned long long)idoms[size_t(b)]);
    std::string line = buf;
    const auto row = df.get_row_of(b);
    if (row.empty())
      line += "dry";
    for (uintlen_t v : row) {
      std::snprintf(buf, sizeof buf, "%llu:%s ", (unsigned long long)v,
                    fl_names_v[v]);
      line += buf;
    }
    wd_row(out, line);
  }
  wd_row(out, "");
  wd_row(out, story[idx]);
  {
    const std::vector<uintlen_t> lamps{2, 6};
    const std::vector<uintlen_t> reach =
        calculate_iterated_dominance_frontiers_given_dominance_frontiers<
            version_t{}>(df, lamps);
    std::string line = "  the round lamps { ndike , inner } light: ";
    for (uintlen_t v : reach) {
      line += fl_short_v[v];
      line += " ";
    }
    wd_row(out, line);
  }
  wd_bar(out, "wet blocks ( DF rows )",
         uintlen_t(std::ranges::count_if(
             std::views::iota(uintlen_t(), fl_blocks_v),
             [&](uintlen_t b) noexcept { return !df.get_row_of(b).empty(); })),
         9, '~');
  wd_bar(out, "spilled-into fens", uintlen_t(df.edge_count()), 4, 'o');
  wd_row(out, "idom 0 = self ( the root ) ; spill = DF(block) ; a block with");
  wd_row(out, "a dry row is solid ground -- the light passes it by .");
  while (std::ranges::count(out, '\n') < int(wd_frame_rows_v))
    wd_row(out, "");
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
run_test_graph_users_tui_wonder_comp_agent_d_usage_fenlamp(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_fenlamp();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_AGENT_D_fenlamp_FILE_
