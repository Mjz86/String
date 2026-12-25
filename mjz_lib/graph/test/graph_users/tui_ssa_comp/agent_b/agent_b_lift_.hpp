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
// agent_b_lift_.hpp -- the BONUS face : update_opeartion_egare_lift +
// make_eager_lift -- the df-band join equation ( the 932fa29 ruling :
// J ( d ) = op ( d ) joined with the words on the idom-chain bands
// climbing from each arg up to ( excluding ) the word-target , the
// climb cut at the unreducible runners ) computed with the idom-tree
// MACHINERY : binary-lifting ancestor queries + a heavy-light
// decomposition whose chains back ONE iterative segment tree of
// join_op cells -- a band that the df face climbs one idom hop at a
// time ( Theta ( chain ) per band , Theta ( n * chain ) per sweep )
// becomes O ( log^2 ) segment cells : the eager re-walk (
// Theta ( subgraph ) per def , the staircase family 's Theta ( n^2 )
// provable ) drops to O ( ( n + m ) polylog ) per sweep pass , the
// words landing IDENTICALLY ( the fuzz differential vs make ( ) ) .
// the words only climb the join semilattice during the op sweeps and
// the unreducible / alias / target sets are FROZEN after the copy pass
// , so the tree machinery is built once per call and the point
// updates ride the same sweep the df face rides ( the scc-ordered
// Gauss-Seidel with the intra-scc bounded repetition ) .
#ifndef MJZ_TUI_SSA_COMP_agent_b_lift_FILE_
#define MJZ_TUI_SSA_COMP_agent_b_lift_FILE_
#include "agent_b_bits_.hpp"
#include <span>

namespace mjz::graph_ns::test_ns {

struct agent_b_lift_stats_t_ {
  std::uint64_t cells{0};    // segment-tree cells combined
  std::uint64_t queries{0};  // band queries answered
  std::uint64_t hops{0};     // idom hops a df-style one-step climb would pay
  std::uint64_t updates{0};  // words raised
  std::uint64_t passes{0};   // intra-scc passes executed
  std::uint64_t lift_anc{0}; // binary-lifting ancestor steps
};

struct agent_b_lift_ctx_t_ {
  uintlen_t n{};
  std::vector<uintlen_t> parent{};
  std::vector<uintlen_t> dep{};
  std::vector<uintlen_t> stopat{}; // hop count where a climb from v stops
  std::vector<uintlen_t> pos{};    // flat position
  std::vector<uintlen_t> head{};   // chain head
  std::vector<uintlen_t> chainpos{};
  std::vector<uintlen_t> upk{}; // (K+1) * n
  uintlen_t K{};
  std::vector<uintlen_t> tree{}; // 2 * n
  agent_b_lift_stats_t_ *st{};

  MJZ_CX_FN uintlen_t up(uintlen_t k, uintlen_t v) const noexcept {
    return upk[size_t(k * n + v)];
  }

  // the k-th idom ancestor ( capped at the tree root )
  MJZ_CX_FN uintlen_t anc(uintlen_t v, uintlen_t h) const noexcept {
    for (uintlen_t k = 0; h; ++k, h >>= 1)
      if (h & 1u) {
        if (st)
          ++st->lift_anc;
        v = up(k, v);
      }
    return v;
  }

  MJZ_CX_FN uintlen_t join2(uintlen_t a, uintlen_t b) const noexcept {
    return uintlen_t(agent_b_def_t::join_op(agent_b_op_t(a), agent_b_op_t(b)));
  }

  // the segment-tree range join [l , r) -- the identity is the alias op (
  // join ( alias , x ) = x for every live op , the band nodes are all
  // reducible-or-alias so the fold is exact )
  MJZ_CX_FN uintlen_t range_query(uintlen_t l, uintlen_t r) noexcept {
    uintlen_t res = 0b100;
    if (l >= r)
      return res;
    for (uintlen_t lo = l + n, hi = r + n; lo < hi; lo >>= 1, hi >>= 1) {
      if (lo & 1u) {
        res = join2(res, tree[size_t(lo)]);
        ++lo;
        if (st)
          ++st->cells;
      }
      if (hi & 1u) {
        --hi;
        res = join2(res, tree[size_t(hi)]);
        if (st)
          ++st->cells;
      }
    }
    return res;
  }

  // join of x , idom ( x ) , ... , cnt-1 ancestors ( cnt nodes total )
  MJZ_CX_FN uintlen_t fold_up(uintlen_t x, uintlen_t cnt) noexcept {
    uintlen_t res = 0b100;
    while (cnt) {
      const uintlen_t inchain = chainpos[size_t(x)];
      const uintlen_t take = inchain + 1 < cnt ? inchain + 1 : cnt;
      res = join2(res,
                  range_query(pos[size_t(x)] + 1 - take, pos[size_t(x)] + 1));
      cnt -= take;
      if (!cnt)
        break;
      const uintlen_t hop = parent[size_t(head[size_t(x)])];
      if (hop == head[size_t(x)])
        break; // the chain head was a tree root -- the band caps at the top
      x = hop;
    }
    return res;
  }

