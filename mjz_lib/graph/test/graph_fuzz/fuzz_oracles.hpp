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

// the reference oracles : the independent dominators ( the CHK
// fixpoint ) , the reference renaming , the scalar lazy code motion
// , the counted event of the dependency rounds , and the brute
// transitive closure shared by the scc / loop rounds .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_oracles_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_oracles_FILE_

#include "fuzz_graph_gen.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---------- independent references ( no lib code ) ----------
struct ref_dominators_t {
  std::vector<uintlen_t> idom{};
  std::vector<uintlen_t> order{};
  uintlen_t root{};

  ref_dominators_t(const std::vector<std::vector<uintlen_t>> &succs,
                   const std::vector<uintlen_t> &entries) {
    const uintlen_t n = uintlen_t(succs.size());
    root = n;
    std::vector<std::vector<uintlen_t>> ext(succs);
    ext.push_back(entries);
    // reverse postorder from the virtual root
    std::vector<uintlen_t> post{};
    std::vector<uint8_t> visited(n + 1, 0);
    std::vector<std::pair<uintlen_t, uintlen_t>> frame{{root, 0}};
    visited[root] = 1;
    while (!frame.empty()) {
      auto &[node, i] = frame.back();
      if (i < ext[size_t(node)].size()) {
        const uintlen_t next = ext[size_t(node)][size_t(i++)];
        if (next <= n && !visited[next]) {
          visited[next] = 1;
          frame.emplace_back(next, 0);
        }
      } else {
        post.push_back(node);
        frame.pop_back();
      }
    }
    order.assign(post.rbegin(), post.rend());
    idom.assign(n + 1, uintlen_t(-1));
    idom[root] = root;
    std::vector<std::vector<uintlen_t>> preds(n + 1);
    for (uintlen_t u = 0; u <= n; ++u)
      for (uintlen_t v : ext[size_t(u)])
        preds[size_t(v)].push_back(u);
    std::vector<uintlen_t> pos(n + 1, uintlen_t(-1));
    for (uintlen_t i = 0; i < order.size(); ++i)
      pos[size_t(order[i])] = i;
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t o = 0; o < order.size(); ++o) {
        const uintlen_t b = order[o];
        if (b == root)
          continue;
        uintlen_t new_idom = uintlen_t(-1);
        for (uintlen_t p : preds[size_t(b)]) {
          if (idom[size_t(p)] == uintlen_t(-1))
            continue;
          if (new_idom == uintlen_t(-1)) {
            new_idom = p;
            continue;
          }
          uintlen_t f1 = new_idom;
          uintlen_t f2 = p;
          while (f1 != f2) {
            while (pos[size_t(f1)] > pos[size_t(f2)])
              f1 = idom[size_t(f1)];
            while (pos[size_t(f2)] > pos[size_t(f1)])
              f2 = idom[size_t(f2)];
          }
          new_idom = f1;
        }
        if (new_idom != uintlen_t(-1) && idom[size_t(b)] != new_idom) {
          idom[size_t(b)] = new_idom;
          changed = true;
        }
      }
    }
  }
  bool dominates(uintlen_t a, uintlen_t b) const {
    uintlen_t runner = b;
    while (runner != uintlen_t(-1)) {
      if (runner == a)
        return true;
      if (idom[size_t(runner)] == runner)
        return false; // a root ( self idom ) : stop
      runner = idom[size_t(runner)];
    }
    return false;
  }
  bool strict_dominates(uintlen_t a, uintlen_t b) const {
    return a != b && dominates(a, b);
  }
};

// the reference renaming ( recursive dom tree walk ) .
struct ref_rename_t {
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> read_reach{};
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> phi_operand{};
  std::map<uintlen_t, uintlen_t> phi_entry{};

