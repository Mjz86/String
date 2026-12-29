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
// usage_semaphoreworks.hpp -- the semaphore cpu : a brass tower of flag
// stages , the dominator ladder naming the stations every signal must pass ,
// the frontiers naming where the flags must merge ( the phi ladder ) .
#ifndef MJZ_TUI_WONDER_agent_h_semaphoreworks_FILE_
#define MJZ_TUI_WONDER_agent_h_semaphoreworks_FILE_
#include "../../../../dom.hpp"
#include "../../../../idf_frontiers.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t sw_stages = 10; // 9 live + the ghost stage

inline std::vector<std::vector<uintlen_t>> sw_rows_() noexcept {
  return {{1}, {2, 3}, {4}, {4}, {5}, {6}, {4, 7}, {8}, {}, {1}};
}

inline std::array<const char *, sw_stages> sw_names_() noexcept {
  return {"FETCH the crank",   "DECODE the wheel", "TAKEN the west arm",
          "SKIP the east arm", "LOOPHD the head",  "BODY the body",
          "RAISE the arm",     "LOWER the rest",   "HALT the tray",
          "GHOST offstage"};
}

inline traversal_result_t<> sw_tower_() noexcept {
  return make_basic_forest<version_t{}>(sw_rows_());
}

inline void sw_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("semaphoreworks: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline std::string sw_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
  return std::string(buf);
}

inline void tui_semaphoreworks_frame(uintlen_t idx, std::string &out) noexcept;

// the brute : the museum 's own dom dataflow ( bitset iteration ) over
// either direction of the same tower .
inline std::vector<uintlen_t>
sw_brute_idoms_(const std::vector<std::vector<uintlen_t>> &rows,
                uintlen_t entry) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      preds[v].push_back(u);
  std::vector<char> reach(n, 0);
  std::vector<uintlen_t> stack{entry};
  reach[entry] = 1;
  while (!stack.empty()) {
    const uintlen_t u = stack.back();
    stack.pop_back();
    for (uintlen_t v : rows[u])
      if (!reach[v]) {
        reach[v] = 1;
        stack.push_back(v);
      }
  }
  std::vector<std::vector<char>> dom(n, std::vector<char>(n, 0));
  for (uintlen_t v = 0; v < n; ++v) {
    if (!reach[v])
      continue;
    if (v == entry)
      dom[v][v] = 1;
    else
      std::fill(dom[v].begin(), dom[v].end(), 1);
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reach[v] || v == entry)
        continue;
      std::vector<char> nd(n, 1);
      bool any = false;
      for (uintlen_t p : preds[v]) {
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
    if (v == entry) {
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
  return idom;
}

// the brute frontier : X in DF( Y ) iff Y dominates a pred of X and Y does
// not STRICTLY dominate X ( unreachable nodes dominate only themselves ) .
inline std::vector<std::vector<uintlen_t>>
sw_brute_df_(const std::vector<std::vector<uintlen_t>> &rows,
             const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<char>> dom(n,
                                     std::vector<char>(n, 0)); // dom[ y ][ x ]
  for (uintlen_t v = 0; v < n; ++v) { // = y dominates x
    std::vector<uintlen_t> chain{v};
    uintlen_t at = v;
    while (idoms[at] != uintlen_t(-1) && idoms[at] != at) {
      at = idoms[at];
      chain.push_back(at);
    }
    for (uintlen_t c : chain)
      dom[c][v] = 1; // the idom chain above v dominates v
  }
  std::vector<std::vector<uintlen_t>> df(n);
  for (uintlen_t y = 0; y < n; ++y)
    df[y].reserve(n);
  for (uintlen_t x = 0; x < n; ++x) { // x : the merge candidate
    std::vector<uintlen_t> preds{};
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : rows[u])
        if (v == x) {
          preds.push_back(u);
          break;
        }
    for (uintlen_t y = 0; y < n; ++y) { // y : the frontier owner
      bool doms_pred = false;
      for (uintlen_t p : preds)
        doms_pred = doms_pred || dom[y][p];
      const bool strictly = dom[y][x] && y != x;
      if (doms_pred && !strictly)
        df[y].push_back(x); // x joins the frontier of y
    }
  }
  return df;
}