  // the band join for arg a of def d : the idom-chain from a up to (
  // excluding ) E* -- E* = the nearest of the word-target ( when it
  // sits on a 's chain ) , the first unreducible runner , the tree top
  // ; the def d itself never joins ( the join_frontier guard ) .
  MJZ_CX_FN uintlen_t band(uintlen_t a, uintlen_t d,
                           const agent_b_def_t &word) noexcept {
    if (st)
      ++st->queries;
    if (a >= n)
      return 0b100;
    uintlen_t h = stopat[size_t(a)];
    if (word.has_target()) {
      const uintlen_t tgt = word.target();
      if (tgt < n && tgt == a)
        return 0b100; // the target arg joins nothing
      if (tgt < n && dep[size_t(tgt)] < dep[size_t(a)]) {
        const uintlen_t delta = dep[size_t(a)] - dep[size_t(tgt)];
        if (anc(a, delta) == tgt)
          h = h < delta ? h : delta;
      }
    }
    // the df-equivalent climb length ( the bill the one-step face pays )
    if (st)
      st->hops += h;
    if (!h)
      return 0b100;
    // where does d sit on a 's up-path ?
    uintlen_t dd = uintlen_t(-1);
    if (d < n && dep[size_t(d)] <= dep[size_t(a)]) {
      const uintlen_t cand = dep[size_t(a)] - dep[size_t(d)];
      if (anc(a, cand) == d)
        dd = cand;
    }
    if (dd == uintlen_t(-1) || dd >= h)
      return fold_up(a, h);
    // the def itself is on the band : fold around it
    uintlen_t res = 0b100;
    if (dd)
      res = join2(res, fold_up(a, dd));
    if (dd + 1 < h)
      res = join2(res, fold_up(anc(a, dd + 1), h - dd - 1));
    return res;
  }