  void run(const pi_func_t &f, const ref_dominators_t &ref) {
    const uintlen_t n = f.node_count;
    std::vector<std::vector<uintlen_t>> children(size_t(n) + 1);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t d = ref.idom[size_t(b)];
      if (d != uintlen_t(-1) && d != b && d <= n)
        children[size_t(d)].push_back(b);
    }
    std::vector<std::vector<uintlen_t>> var_stack(size_t(f.var_count));
    std::vector<std::vector<uintlen_t>> phi_row{size_t(n)};
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        phi_row[size_t(b)].push_back(phi);
    for (uintlen_t root = 0; root < n; ++root) {
      // roots : entries hang off the virtual root ( idom == n ) , single
      // entry graphs self root ( idom == b ) .
      const uintlen_t my_idom = ref.idom[size_t(root)];
      if (my_idom != root && my_idom != ref.root)
        continue;
      std::function<void(uintlen_t)> visit = [&](uintlen_t b) noexcept {
        for (uintlen_t phi : phi_row[size_t(b)]) {
          const uintlen_t var = f.phi_var(phi);
          const uintlen_t reach = var_stack[size_t(var)].empty()
                                      ? uintlen_t(-1)
                                      : var_stack[size_t(var)].back();
          phi_entry[phi] = reach;
          var_stack[size_t(var)].push_back(f.phi_source(phi));
        }
        for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
          const pi_event_t &ev = f.events[b][e];
          if (ev.reads)
            read_reach[{b, e}] = var_stack[size_t(ev.var)].empty()
                                     ? uintlen_t(-1)
                                     : var_stack[size_t(ev.var)].back();
          if (ev.writes)
            var_stack[size_t(ev.var)].push_back(ev.source);
        }
        const auto &row = f.succs_f.range()[b];
        for (uintlen_t i = 0; i < row.size(); ++i) {
          const uintlen_t to = *(std::ranges::begin(row) + intlen_t(i));
          const uintlen_t se =
              uintlen_t(f.succs_f.basic_index_range()[b].i) + i;
          const uintlen_t pe = f.succ_to_pred[se];
          for (uintlen_t phi : phi_row[size_t(to)]) {
            const uintlen_t var = f.phi_var(phi);
            phi_operand[{phi, pe}] = var_stack[size_t(var)].empty()
                                         ? uintlen_t(-1)
                                         : var_stack[size_t(var)].back();
          }
        }
        for (uintlen_t child : children[size_t(b)])
          visit(child);
        // pop in REVERSE push order : the writes ( reversed ) then the
        // phis ( reversed ) .
        for (uintlen_t e = uintlen_t(f.events[b].size()); e-- > 0;) {
          const pi_event_t &ev = f.events[b][e];
          if (ev.writes)
            var_stack[size_t(ev.var)].pop_back();
        }
        for (uintlen_t k = phi_row[size_t(b)].size(); k-- > 0;)
          var_stack[size_t(f.phi_var(phi_row[size_t(b)][k]))].pop_back();
      };
      visit(root);
    }
  }
};

