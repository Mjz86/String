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
// usage_cupelbeads.hpp -- PROJECT 2 : THE CUPEL . the assay sample is a
// directed melt graph ( specks flow into specks ) and cupellation reads it
// with the SCC kernels : the strongly connected specks coalesce into
// BEADS ( the noble metal ) , the acyclic specks stay single ( the
// litharge that soaks the cupel ) , the condensation DAG is the drainer ,
// and the class list itself is the draw order ( reverse topological ) --
// the assay office pulls the beads in the order the melt drains .
#include "../../../../scc.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_cupelbeads_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_cupelbeads_FILE_

namespace mjz::graph_ns::test_ns {

using cb_analysis_t = scc_analysis_t<version_t{}>;
using cb_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t cb_specks = 12;

// the sample : the inlet chain 0 -> 1 -> 2 -> 3 , the ring 4 -> 5 -> 6 ->
// 4 , the junction 7 ( feeds the drain end + the ring ) , the self bead
// 8 , its feeder 9 , the twin 10 <-> 11 .
inline std::vector<std::vector<uintlen_t>> cb_rows() {
  return {{1},    // s00 the inlet
          {2},    // s01
          {3},    // s02
          {},     // s03 the drain end
          {5},    // s04 the ring
          {6},    // s05
          {4},    // s06
          {3, 6}, // s07 the junction
          {8},    // s08 the self bead
          {8},    // s09
          {11},   // s10 the twin
          {10}};  // s11
}

inline cb_forest_t cb_cupel() {
  return make_basic_forest<version_t{}>(cb_rows());
}

inline cb_analysis_t cb_assay() {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      cb_cupel());
}

// the class roster : the roles the assay office reads off the cupel .
inline const char *cb_role(uintlen_t cls) noexcept {
  switch (cls) {
  case 0:
    return "the drain end";
  case 1:
    return "the chain";
  case 2:
    return "the chain";
  case 3:
    return "the inlet";
  case 4:
    return "the ring bead";
  case 5:
    return "the junction";
  case 6:
    return "the self bead";
  case 7:
    return "the feeder";
  default:
    return "the twin bead";
  }
}

// the independent brute : an iterative Kosaraju over the raw rows -- the
// finish order on the flow graph , then the pred-side forests .
inline std::vector<std::vector<uintlen_t>>
cb_kosaraju(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint8_t> done(n, uint8_t());
  std::vector<uintlen_t> order{};
  order.reserve(n);
  for (uintlen_t root{}; root < n; ++root) {
    if (done[root])
      continue;
    std::vector<uintlen_t> stack{root};
    std::vector<uintlen_t> iptr{uintlen_t()};
    done[root] = 1;
    while (!stack.empty()) {
      const uintlen_t v = stack.back();
      if (iptr.back() < rows[size_t(v)].size()) {
        const uintlen_t w = rows[size_t(v)][iptr.back()];
        ++iptr.back();
        if (!done[w]) {
          done[w] = 1;
          stack.push_back(w);
          iptr.push_back(uintlen_t());
        }
        continue;
      }
      order.push_back(v);
      stack.pop_back();
      iptr.pop_back();
    }
  }
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t v{}; v < n; ++v)
    for (uintlen_t w : rows[size_t(v)])
      preds[size_t(w)].push_back(v);
  std::vector<uint8_t> seen(n, uint8_t());
  std::vector<std::vector<uintlen_t>> comps{};
  for (uintlen_t k = n; k-- > 0;) {
    const uintlen_t v = order[size_t(k)];
    if (seen[v])
      continue;
    std::vector<uintlen_t> comp{};
    std::vector<uintlen_t> stack{v};
    seen[v] = 1;
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      comp.push_back(x);
      for (uintlen_t p : preds[size_t(x)])
        if (!seen[p]) {
          seen[p] = 1;
          stack.push_back(p);
        }
    }
    std::ranges::sort(comp);
    comps.push_back(std::move(comp));
  }
  std::ranges::sort(comps);
  return comps;
}

// the kernel 's partition , normalized as the brute 's ( sorted members ,
// sorted rows ) .
inline std::vector<std::vector<uintlen_t>>
cb_kernel_partition(const cb_analysis_t &a) noexcept {
  std::vector<std::vector<uintlen_t>> parts{};
  for (uintlen_t cls{}; cls < a.sccs.node_count(); ++cls) {
    std::vector<uintlen_t> row(a.sccs.get_row_of(cls).begin(),
                               a.sccs.get_row_of(cls).end());
    std::ranges::sort(row);
    parts.push_back(std::move(row));
  }
  std::ranges::sort(parts);
  return parts;
}