  MJZ_CX_FN void point_update(uintlen_t v, uintlen_t newop) noexcept {
    uintlen_t i = n + pos[size_t(v)];
    tree[size_t(i)] = newop;
    for (i >>= 1; i; i >>= 1)
      tree[size_t(i)] = join2(tree[size_t(2 * i)], tree[size_t(2 * i + 1)]);
  }
};

// build the lift machinery over a POST-COPY-PASS analysis ( the words '
// targets + the unreducible / alias sets are frozen then -- the sweep only
// raises the live ops ) .
inline agent_b_lift_ctx_t_
agent_b_lift_build_(agent_b_draft_t &r, agent_b_lift_stats_t_ *st) noexcept {
  agent_b_lift_ctx_t_ c{};
  c.st = st;
  const uintlen_t n = r.imidiate_dependancies_of_def.node_count();
  c.n = n;
  const std::vector<uintlen_t> idoms = agent_b_idoms_of_(r);
  c.parent.assign(size_t(n), 0);
  c.dep.assign(size_t(n), 0);
  c.stopat.assign(size_t(n), 0);
  std::vector<std::vector<uintlen_t>> kids((size_t(n)));
  std::vector<uintlen_t> bfs{};
  for (uintlen_t v = 0; v < n; ++v) {
    const uintlen_t p =
        (idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v)
            ? idoms[size_t(v)]
            : v;
    c.parent[size_t(v)] = p;
    if (p != v)
      kids[size_t(p)].push_back(v);
  }
  // my own depths ( the roots at 0 ) -- consistent internally , used for
  // the ancestor arithmetic only
  {
    std::vector<uintlen_t> queue{};
    for (uintlen_t v = 0; v < n; ++v)
      if (c.parent[size_t(v)] == v)
        queue.push_back(v);
    for (std::size_t qi = 0; qi < queue.size(); ++qi) {
      const uintlen_t v = queue[qi];
      for (const uintlen_t w : kids[size_t(v)]) {
        c.dep[size_t(w)] = c.dep[size_t(v)] + 1;
        queue.push_back(w);
      }
      bfs.push_back(v);
    }
  }
  // the climb-stop hop counts ( the unreducible cut + the tree top )
  for (const uintlen_t v : bfs) {
    const bool unr = r.analysis_of_def[size_t(v)].is_unreducible();
    c.stopat[size_t(v)] =
        unr ? uintlen_t{}
            : (c.parent[size_t(v)] == v ? uintlen_t(1)
                                        : c.stopat[size_t(c.parent[v])] + 1);
  }
  // subtree sizes + heavy children
  std::vector<uintlen_t> sub(size_t(n), 1);
  std::vector<uintlen_t> heavy(size_t(n), uintlen_t(-1));
  for (std::size_t i = bfs.size(); i-- > 0;) {
    const uintlen_t v = bfs[i];
    uintlen_t best = uintlen_t(-1);
    for (const uintlen_t w : kids[size_t(v)])
      if (best == uintlen_t(-1) || sub[size_t(best)] < sub[size_t(w)])
        best = w;
    heavy[size_t(v)] = best;
    if (best != uintlen_t(-1))
      sub[size_t(v)] += sub[size_t(best)];
  }
  // the HLD chains ( flat positions , chains contiguous , heads at roots
  // and at light children )
  c.pos.assign(size_t(n), 0);
  c.head.assign(size_t(n), 0);
  c.chainpos.assign(size_t(n), 0);
  {
    std::vector<uint8_t> done(size_t(n), 0);
    std::vector<uintlen_t> stack{};
    uintlen_t flat = 0;
    for (uintlen_t v = 0; v < n; ++v) {
      if (c.parent[size_t(v)] != v || done[size_t(v)])
        continue;
      stack.push_back(v);
      while (!stack.empty()) {
        const uintlen_t h = stack.back();
        stack.pop_back();
        if (done[size_t(h)])
          continue;
        std::vector<uintlen_t> lights{};
        uintlen_t cp = 0;
        for (uintlen_t u = h;; u = heavy[size_t(u)]) {
          c.pos[size_t(u)] = flat++;
          c.head[size_t(u)] = h;
          c.chainpos[size_t(u)] = cp++;
          done[size_t(u)] = 1;
          for (const uintlen_t w : kids[size_t(u)])
            if (w != heavy[size_t(u)])
              lights.push_back(w);
          if (heavy[size_t(u)] == uintlen_t(-1))
            break;
        }
        for (std::size_t i = lights.size(); i-- > 0;)
          stack.push_back(lights[i]);
      }
    }
  }
  // the binary-lifting ancestor table
  c.K = 0;
  while ((uintlen_t(1) << c.K) < n + 1)
    ++c.K;
  c.upk.assign(size_t((c.K + 1) * n), 0);
  for (uintlen_t v = 0; v < n; ++v)
    c.upk[size_t(v)] = c.parent[size_t(v)];
  for (uintlen_t k = 1; k <= c.K; ++k)
    for (uintlen_t v = 0; v < n; ++v)
      c.upk[size_t(k * n + v)] =
          c.upk[size_t((k - 1) * n + c.upk[size_t((k - 1) * n + v)])];
  // the segment tree over the flat order ( the leaves = the live ops )
  c.tree.assign(size_t(2 * n), 0b100);
  {
    std::vector<uintlen_t> pos2node(size_t(n), 0);
    for (uintlen_t v = 0; v < n; ++v)
      pos2node[size_t(c.pos[size_t(v)])] = v;
    for (uintlen_t i = 0; i < n; ++i)
      c.tree[size_t(n + i)] =
          uintlen_t(r.analysis_of_def[size_t(pos2node[size_t(i)])].op());
    for (uintlen_t i = n; i-- > 1;)
      c.tree[size_t(i)] =
          c.join2(c.tree[size_t(2 * i)], c.tree[size_t(2 * i + 1)]);
  }
  return c;
}

// THE FACE : update_opeartion_egare_lift -- the df-band equation , the
// idom-tree machinery , the same scc-ordered Gauss-Seidel + the intra-scc
// bounded repetition the df / dp / loop faces ride . returns the count of
// words raised this call ( 0 at the fixpoint -- the no-op valve ) .
inline uintlen_t
agent_b_update_opeartion_egare_lift(agent_b_draft_t &r,
                                    agent_b_lift_stats_t_ *st) noexcept {
  const uintlen_t sz = r.imidiate_dependancies_of_def.node_count();
  if (sz != r.analysis_of_def.size())
    return 0;
  if (!r.total_nonconst_count)
    return 0;
  agent_b_lift_ctx_t_ c = agent_b_lift_build_(r, st);
  uintlen_t count{};
  const auto &deps = r.imidiate_dependancies_of_def;
  // the local scc derivation ( the 0c26adc ruling -- no pipeline call ,
  // the consumer re-derives over the PUBLIC kernel )
  const auto sccs = agent_b_scc_of_(r);
  for (uintlen_t scc_i : sccs.sccs.node_index_range()) {
    const auto members = sccs.sccs.get_row_of(scc_i);
    for (uintlen_t pass = 0, passes = 2 * uintlen_t(members.size()) + 8;
         pass <= passes; ++pass) {
      if (st)
        ++st->passes;
      bool changed = false;
      for (const uintlen_t def : members) {
        if (def >= sz)
          continue;
        const agent_b_def_t word = r.analysis_of_def[size_t(def)];
        if (word.is_unreducible_or_alias())
          continue;
        agent_b_op_t acc = word.op();
        for (const uintlen_t arg : deps.get_row_of(def)) {
          if (arg == def)
            continue;
          const uintlen_t b = c.band(uintlen_t(arg), def, word);
          acc = agent_b_def_t::join_op(acc, agent_b_op_t(b));
        }
        if (acc != word.op()) {
          agent_b_def_t nw = word;
          nw.set_op(acc);
          r.analysis_of_def[size_t(def)] = nw;
          c.point_update(def, uintlen_t(acc));
          ++r.total_update_count;
          ++count;
          if (st)
            ++st->updates;
          changed = true;
        }
      }
      if (!changed)
        break;
    }
  }
  return count;
}

// the make face : the eager pipeline with the lift sweep at the end .
inline agent_b_draft_t
agent_b_make_eager_lift_(const std::vector<std::vector<uintlen_t>> &rows,
                         const std::vector<agent_b_def_t> &seeds,
                         agent_b_lift_stats_t_ *st = nullptr) noexcept {
  const auto args = make_basic_forest<version_t{}>(rows);
  agent_b_draft_t ret{};
  ret.imidiate_dependancies_of_def =
      make_basic_forest<version_t{}>(args.range());
  ret.analysis_of_def.assign(seeds.begin(), seeds.end());
  // the retired scc pipeline call dropped with the depth-only round --
  // update_all_copy_targets derives the idoms it needs on its own
  ret.update_all_copy_targets();
  agent_b_update_opeartion_egare_lift(ret, st);
  return ret;
}

// ------------------------------------------------- the staircase family --
// the lower-bound exhibit : one impure head , a handle chain of live one-arg
// defs , and rungs X_i = f ( H_1 , H_i ) . every entry-path to X_i passes
// H_1 so the word-target of X_i is H_1 while the eager walk still descends
// the whole handle below it -- Theta ( i ) hops per rung , Theta ( m^2 )
// per eager sweep ( the proof in complexity_bonus.md ) . the df face pays
// the same one-step climbs ; the lift answers each band in O ( log^2 )
// cells .
inline agent_b_draw_t_ agent_b_staircase_(uintlen_t m) noexcept {
  agent_b_draw_t_ out{};
  if (m < 2)
    m = 2;
  const uintlen_t n = 1 + (m - 1) + m;
  out.acyclic = true;
  out.rows.assign(size_t(n), {});
  out.seeds.assign(size_t(n), agent_b_def_t{});
  out.seeds[0] = agent_b_def_t::make_impure();
  for (uintlen_t i = 1; i < m; ++i) {
    out.rows[size_t(i)] = {i - 1};
    out.seeds[size_t(i)] = (i & 1) ? agent_b_def_t::make_args_only_added()
                                   : agent_b_def_t::make_args_mult_by_consts();
  }
  for (uintlen_t j = 0; j < m; ++j) {
    out.rows[size_t(m + j)] = {1, 1 + j < m ? 1 + j : 1};
    out.seeds[size_t(m + j)] = (j & 1) ? agent_b_def_t::make_select_merge()
                                       : agent_b_def_t::make_polynomial();
  }
  return out;
}

// the honest eager-walk replica ( for the BILL only ) : counts the pushes
// the canonical update_opeartion_egare sweep would pay on these words --
// the same worklist , the same diving_min floor , the same unreducible
// descent cut .
inline uint64_t agent_b_eager_hops_(agent_b_draft_t &r) noexcept {
  uint64_t hops = 0;
  const uintlen_t n = r.imidiate_dependancies_of_def.node_count();
  const std::span<uintlen_t> kdepth = r.dominance_depth();
  std::vector<uint8_t> mark(size_t(n), 0);
  for (uintlen_t def = 0; def < n; ++def) {
    const agent_b_def_t word = r.analysis_of_def[size_t(def)];
    if (word.is_unreducible_or_alias())
      continue;
    uintlen_t diving = 0;
    if (word.has_target() && word.target() < n)
      diving = kdepth[size_t(word.target())];
    std::vector<uintlen_t> wl{def};
    std::fill(mark.begin(), mark.end(), 0);
    mark[size_t(def)] = 1;
    while (!wl.empty()) {
      const uintlen_t v = wl.back();
      wl.pop_back();
      ++hops;
      for (const uintlen_t dep : r.imidiate_dependancies_of_def.get_row_of(v)) {
        if (dep >= n || mark[size_t(dep)])
          continue;
        if (r.analysis_of_def[size_t(dep)].is_unreducible())
          continue;
        if (kdepth[size_t(dep)] <= diving)
          continue;
        mark[size_t(dep)] = 1;
        wl.push_back(dep);
      }
    }
  }
  return hops;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_SSA_COMP_agent_b_lift_FILE_