inline int run_semaphoreworks() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const auto g = sw_tower_();
  const auto idoms = calculate_dominators_from_entries<version_t{}>(
      std::views::iota(uintlen_t{}, uintlen_t(1)), g);
  const auto pdoms = calculate_post_dominators_from_exits<version_t{}>(
      std::views::iota(uintlen_t(8), uintlen_t(9)), g);
  const auto df =
      calculate_dominance_frontiers_given_dominators(idoms, g.make_inv());
  const auto idf = calculate_inverse_dominance_frontiers_given_dominators(
      idoms, g.make_inv());

  // the dominator ladder : the stations every signal must pass .
  {
    const std::vector<uintlen_t> want = {0, 0, 1, 1, 1,
                                         4, 5, 6, 7, uintlen_t(-1)};
    sw_fact_("the ladder pins FETCH<DECODE<ARMS<HEAD<BODY<RAISE<LOWER<HALT",
             idoms == want, pass, fail);
    sw_fact_(
        "DECODE dominates the loop head ( the branch sits above the loop )",
        idoms[4] == 1, pass, fail);
    sw_fact_("the loop head dominates the body and the arm",
             idoms[5] == 4 && idoms[6] == 5, pass, fail);
    bool fetch_all = true;
    for (uintlen_t v = 0; v < 9; ++v) {
      uintlen_t at = v;
      while (at != 0 && idoms[at] != uintlen_t(-1))
        at = idoms[at];
      fetch_all = fetch_all && at == 0;
    }
    sw_fact_("FETCH dominates every live stage of the tower", fetch_all, pass,
             fail);
    sw_fact_("the GHOST stage answers the -1 ( the unreachable seat )",
             idoms[9] == uintlen_t(-1), pass, fail);
  }

  // the post-dominator funnel : what every signal must reach before HALT .
  {
    const std::vector<uintlen_t> want = {1, 4, 4, 4, 5, 6, 7, 8, 8, 1};
    sw_fact_("the funnel pins every arm into LOOPHD then BODY RAISE LOWER HALT",
             pdoms == want, pass, fail);
    sw_fact_("the GHOST stage funnels through DECODE on its way to the tray",
             pdoms[9] == 1, pass, fail);
    bool halt_all = true;
    for (uintlen_t v = 0; v < 9; ++v) {
      uintlen_t at = v;
      while (at != 8 && pdoms[at] != uintlen_t(-1))
        at = pdoms[at];
      halt_all = halt_all && at == 8;
    }
    sw_fact_("every live stage funnels into HALT before the tray", halt_all,
             pass, fail);
    sw_fact_("RAISE 's next stop is LOWER ( the loop exit sits past the arm )",
             pdoms[6] == 7, pass, fail);
  }

  // the frontiers : where the semaphore flags must MERGE ( the phi ladder ) .
  {
    const auto row_of = [&df](uintlen_t v) {
      return std::vector<uintlen_t>(df.get_row_of(v).begin(),
                                    df.get_row_of(v).end());
    };
    sw_fact_("the west and east arms both demand the merge at the loop head",
             row_of(2) == std::vector<uintlen_t>{4} &&
                 row_of(3) == std::vector<uintlen_t>{4},
             pass, fail);
    sw_fact_("the backedge tail demands the merge at the loop head too",
             row_of(6) == std::vector<uintlen_t>{4}, pass, fail);
    sw_fact_("the loop head is its OWN frontier ( the header quirk )",
             row_of(4) == std::vector<uintlen_t>{4}, pass, fail);
    sw_fact_("the bosses have no frontiers ( FETCH DECODE LOWER HALT )",
             row_of(0).empty() && row_of(1).empty() && row_of(7).empty() &&
                 row_of(8).empty(),
             pass, fail);
    const std::vector<uintlen_t> ladder = {4, 5, 6, 3, 2};
    sw_fact_("the iterated frontier of the head closes the whole phi ladder",
             std::vector<uintlen_t>(idf.get_row_of(4).begin(),
                                    idf.get_row_of(4).end()) == ladder,
             pass, fail);
  }

  // the self-fuzz : random towers , the brute ladder + funnel + frontiers .
  {
    std::uint64_t st = 0x5deece66dull;
    const auto nxt = [&st]() noexcept {
      st = st * 6364136223846793005ull + 1442695040888963407ull;
      return st >> 33;
    };
    for (uintlen_t round = 0; round < 260; ++round) {
      const uintlen_t n = 4 + uintlen_t(nxt() % 6);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u = 0; u + 1 < n; ++u) {
        uintlen_t outs = 0;
        for (uintlen_t v = u + 1; v < n; ++v)
          if ((nxt() % 100) < 45) {
            rows[u].push_back(v);
            ++outs;
          }
        if (!outs)
          rows[u].push_back(u + 1); // every stage reaches the tray
      }
      for (uintlen_t v = 1; v < n; ++v) { // every stage hears the crank
        bool heard = false;
        for (uintlen_t u = 0; u < v; ++u)
          for (uintlen_t w : rows[u])
            heard = heard || w == v;
        if (!heard)
          rows[0].push_back(v);
      }
      const auto graph = make_basic_forest<version_t{}>(rows);
      const auto lib_idoms = calculate_dominators_from_entries<version_t{}>(
          std::views::iota(uintlen_t{}, uintlen_t(1)), graph);
      const auto brute_idoms = sw_brute_idoms_(rows, 0);
      ++fz;
      if (lib_idoms != brute_idoms)
        ++fz_fail;
      const auto lib_pdoms = calculate_post_dominators_from_exits<version_t{}>(
          std::views::iota(n - 1, n), graph);
      std::vector<std::vector<uintlen_t>> rev(n);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : rows[u])
          rev[v].push_back(u);
      const auto brute_pdoms = sw_brute_idoms_(rev, n - 1);
      ++fz;
      if (lib_pdoms != brute_pdoms)
        ++fz_fail;
      const auto lib_df = calculate_dominance_frontiers_given_dominators(
          lib_idoms, graph.make_inv());
      const auto brute_df = sw_brute_df_(rows, brute_idoms);
      ++fz;
      bool df_ok = true;
      for (uintlen_t x = 0; x < n; ++x) {
        std::vector<uintlen_t> lib_row(lib_df.get_row_of(x).begin(),
                                       lib_df.get_row_of(x).end());
        std::vector<uintlen_t> br_row = brute_df[x];
        std::sort(lib_row.begin(), lib_row.end());
        std::sort(br_row.begin(), br_row.end());
        df_ok = df_ok && lib_row == br_row;
      }
      if (!df_ok)
        ++fz_fail;
    }
    std::printf("semaphoreworks: self-fuzz: %llu checks, %llu fails\n",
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
      tui_semaphoreworks_frame(k, out);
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
    sw_fact_("the twelve plaques carve 24 lines of 80 columns , all distinct",
             dims && distinct, pass, fail);
  }

  std::printf("semaphoreworks: %llu facts, %llu failed\n",
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

// the frames : the brass tower , the walking signal , the flipping flags .
inline void sw_pad_(std::string &line) noexcept {
  if (line.size() >= 80)
    line.resize(80);
  else
    line.append(80 - line.size(), ' ');
}

inline void sw_emit_(std::string &out,
                     const std::array<std::string, 24> &rows) noexcept {
  out.clear();
  for (const auto &raw : rows) {
    std::string line = raw;
    sw_pad_(line);
    out += line;
    out += '\n';
  }
}

inline void tui_semaphoreworks_frame(uintlen_t idx, std::string &out) noexcept {
  if (idx > 11)
    idx = 11;
  const auto g = sw_tower_();
  const auto names = sw_names_();
  const auto idoms = calculate_dominators_from_entries<version_t{}>(
      std::views::iota(uintlen_t{}, uintlen_t(1)), g);
  const auto df =
      calculate_dominance_frontiers_given_dominators(idoms, g.make_inv());
  std::array<std::string, 24> rows{};

  const uintlen_t walk = idx < 9 ? idx : 8; // the signal 's seat
  const char *act = idx == 0    ? "PLAQUE"
                    : idx < 7   ? "SIGNAL"
                    : idx == 7  ? "BACKEDGE"
                    : idx == 8  ? "LOWER"
                    : idx == 9  ? "LOOP"
                    : idx == 10 ? "HALTED"
                                : "VERDICT";
  rows[0] = "SEMWORKS == the museum 's semaphore cpu";
  rows[1] = "nine brass stages , one ghost , flags that must merge";
  rows[2] = std::string("act: ") + act + "   signal at : " + sw_num_(walk) +
            " ( " + names[walk] + " )";
  rows[3] = "+---- THE TOWER ( idom = the station above ) ---------------+";
  for (uintlen_t d = 0; d < sw_stages; ++d) {
    std::string ln = " ";
    ln += sw_num_(d);
    ln += d < 10 ? "  " : " ";
    ln += names[d];
    while (ln.size() < 32)
      ln += " ";
    const bool live = d < 9;
    const bool visited = live && idx >= 1 && d <= walk;
    ln += idx == 0 ? "flag .|." : (visited ? "flag /\\ " : "flag \\/ ");
    while (ln.size() < 48)
      ln += " ";
    if (d == 9)
      ln += "idom : -1 ( offstage )";
    else {
      ln += "idom : ";
      ln += sw_num_(idoms[d]);
    }
    rows[4 + d] = ln;
  }
  rows[14] = "+---- THE PHI LADDER ( dominance frontiers ) ------------------+";
  {
    static const uintlen_t who[5] = {2, 3, 4, 5, 6};
    static const char *const note[5] = {"the west arm", "the east arm",
                                        "the header quirk", "the loop body",
                                        "the backedge"};
    for (uintlen_t k = 0; k < 5; ++k) {
      const uintlen_t d = who[k];
      std::string ln = " DF(";
      ln += sw_num_(d);
      ln += ") = { ";
      for (uintlen_t x : df.get_row_of(d)) {
        ln += sw_num_(x);
        ln += " ";
      }
      ln += "}";
      while (ln.size() < 64)
        ln += " ";
      ln += note[k];
      rows[15 + k] = ln;
    }
  }
  rows[20] = " DF(FETCH) DF(DECODE) DF(LOWER) DF(HALT) : empty ( bosses )";
  rows[21] = " the merge stations sit at the loop head : the phi ladder";
  rows[22] = " the funnel : every stage drains into HALT before the tray";
  rows[23] = " plaque 8 of the museum of small machines -- [frame " +
             sw_num_(idx) + "/12]";
  sw_emit_(out, rows);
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
run_test_graph_users_tui_wonder_comp_agent_h_usage_semaphoreworks(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  return run_semaphoreworks();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_WONDER_agent_h_semaphoreworks_FILE_