// the slow reference lazy code motion : per expression scalars , the same
// equations written out one expression at a time ( a different shape than the
// packed word rows of the kernel ) .
// MJZ_MAYBE_UNUSED : the per-seat TUs ( the 1b49d0d ask ) each include
// the whole harness but use only their own oracles -- the shared
// statics would warn -Wunused-function in every other seat 's TU .
MJZ_MAYBE_UNUSED static void
ref_lcm(const fuzz_graph_t &g, const std::vector<std::vector<uint8_t>> &antloc,
        const std::vector<std::vector<uint8_t>> &transp, uintlen_t expr_count,
        std::set<std::pair<uintlen_t, uintlen_t>> &ins,
        std::set<std::pair<uintlen_t, uintlen_t>> &del) {
  const uintlen_t n = g.n;
  std::vector<uint8_t> is_entry(n, 0);
  for (uintlen_t e : g.entries)
    is_entry[e] = 1;
  auto grid = [&](std::vector<std::vector<uint8_t>> &m) noexcept -> auto & {
    m.assign(n, std::vector<uint8_t>(expr_count, 0));
    return m;
  };
  std::vector<std::vector<uint8_t>> antin, antout, avin, avout, earliest,
      laterin, laterout, insert, finalin, finalout;
  grid(antin), grid(antout), grid(avin), grid(avout), grid(earliest),
      grid(laterin), grid(laterout), grid(insert), grid(finalin),
      grid(finalout);
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e) {
      antin[b][e] = antout[b][e] = avin[b][e] = avout[b][e] = 1;
      laterin[b][e] = laterout[b][e] = 1;
      finalout[b][e] = 1; // the vacuous / optimistic init ( the kernel 's )
    }
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = n; b-- > 0;)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (!g.succs[b].empty()) {
          meet = 1;
          for (uintlen_t s : g.succs[b])
            meet &= antin[s][e];
        }
        if (antout[b][e] != meet)
          antout[b][e] = meet, changed = true;
        const uint8_t next =
            uint8_t(antloc[b][e] | (transp[b][e] & antout[b][e]));
        if (antin[b][e] != next)
          antin[b][e] = next, changed = true;
      }
  }
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (is_entry[b])
          meet = 0;
        else if (!g.preds_f.range()[b].empty()) {
          meet = 1;
          for (uintlen_t p : g.preds_f.range()[b])
            meet &= avout[p][e];
        } else
          meet = 1;
        if (avin[b][e] != meet)
          avin[b][e] = meet, changed = true;
        const uint8_t next =
            uint8_t((avin[b][e] | antloc[b][e]) & transp[b][e]);
        if (avout[b][e] != next)
          avout[b][e] = next, changed = true;
      }
  }
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e)
      earliest[b][e] = uint8_t(antin[b][e] & (1 - avin[b][e]));
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (is_entry[b])
          meet = 0;
        else if (!g.preds_f.range()[b].empty()) {
          meet = 1;
          for (uintlen_t p : g.preds_f.range()[b])
            meet &= uint8_t(earliest[p][e] | laterout[p][e]);
        } else
          meet = 1;
        if (laterin[b][e] != meet)
          laterin[b][e] = meet, changed = true;
        const uint8_t next =
            uint8_t((laterin[b][e] & transp[b][e]) | antloc[b][e]);
        if (laterout[b][e] != next)
          laterout[b][e] = next, changed = true;
      }
  }
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e)
      insert[b][e] =
          uint8_t(antin[b][e] & (1 - laterin[b][e]) & (1 - antloc[b][e]));
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (is_entry[b])
          meet = 0;
        else if (!g.preds_f.range()[b].empty()) {
          meet = 1;
          for (uintlen_t p : g.preds_f.range()[b])
            meet &= finalout[p][e];
        } else
          meet = 1;
        finalin[b][e] = uint8_t(meet | insert[b][e]);
        const uint8_t next =
            uint8_t((finalin[b][e] | antloc[b][e]) & transp[b][e]);
        if (finalout[b][e] != next)
          finalout[b][e] = next, changed = true;
      }
  }
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e) {
      if (insert[b][e])
        ins.insert({b, e});
      if (antloc[b][e] & finalin[b][e])
        del.insert({b, e});
    }
}

// the counted event : one event per passively triggered id per wave ,
// every event ignites , joins and defuses exactly once ( the event driven
// dependency graph 's accounting oracle , section s27 ) .
struct counted_event_t {
  using prev_states_t =
      previous_states_t<pi_version_v, states_ns::states_e::max_invalid_v>;
  prev_states_t sig{};
  static inline uintlen_t created = 0, ignites = 0, joins = 0, defuses = 0;
  counted_event_t(prev_states_t s, uintlen_t) noexcept : sig(s) { created++; }
  void ignite(uintlen_t) noexcept { ignites++; }
  void join(uintlen_t) noexcept { joins++; }
  void defuse(auto &self, uintlen_t) noexcept {
    defuses++;
    self.defuse(sig.id, self.resolved_state_v,
                basic_dependency_graph_flags_e::bidirectional);
  }
};

// the brute transitive closure over a CSR forest 's rows ( the
// shared oracle of the scc / loop / reach rounds ) .
// MJZ_MAYBE_UNUSED : the per-seat TUs ( the 1b49d0d ask ) each include
// the whole harness but use only their own oracles -- the shared
// statics would warn -Wunused-function in every other seat 's TU .
MJZ_MAYBE_UNUSED static std::vector<std::vector<uint8_t>>
brute_reach_closure(const traversal_result_t<pi_version_v> &forest) {
  const uintlen_t n = uintlen_t(forest.node_count());
  std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t s = 0; s < n; ++s) {
    reach[s][s] = 1;
    std::vector<uintlen_t> stack{s};
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : forest.range()[u])
        if (!reach[s][v]) {
          reach[s][v] = 1;
          stack.push_back(v);
        }
    }
  }
  return reach;
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