inline int cb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("cupelbeads: %s ... FAIL\n", desc);
  } else {
    std::printf("cupelbeads: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_cupelbeads() {
  int total = 0;
  int failed = 0;
  const cb_analysis_t a = cb_assay();

  // the partition : 9 classes , the beads + the specks .
  cb_fact(a.sccs.node_count() == 9,
          "the sample splits into 9 classes ( 3 beads + 6 specks )", total,
          failed);
  {
    bool ring = false;
    bool twin = false;
    bool self = false;
    uintlen_t specks{};
    for (uintlen_t cls{}; cls < a.sccs.node_count(); ++cls) {
      const auto members = a.sccs.get_row_of(cls);
      if (members.size() == 3 && members[0] == 4 && members[1] == 5 &&
          members[2] == 6)
        ring = true;
      if (members.size() == 2 && members[0] == 10 && members[1] == 11)
        twin = true;
      if (members.size() == 1 && members[0] == 8)
        self = true;
      specks += uintlen_t(members.size() == 1 && !a.scc_has_cycle[cls]);
    }
    cb_fact(ring, "the ring { s04 s05 s06 } coalesces into ONE bead", total,
            failed);
    cb_fact(twin, "the twin { s10 s11 } coalesces into ONE bead", total,
            failed);
    cb_fact(self, "the self-loop speck s08 coalesces into a singleton BEAD",
            total, failed);
    cb_fact(specks == 6,
            "the six acyclic specks stay single ( the "
            "litharge soaks the cupel )",
            total, failed);
  }
  {
    uintlen_t glowing{};
    for (uintlen_t cls{}; cls < a.sccs.node_count(); ++cls)
      glowing += uintlen_t(a.scc_has_cycle[cls]);
    cb_fact(glowing == 3,
            "exactly 3 classes glow ( the ring + the self + the twin )", total,
            failed);
  }

  // the drainer : the junction speck holds TWO drain edges ( to the drain
  // end + to the ring bead ) -- the condensation DAG .
  cb_fact(a.dag_of_sccs.edge_count() == 6, "the drainer carries 6 class edges",
          total, failed);
  {
    const auto junction = a.dag_of_sccs.get_row_of(5);
    bool two = std::ranges::size(junction) == 2;
    uintlen_t hits{};
    for (uintlen_t dst : junction)
      hits += uintlen_t(dst == 0) + uintlen_t(dst == 4);
    cb_fact(two && hits == 2,
            "the junction 's class drains BOTH ways ( to the drain end + to "
            "the ring bead )",
            total, failed);
  }

  // the draw order : the class list is reverse topological -- every cross
  // edge runs from a HIGHER class seat to a LOWER one , the drain end
  // sits at seat 0 + the inlet at seat 3 .
  {
    const std::vector<std::vector<uintlen_t>> rows = cb_rows();
    bool law = true;
    for (uintlen_t v{}; v < cb_specks; ++v)
      for (uintlen_t w : rows[size_t(v)]) {
        const uintlen_t cv = a.scc_indices_of_node[size_t(v)];
        const uintlen_t cw = a.scc_indices_of_node[size_t(w)];
        if (cv != cw && cv <= cw)
          law = false;
      }
    cb_fact(law,
            "the reverse-topological law : every cross edge falls one "
            "seat down the class list",
            total, failed);
  }
  cb_fact(a.scc_indices_of_node[3] == 0 && a.scc_indices_of_node[0] == 3,
          "the drain end sits at class seat 0 , the inlet at seat 3 ( the "
          "draw reads the melt backward )",
          total, failed);
  cb_fact(a.scc_indices_of_node[4] == 4 && a.scc_indices_of_node[6] == 4 &&
              a.scc_indices_of_node[10] == 8,
          "the ring bead owns seats for s04..s06 , the twin for s10+s11", total,
          failed);

  // the partial order : the draw 's own comparison -- the inlet orders
  // before the drain end .
  cb_fact(a.partial_node_order(0) < a.partial_node_order(3),
          "the partial order : the inlet orders before the drain end", total,
          failed);
  cb_fact(a.compare_fn()(0, 3),
          "compare_fn : the inlet orders before the drain end", total, failed);

  // the independent brute : the Kosaraju partition + the cross-edge dag .
  cb_fact(cb_kosaraju(cb_rows()) == cb_kernel_partition(a),
          "the brute : the Kosaraju partition == the kernel 's classes", total,
          failed);
  {
    const std::vector<std::vector<uintlen_t>> rows = cb_rows();
    std::vector<std::pair<uintlen_t, uintlen_t>> brute{};
    for (uintlen_t v{}; v < cb_specks; ++v)
      for (uintlen_t w : rows[size_t(v)]) {
        const uintlen_t cv = a.scc_indices_of_node[size_t(v)];
        const uintlen_t cw = a.scc_indices_of_node[size_t(w)];
        if (cv != cw)
          brute.emplace_back(cv, cw);
      }
    std::ranges::sort(brute);
    brute.erase(std::unique(brute.begin(), brute.end()), brute.end());
    std::vector<std::pair<uintlen_t, uintlen_t>> kernel{};
    for (uintlen_t cls{}; cls < a.dag_of_sccs.node_count(); ++cls)
      for (uintlen_t dst : a.dag_of_sccs.get_row_of(cls))
        kernel.emplace_back(cls, dst);
    std::ranges::sort(kernel);
    cb_fact(brute == kernel,
            "the brute : the raw cross edges == the condensation DAG", total,
            failed);
  }

  // the self-fuzz : LCG samples -- the Kosaraju partition + the drainer +
  // the draw-order law on every draw .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261227ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 10);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t v{}; v < n; ++v) {
        const uintlen_t outc = uintlen_t(next() % 4);
        for (uintlen_t e{}; e < outc; ++e)
          rows[size_t(v)].push_back(uintlen_t(next() % n));
        std::ranges::sort(rows[size_t(v)]);
        rows[size_t(v)].erase(
            std::unique(rows[size_t(v)].begin(), rows[size_t(v)].end()),
            rows[size_t(v)].end());
      }
      const auto g = make_basic_forest<version_t{}>(rows);
      const cb_analysis_t fuzz =
          calculate_strongly_connected_components_canon_analysis<version_t{}>(
              g);
      ++checks;
      if (cb_kosaraju(rows) != cb_kernel_partition(fuzz)) {
        ++fails;
        continue;
      }
      std::vector<std::pair<uintlen_t, uintlen_t>> brute{};
      bool law = true;
      for (uintlen_t v{}; v < n; ++v)
        for (uintlen_t w : rows[size_t(v)]) {
          const uintlen_t cv = fuzz.scc_indices_of_node[size_t(v)];
          const uintlen_t cw = fuzz.scc_indices_of_node[size_t(w)];
          if (cv != cw) {
            brute.emplace_back(cv, cw);
            if (cv <= cw)
              law = false;
          }
        }
      std::ranges::sort(brute);
      brute.erase(std::unique(brute.begin(), brute.end()), brute.end());
      std::vector<std::pair<uintlen_t, uintlen_t>> kernel{};
      for (uintlen_t cls{}; cls < fuzz.dag_of_sccs.node_count(); ++cls)
        for (uintlen_t dst : fuzz.dag_of_sccs.get_row_of(cls))
          kernel.emplace_back(cls, dst);
      std::ranges::sort(kernel);
      ++checks;
      if (brute != kernel)
        ++fails;
      ++checks;
      if (!law)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("cupelbeads: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the cupellation -- the muffle heats , the beads coalesce ,
// the litharge soaks away , the draw + the hallmark .
inline void cb_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t cb_frames = 12;

inline void tui_cupelbeads_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % cb_frames;
  const cb_analysis_t a = cb_assay();
  const uintlen_t muffle = 880 + frame * 30;
  char buf[64];

  std::snprintf(buf, sizeof(buf), "muffle %u C", unsigned(muffle));
  cb_pane("CUPELBEADS -- the assay cupel", buf, out);
  cb_pane("sample: 12 specks , 9 classes", "draw: class seat order", out);

  for (uintlen_t cls{}; cls < a.sccs.node_count(); ++cls) {
    const auto members = a.sccs.get_row_of(cls);
    std::string names{};
    for (uintlen_t m : members)
      names += "s" + std::to_string(unsigned(m)) + " ";
    if (names.size() > 20)
      names = names.substr(0, 20);
    const bool lit = frame >= 2 + cls;
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%sclass %02u %-21s",
                  cls == frame % 9 ? ">" : " ", unsigned(cls), names.c_str());
    std::snprintf(right, sizeof(right), "%s %s",
                  a.scc_has_cycle[cls] ? "BEAD " : "speck",
                  lit ? "drawn" : "in wait");
    cb_pane(left, right, out);
  }

  cb_pane("", "", out);
  {
    cb_pane("        ,--------------.  ", "the cupel in the muffle", out);
    std::string beads{};
    uintlen_t drawn{};
    for (uintlen_t cls{}; cls < a.sccs.node_count(); ++cls) {
      const bool lit = frame >= 2 + cls;
      drawn += uintlen_t(lit);
      beads += a.scc_has_cycle[cls] ? (lit ? "O" : "o") : (lit ? "." : "-");
      if (cls == 4 || cls == 8)
        beads += "  ";
    }
    std::string row2 = "       / " + beads + "      /";
    cb_pane(row2, "O = bead , . = speck", out);
    char heat[48];
    std::snprintf(heat, sizeof(heat), "heat %u C drawn %02u", unsigned(muffle),
                  unsigned(drawn));
    cb_pane("      |  the litharge soaks   |", heat, out);
    cb_pane("       `----------------'  ", "drawn classes soak", out);
  }
  cb_pane("", "", out);
  cb_pane("the draw: 3 beads + 6 specks", "drainer: 6 edges", out);
  cb_pane("the law: every cross edge", "falls one seat down", out);
  cb_pane("brute: Kosaraju == kernel", "partition + dag", out);
  cb_pane(frame >= 10 ? "the hallmark: 925 READY" : "the hallmark: warming",
          frame >= 10 ? "the assay stamps" : "the assay waits", out);

  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      cb_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_f_usage_cupelbeads(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_cupelbeads();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_cupelbeads_FILE_
