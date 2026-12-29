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
#ifndef MJZ_SRC_USAGE_agent_g_stonegaze_FILE_
#define MJZ_SRC_USAGE_agent_g_stonegaze_FILE_
#include "../../../../../uintN.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../opt/census.hpp"
#include "../../../../opt/ssa_opt.hpp"

namespace mjz::graph_ns::test_ns {
using opt_ns::const_prop_const_v;
using opt_ns::const_prop_over_v;
using opt_ns::const_prop_top_v;
using opt_ns::const_prop_value_t;
using opt_ns::eliminate_dead_blocks;
using opt_ns::eliminate_dead_code;
using opt_ns::eliminate_trivial_phis;
using opt_ns::eliminate_unreachable_blocks;
using opt_ns::merge_straight_line_blocks;
using opt_ns::run_constant_propagation;

inline constexpr uintlen_t sgx_width_v = 80;
inline constexpr uintlen_t sgx_height_v = 24;
inline constexpr uintlen_t sgx_frames_v = 12;

struct sgx_board_t {
  std::string lines[sgx_height_v];
  void put(uintlen_t y, uintlen_t x, std::string_view s) noexcept {
    if (y >= sgx_height_v || x >= sgx_width_v || s.empty())
      return;
    std::string &ln = lines[y];
    if (ln.size() < x)
      ln.resize(x, ' ');
    uintlen_t n = s.size();
    if (x + n > sgx_width_v)
      n = sgx_width_v - x;
    ln.replace(x, n, s.data(), n);
  }
  std::string flatten() const noexcept {
    std::string out;
    out.reserve(sgx_height_v * (sgx_width_v + 1));
    for (uintlen_t i = 0; i < sgx_height_v; ++i) {
      std::string ln = lines[i];
      if (ln.size() > sgx_width_v)
        ln.resize(sgx_width_v);
      ln.resize(sgx_width_v, ' ');
      out += ln;
      out += '\n';
    }
    return out;
  }
};

struct sgx_facts_t {
  const char *name{};
  uintlen_t total{};
  uintlen_t failed{};
  void ck(bool ok, std::string_view desc) noexcept {
    ++total;
    if (!ok)
      ++failed;
    std::printf("%s: %.*s ... %s\n", name, int(desc.size()), desc.data(),
                ok ? "PASS" : "FAIL");
  }
};

inline uint64_t sgx_lcg_(uint64_t &state) noexcept {
  state += 0x9e3779b97f4a7c15ull;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}

/* the arena program family : a block/event/phi triple the caller fills ,
 * the kernels read . event ops : 0 = stone ( const ) , 1 = copy ,
 * 2 = add . reads are source ids or uintlen_t ( -1 ) . */
struct sgx_event_t {
  uint8_t op{};
  uint64_t k{};
  uintlen_t read{};
};

struct sgx_prog_t {
  traversal_result_t<> succs{}, preds{}, phis{};
  std::vector<uintlen_t> succ_to_pred{};
  std::vector<std::vector<sgx_event_t>> events{};
  std::vector<uintlen_t> event_begin{};
  std::vector<uintlen_t> cond{};
  std::vector<std::vector<uintlen_t>> phi_op{};
  uintlen_t source_count{};
  uintlen_t phi_count{};
  uintlen_t entry{};

  uintlen_t total_sources() const noexcept { return source_count + phi_count; }
  uintlen_t source_of(uintlen_t block, uintlen_t event) const noexcept {
    return event_begin[block] + event;
  }
};

inline const_prop_value_t sgx_meet_(const const_prop_value_t &a,
                                    const const_prop_value_t &b) noexcept {
  if (a.kind == const_prop_top_v)
    return b;
  if (b.kind == const_prop_top_v)
    return a;
  if (a.kind == const_prop_const_v && b.kind == const_prop_const_v &&
      a.value == b.value)
    return a;
  return const_prop_value_t{const_prop_over_v, 0};
}

inline const_prop_value_t sgx_eval_event_(const sgx_event_t &e,
                                          const_prop_value_t read) noexcept {
  if (e.op == 0)
    return const_prop_value_t{const_prop_const_v, e.k};
  if (e.op == 1)
    return read;
  if (read.kind == const_prop_const_v)
    return const_prop_value_t{const_prop_const_v, read.value + e.k};
  if (read.kind == const_prop_top_v)
    return const_prop_value_t{const_prop_top_v, 0};
  return const_prop_value_t{const_prop_over_v, 0};
}

template <class V>
inline uintlen_t sgx_branch_mask_(const sgx_prog_t &p, uintlen_t b,
                                  V &&value_of_source) noexcept {
  const uintlen_t verdict = p.cond[b];
  if (verdict == uintlen_t(-1))
    return ~uintlen_t(0);
  const const_prop_value_t v = value_of_source(verdict);
  if (v.kind == const_prop_top_v)
    return 0;
  if (v.kind == const_prop_over_v)
    return ~uintlen_t(0);
  const uintlen_t doors = uintlen_t(std::ranges::size(p.succs.range()[b]));
  if (!doors)
    return 0;
  return uintlen_t(1) << (v.value % doors);
}

inline void sgx_run_prop_(const sgx_prog_t &p,
                          std::vector<const_prop_value_t> &values,
                          std::vector<char> &block_exec,
                          std::vector<char> &edge_exec) noexcept {
  values.assign(p.total_sources(), const_prop_value_t{});
  block_exec.assign(p.succs.node_count(), 0);
  edge_exec.assign(p.succs.edge_count(), 0);
  run_constant_propagation<version_t{}>(
      p.succs, p.preds, p.succ_to_pred, p.phis, p.events, p.source_count,
      std::vector<uintlen_t>{p.entry},
      [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
        return p.source_of(b, e);
      },
      [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
        return p.events[b][e].read;
      },
      [&](uintlen_t phi, bi_edge_id_t<version_t{}> edge) noexcept -> uintlen_t {
        return p.phi_op[phi][edge.pred_index];
      },
      [&](uintlen_t b, uintlen_t e, uintlen_t,
          const_prop_value_t read) noexcept -> const_prop_value_t {
        return sgx_eval_event_(p.events[b][e], read);
      },
      [&](uintlen_t b, auto &&value_of_source) noexcept -> uintlen_t {
        return sgx_branch_mask_(p, b, value_of_source);
      },
      [&](uintlen_t s, const_prop_value_t v) noexcept { values[s] = v; },
      [&](uintlen_t b, bool x) noexcept { block_exec[b] = char(x); },
      [&](bi_edge_id_t<version_t{}> edge, bool x) noexcept {
        edge_exec[edge.succ_index] = char(x);
      });
}

/* the brute oracle : the same equations drained by naive full sweeps . */
inline void sgx_mirror_(const sgx_prog_t &p,
                        std::vector<const_prop_value_t> &values,
                        std::vector<char> &block_exec,
                        std::vector<char> &edge_exec) noexcept {
  const uintlen_t n = p.succs.node_count();
  values.assign(p.total_sources(), const_prop_value_t{});
  block_exec.assign(n, 0);
  edge_exec.assign(p.succs.edge_count(), 0);
  block_exec[p.entry] = 1;
  std::vector<uintlen_t> pred_to_succ(p.succ_to_pred.size(), 0);
  for (uintlen_t se = 0; se < p.succ_to_pred.size(); ++se)
    pred_to_succ[p.succ_to_pred[se]] = se;
  auto value_of = [&](uintlen_t s) noexcept { return values[s]; };
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b) {
      if (!block_exec[b])
        continue;
      const uintlen_t ev_n = uintlen_t(p.events[b].size());
      for (uintlen_t e = 0; e < ev_n; ++e) {
        const sgx_event_t &ev = p.events[b][e];
        const_prop_value_t read =
            ev.read == uintlen_t(-1) ? const_prop_value_t{} : values[ev.read];
        const const_prop_value_t nv = sgx_eval_event_(ev, read);
        const uintlen_t s = p.source_of(b, e);
        if (!(nv == values[s])) {
          values[s] = nv;
          changed = true;
        }
      }
      const uintlen_t mask = sgx_branch_mask_(p, b, value_of);
      uintlen_t pos = 0;
      for (auto eid : p.succs.edge_range()[b]) {
        if (((mask >> pos) & 1u) && !edge_exec[eid.index]) {
          edge_exec[eid.index] = 1;
          changed = true;
          if (!block_exec[eid.to]) {
            block_exec[eid.to] = 1;
            changed = true;
          }
        }
        ++pos;
      }
    }
    for (uintlen_t b = 0; b < n; ++b) {
      for (uintlen_t phi : p.phis.index_range()[b]) {
        const_prop_value_t nv{};
        bool any = false;
        for (uintlen_t pe : p.preds.index_range()[b]) {
          if (!edge_exec[pred_to_succ[pe]])
            continue;
          const uintlen_t op = p.phi_op[phi][pe];
          if (op == uintlen_t(-1))
            continue;
          nv = any ? sgx_meet_(nv, values[op]) : values[op];
          any = true;
        }
        if (any && !(nv == values[p.source_count + phi])) {
          values[p.source_count + phi] = nv;
          changed = true;
        }
      }
    }
  }
}

/* the hand-built arena : six chambers , eight passages , one loop ,
 * one sealed vault , three wardens , three phis . */
inline sgx_prog_t sgx_arena_() noexcept {
  sgx_prog_t p;
  p.entry = 0;
  p.succs = make_basic_forest(std::vector<std::vector<uintlen_t>>{
      {1, 2}, {2}, {3, 5}, {4}, {2, 5}, {}});
  auto inv = p.succs.make_inv_bij(6, false);
  p.preds = inv.first;
  p.succ_to_pred = inv.second;
  p.events.assign(6, {});
  p.events[0] = std::vector<sgx_event_t>{
      {0, 0, uintlen_t(-1)}, {0, 7, uintlen_t(-1)}, {0, 1, uintlen_t(-1)}};
  p.events[1] = std::vector<sgx_event_t>{{0, 99, uintlen_t(-1)}, {1, 0, 0}};
  p.events[2] = std::vector<sgx_event_t>{{1, 0, 15}, {1, 0, 15}, {1, 0, 16}};
  p.events[3] = std::vector<sgx_event_t>{{2, 1, 15}, {1, 0, 1}, {2, 5, 8}};
  p.events[4] = std::vector<sgx_event_t>{{2, 2, 9}, {1, 0, 15}};
  p.events[5] = std::vector<sgx_event_t>{{1, 0, 17}, {0, 13, uintlen_t(-1)}};
  p.event_begin.assign(7, 0);
  for (uintlen_t b = 0; b < 6; ++b)
    p.event_begin[b + 1] = p.event_begin[b] + uintlen_t(p.events[b].size());
  p.source_count = p.event_begin[6];
  p.phis = make_basic_forest(
      std::vector<std::vector<uintlen_t>>{{}, {}, {0, 1}, {}, {}, {2}});
  p.phi_count = 3;
  p.cond.assign(6, uintlen_t(-1));
  p.cond[0] = 2;
  p.cond[2] = 6;
  p.cond[4] = 12;
  p.phi_op.assign(3,
                  std::vector<uintlen_t>(p.preds.edge_count(), uintlen_t(-1)));
  for (uintlen_t pe : p.preds.index_range()[2]) {
    const uintlen_t from = p.preds.edges[pe];
    p.phi_op[0][pe] = from == 0 ? 0u : (from == 1 ? 3u : 8u);
    p.phi_op[1][pe] = 1;
  }
  for (uintlen_t pe : p.preds.index_range()[5]) {
    const uintlen_t from = p.preds.edges[pe];
    p.phi_op[2][pe] = from == 2 ? 1u : 11u;
  }
  return p;
}

/* one concrete walk . strict walks take the door the verdict points at
 * and every sealed door is a fail ; loose walks take lottery doors and
 * only fully executable walks are graded . */
inline void sgx_walk_(const sgx_prog_t &p, uint64_t &rng, bool strict,
                      const std::vector<const_prop_value_t> &values,
                      const std::vector<char> &block_exec,
                      const std::vector<char> &edge_exec, uintlen_t &checks,
                      uintlen_t &fails) noexcept {
  const uintlen_t total = p.total_sources();
  std::vector<uint64_t> cval(total, 0);
  std::vector<char> cdef(total, 0);
  uintlen_t cur = p.entry;
  uintlen_t entered = uintlen_t(-1);
  bool live = true;
  for (uintlen_t step = 0; step < 48 && cur != uintlen_t(-1); ++step) {
    ++checks;
    if (!block_exec[cur]) {
      if (strict)
        ++fails;
      live = false;
    }
    for (uintlen_t phi : p.phis.index_range()[cur]) {
      const uintlen_t src = p.source_count + phi;
      if (entered != uintlen_t(-1)) {
        const uintlen_t pe = p.succ_to_pred[entered];
        const uintlen_t op = p.phi_op[phi][pe];
        cval[src] = cval[op];
        cdef[src] = cdef[op];
      }
      if (live && cdef[src] && values[src].kind == const_prop_const_v) {
        ++checks;
        if (cval[src] != values[src].value)
          ++fails;
      }
    }
    const uintlen_t ev_n = uintlen_t(p.events[cur].size());
    for (uintlen_t e = 0; e < ev_n; ++e) {
      const sgx_event_t &ev = p.events[cur][e];
      const uintlen_t src = p.source_of(cur, e);
      uint64_t v = 0;
      if (ev.op == 0) {
        v = ev.k;
        cdef[src] = 1;
      } else {
        v = ev.op == 1 ? cval[ev.read] : cval[ev.read] + ev.k;
        cdef[src] = cdef[ev.read];
      }
      cval[src] = v;
      if (live && cdef[src] && values[src].kind == const_prop_const_v) {
        ++checks;
        if (cval[src] != values[src].value)
          ++fails;
      }
    }
    const uintlen_t doors = uintlen_t(std::ranges::size(p.succs.range()[cur]));
    if (!doors)
      break;
    uintlen_t door = 0;
    if (strict) {
      const uintlen_t verdict = p.cond[cur];
      if (verdict != uintlen_t(-1) && !cdef[verdict])
        break; /* the concrete verdict is undefined: ub, ungradeable */
      door = verdict == uintlen_t(-1) ? 0u : uintlen_t(cval[verdict] % doors);
    } else {
      door = uintlen_t(sgx_lcg_(rng) % doors);
    }
    uintlen_t pos = 0;
    uintlen_t taken = uintlen_t(-1);
    for (auto eid : p.succs.edge_range()[cur]) {
      if (pos == door) {
        taken = eid.index;
        cur = eid.to;
        break;
      }
      ++pos;
    }
    if (taken == uintlen_t(-1))
      break;
    ++checks;
    if (!edge_exec[taken]) {
      if (strict)
        ++fails;
      live = false;
    }
    entered = taken;
  }
}

/* the door discipline : a stone verdict keeps exactly its door open ,
 * smoke opens every door , a veiled verdict keeps them all shut . */
inline void sgx_check_doors_(const sgx_prog_t &p,
                             const std::vector<const_prop_value_t> &values,
                             const std::vector<char> &block_exec,
                             const std::vector<char> &edge_exec,
                             uintlen_t &checks, uintlen_t &fails) noexcept {
  const uintlen_t n = p.succs.node_count();
  for (uintlen_t b = 0; b < n; ++b) {
    const uintlen_t doors = uintlen_t(std::ranges::size(p.succs.range()[b]));
    if (!doors)
      continue;
    uintlen_t want = 0;
    if (block_exec[b]) {
      const uintlen_t verdict = p.cond[b];
      if (verdict == uintlen_t(-1)) {
        want = (uintlen_t(1) << doors) - 1;
      } else {
        const const_prop_value_t v = values[verdict];
        if (v.kind == const_prop_over_v)
          want = (uintlen_t(1) << doors) - 1;
        else if (v.kind == const_prop_const_v)
          want = uintlen_t(1) << (v.value % doors);
      }
    }
    uintlen_t pos = 0;
    for (auto eid : p.succs.edge_range()[b]) {
      ++checks;
      const bool open = ((want >> pos) & 1u) != 0;
      if (open != (edge_exec[eid.index] != 0))
        ++fails;
      ++pos;
    }
  }
}

/* the brute mark-sweep for the DCE differential . */
inline void sgx_dce_brute_(const sgx_prog_t &p,
                           const std::vector<char> &observable,
                           std::vector<char> &live_event,
                           std::vector<char> &live_phi) noexcept {
  const uintlen_t n = p.succs.node_count();
  const uintlen_t ev_total = p.event_begin[n];
  const uintlen_t total = p.total_sources();
  std::vector<uintlen_t> definer(total, uintlen_t(-1));
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < p.events[b].size(); ++e)
      definer[p.source_of(b, e)] = (p.source_of(b, e) << 1) | 1;
  for (uintlen_t phi = 0; phi < p.phi_count; ++phi)
    definer[p.source_count + phi] = phi << 1;
  live_event.assign(ev_total, 0);
  live_phi.assign(p.phi_count, 0);
  std::vector<char> live_source(total, 0);
  std::vector<uintlen_t> work;
  auto mark_source = [&](uintlen_t s) noexcept {
    if (live_source[s])
      return;
    live_source[s] = 1;
    work.push_back(s);
  };
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < p.events[b].size(); ++e) {
      if (!observable[p.source_of(b, e)])
        continue;
      live_event[p.source_of(b, e)] = 1;
      const uintlen_t r = p.events[b][e].read;
      if (r != uintlen_t(-1))
        mark_source(r);
    }
  while (!work.empty()) {
    const uintlen_t s = work.back();
    work.pop_back();
    const uintlen_t def = definer[s];
    if (def == uintlen_t(-1))
      continue;
    if (def & 1) {
      const uintlen_t ord = def >> 1;
      if (live_event[ord])
        continue;
      live_event[ord] = 1;
      uintlen_t b = 0;
      while (b + 1 < n && p.event_begin[b + 1] <= ord)
        ++b;
      const uintlen_t e = ord - p.event_begin[b];
      const uintlen_t r = p.events[b][e].read;
      if (r != uintlen_t(-1))
        mark_source(r);
    } else {
      const uintlen_t phi = def >> 1;
      if (live_phi[phi])
        continue;
      live_phi[phi] = 1;
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t row_phi : p.phis.index_range()[b])
          if (row_phi == phi)
            for (uintlen_t pe : p.preds.index_range()[b]) {
              const uintlen_t op = p.phi_op[phi][pe];
              if (op != uintlen_t(-1))
                mark_source(op);
            }
    }
  }
}

/* the trivial-phi brute : pick the single foreign operand ( or all-self )
 * , then resolve chains by bounded iteration -- cycles land on undefined . */
inline void sgx_trivial_brute_(const sgx_prog_t &p, uintlen_t &triv_n,
                               std::vector<uintlen_t> &rep) noexcept {
  const uintlen_t n = p.succs.node_count();
  rep.assign(p.phi_count, uintlen_t(-2));
  triv_n = 0;
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t phi : p.phis.index_range()[b]) {
      const uintlen_t self = p.source_count + phi;
      uintlen_t pick = uintlen_t(-2);
      for (uintlen_t pe : p.preds.index_range()[b]) {
        const uintlen_t op = p.phi_op[phi][pe];
        if (op == uintlen_t(-1) || op == self)
          continue;
        if (pick == uintlen_t(-2))
          pick = op;
        else if (pick != op)
          pick = uintlen_t(-3);
      }
      if (pick == uintlen_t(-2))
        pick = uintlen_t(-1);
      if (pick != uintlen_t(-3)) {
        rep[phi] = pick;
        ++triv_n;
      }
    }
  for (uintlen_t it = 0; it <= p.phi_count; ++it)
    for (uintlen_t phi = 0; phi < p.phi_count; ++phi) {
      if (rep[phi] == uintlen_t(-2) || rep[phi] == uintlen_t(-1) ||
          rep[phi] < p.source_count)
        continue;
      const uintlen_t next_phi = rep[phi] - p.source_count;
      if (rep[next_phi] == uintlen_t(-2))
        rep[phi] = uintlen_t(-1);
      else
        rep[phi] = rep[next_phi];
    }
  for (uintlen_t phi = 0; phi < p.phi_count; ++phi)
    if (rep[phi] != uintlen_t(-2) && rep[phi] >= p.source_count)
      rep[phi] = uintlen_t(-1);
}

inline int run_stonegaze() noexcept {
  sgx_facts_t f{"stonegaze", 0, 0};
  sgx_prog_t p = sgx_arena_();
  std::vector<const_prop_value_t> values;
  std::vector<char> block_exec, edge_exec;
  sgx_run_prop_(p, values, block_exec, edge_exec);

  f.ck(p.succs.node_count() == 6 && p.succs.edge_count() == 8,
       "the arena keeps six chambers on eight passages");
  f.ck(p.source_count == 15 && p.phi_count == 3 && p.total_sources() == 18,
       "fifteen summons and three phis make eighteen lattice seats");
  f.ck(p.cond[0] == 2 && p.cond[2] == 6 && p.cond[4] == 12 &&
           p.cond[1] == uintlen_t(-1) && p.cond[3] == uintlen_t(-1) &&
           p.cond[5] == uintlen_t(-1),
       "three wardens keep verdicts: the gate, the carousel, the latch");
  f.ck(values[2].kind == const_prop_const_v && values[2].value == 1,
       "the gate's verdict settles to stone: 1");
  f.ck(values[0].kind == const_prop_const_v && values[0].value == 0 &&
           values[1].kind == const_prop_const_v && values[1].value == 7,
       "the seed counter and the lucky seven open as stone 0 and 7");
  f.ck(values[3].kind == const_prop_top_v && values[4].kind == const_prop_top_v,
       "the vault's hoard and its mirror stay veiled: lattice top forever");
  f.ck(values[15].kind == const_prop_over_v,
       "the carousel counter escapes as smoke: meet(0 seed, 1 tick) = over");
  f.ck(values[8].kind == const_prop_over_v,
       "the tick churns smoke once its feed does");
  f.ck(values[9].kind == const_prop_const_v && values[9].value == 7,
       "the lucky seven rides every lap unchanged");
  f.ck(values[10].kind == const_prop_over_v,
       "the ornament melts: it adds five to smoke");
  f.ck(values[11].kind == const_prop_const_v && values[11].value == 9,
       "the latch claims nine: seven plus two");
  f.ck(values[12].kind == const_prop_over_v,
       "the latch warden copies the counter and turns to smoke");
  f.ck(values[16].kind == const_prop_const_v && values[16].value == 7,
       "the mirror mimic petrifies: every mirror shows the same seven");
  f.ck(values[7].kind == const_prop_const_v && values[7].value == 7,
       "the mimic watcher reads the seven");
  f.ck(values[17].kind == const_prop_over_v,
       "the trophy claim meets seven and nine and turns to smoke");
  f.ck(values[13].kind == const_prop_over_v &&
           values[14].kind == const_prop_const_v && values[14].value == 13,
       "the witnessed escape is smoke; the engraved seal is stone 13");
  f.ck(values[5].kind == const_prop_over_v &&
           values[6].kind == const_prop_over_v,
       "the ringmaster echo and the carousel warden escape with the counter");
  uintlen_t stones = 0, smoke = 0, veiled = 0;
  for (const const_prop_value_t &v : values) {
    if (v.kind == const_prop_const_v)
      ++stones;
    else if (v.kind == const_prop_over_v)
      ++smoke;
    else
      ++veiled;
  }
  f.ck(stones == 8 && smoke == 8 && veiled == 2,
       "the tally: eight statues, eight smoke wisps, two veiled");
  bool lit[6] = {};
  for (uintlen_t b = 0; b < 6; ++b)
    lit[b] = block_exec[b] != 0;
  f.ck(lit[0] && lit[2] && lit[3] && lit[4] && lit[5] && !lit[1],
       "five chambers run; only the sealed vault stays dark");
  bool open_edge[8] = {};
  for (uintlen_t se = 0; se < 8; ++se)
    open_edge[se] = edge_exec[se] != 0;
  f.ck(!open_edge[0] && open_edge[1] && !open_edge[2] && open_edge[3] &&
           open_edge[4] && open_edge[5] && open_edge[6] && open_edge[7],
       "the two sealed passages are exactly the gate's left door and the "
       "vault's exit");
  f.ck(!open_edge[0] && open_edge[1],
       "a stone verdict opens exactly one door: 1 % 2 = the right door");
  f.ck(open_edge[3] && open_edge[4] && open_edge[6] && open_edge[7],
       "the smoke wardens open every door: edge masks only ever widen");

  std::vector<const_prop_value_t> mvalues;
  std::vector<char> mblock, medge;
  sgx_mirror_(p, mvalues, mblock, medge);
  bool agree = mvalues == values;
  for (uintlen_t b = 0; b < 6; ++b)
    agree = agree && (mblock[b] == block_exec[b]);
  for (uintlen_t se = 0; se < 8; ++se)
    agree = agree && (medge[se] == edge_exec[se]);
  f.ck(agree, "the naive sweep oracle agrees on all eighteen seats, all doors");

  uintlen_t dce_dead = 0;
  std::vector<uintlen_t> live_events;
  std::vector<uintlen_t> dead_events, dead_phis;
  auto is_observable = [&](uintlen_t b, uintlen_t e) noexcept {
    const uintlen_t s = p.source_of(b, e);
    return s == p.cond[b] || b == 5;
  };
  dce_dead = eliminate_dead_code<version_t{}>(
      p.succs, p.preds, p.phis, p.events, p.source_count, is_observable,
      [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
        return p.events[b][e].read;
      },
      [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
        return p.source_of(b, e);
      },
      [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
        return p.phi_op[phi][pe];
      },
      [&](uintlen_t b, uintlen_t e) noexcept {
        dead_events.push_back(p.source_of(b, e));
      },
      [&](uintlen_t, uintlen_t, uintlen_t var) noexcept {
        dead_phis.push_back(var);
      },
      [&](uintlen_t b, uintlen_t e) noexcept {
        live_events.push_back(p.source_of(b, e));
      });
  f.ck(dce_dead == 5,
       "the custodian sweeps five seats: four statues and one mirror phi");
  f.ck(dead_events == std::vector<uintlen_t>{4, 5, 7, 10},
       "the swept four: the vault mirror, the ringmaster echo, the mimic "
       "watcher, the ornament");
  f.ck(dead_phis == std::vector<uintlen_t>{1},
       "the one dead phi is the mimic: its only watcher was swept");
  f.ck(live_events.size() == 11,
       "eleven seats stay: three wardens, two trophies and the feed chain");
  bool hoard_kept = false;
  for (uintlen_t e : live_events)
    hoard_kept = hoard_kept || e == 3;
  f.ck(hoard_kept,
       "THE QUIRK: the sealed vault's hoard keeps its seat -- the carousel "
       "phi names it as an operand and the sweep serves every operand");

  uintlen_t triv_n = 0;
  std::vector<std::array<uintlen_t, 4>> triv;
  triv_n = eliminate_trivial_phis<version_t{}>(
      p.preds, p.phis, p.source_count,
      [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
        return p.phi_op[phi][pe];
      },
      [&](uintlen_t block, uintlen_t phi, uintlen_t var,
          uintlen_t replacement) noexcept {
        triv.push_back({block, phi, var, replacement});
      });
  f.ck(triv_n == 1 && triv.size() == 1 &&
           triv[0] == std::array<uintlen_t, 4>{2, 1, 1, 1},
       "one trivial phi: the mimic at chamber 2 collapses back to the seven");

  auto idoms = calculate_dominators_from_entry(uintlen_t(0), p.succs, p.preds);
  f.ck(idoms == std::vector<uintlen_t>{0, 0, 0, 2, 3, 2},
       "the ladders ignore the verdict: the vault still hangs from the gate "
       "(its one pred), the hall from the carousel");

  uintlen_t kept_edges = 0;
  auto [swept, new_to_old] = eliminate_unreachable_blocks(
      p.succs, std::vector<uintlen_t>{0},
      [&](edge_id_t<>, edge_id_t<>) noexcept { ++kept_edges; });
  f.ck(swept.node_count() == 6 && swept.edge_count() == 8 && kept_edges == 8 &&
           new_to_old == std::vector<uintlen_t>{0, 1, 2, 3, 4, 5},
       "the unreachable sweep evicts NOBODY: the sealed door still hangs on "
       "its hinges, so every chamber is reachable as a passage");

  uintlen_t torn_drops = 0;
  traversal_result_t<> torn =
      p.succs.filter_edges([&](edge_id_t<> e, uintlen_t) noexcept {
        if (e.from == 0 && e.to == 1) {
          ++torn_drops;
          return false;
        }
        return true;
      });
  f.ck(torn.node_count() == 6 && torn.edge_count() == 7 && torn_drops == 1,
       "tear the sealed door off its hinges: one filter_edges pass drops "
       "passage 0->1");

  uintlen_t torn_kept = 0;
  auto [torn_swept, torn_n2o] = eliminate_unreachable_blocks(
      torn, std::vector<uintlen_t>{0},
      [&](edge_id_t<>, edge_id_t<>) noexcept { ++torn_kept; });
  f.ck(torn_swept.node_count() == 5 && torn_swept.edge_count() == 6 &&
           torn_kept == 6 && torn_n2o == std::vector<uintlen_t>{0, 2, 3, 4, 5},
       "with the door gone the unreachable sweep finally evicts the vault "
       "and its dead passage");
  std::vector<uintlen_t> torn_old_to_new(6, uintlen_t(-1));
  for (uintlen_t i = 0; i < torn_n2o.size(); ++i)
    if (torn_n2o[i] != uintlen_t(-1))
      torn_old_to_new[torn_n2o[i]] = i;
  f.ck(torn_old_to_new == std::vector<uintlen_t>{0, uintlen_t(-1), 1, 2, 3, 4},
       "the old-to-new map keeps a hole exactly where the vault stood "
       "(built by hand: the compress map is no same-space bijection)");
  std::vector<uintlen_t> swept_row3(torn_swept.range()[3].begin(),
                                    torn_swept.range()[3].end());
  f.ck(swept_row3 == std::vector<uintlen_t>{1, 4},
       "after the torn-door sweep the latch's chamber owns both its doors");

  auto [standing, stand_old] = eliminate_dead_blocks(
      p.succs, std::vector<uintlen_t>{0},
      [&](uintlen_t b) noexcept {
        return b == 0 || b == 2 || b == 4 || b == 5;
      },
      [](edge_id_t<>, edge_id_t<>) noexcept {});
  f.ck(standing.node_count() == 6 && standing.edge_count() == 8 &&
           stand_old == std::vector<uintlen_t>{0, 1, 2, 3, 4, 5},
       "the dead-block sweep also evicts nobody while the door stands: every "
       "non-entry chamber still has a standing pred");
  auto [torn_standing, torn_stand_old] = eliminate_dead_blocks(
      torn, std::vector<uintlen_t>{0},
      [&](uintlen_t b) noexcept {
        return b == 0 || b == 2 || b == 4 || b == 5;
      },
      [](edge_id_t<>, edge_id_t<>) noexcept {});
  f.ck(torn_standing.node_count() == 5 && torn_standing.edge_count() == 6 &&
           torn_stand_old == std::vector<uintlen_t>{0, 2, 3, 4, 5},
       "with the door gone the dead-block sweep evicts the vault too: no "
       "pred stands anymore");

  uintlen_t merges = 0;
  uintlen_t block_map[6] = {};
  auto welded = merge_straight_line_blocks(
      p.succs, std::vector<uintlen_t>{0},
      [](uintlen_t, uintlen_t) noexcept { return true; },
      [&](uintlen_t child, uintlen_t root) noexcept {
        ++merges;
        (void)child;
        (void)root;
      },
      [&](uintlen_t block, uintlen_t nb) noexcept { block_map[block] = nb; });
  f.ck(merges == 1 && block_map[4] == 3 && block_map[5] == 4,
       "the straight-line weld: the latch merges into the tick's chamber");
  f.ck(welded.node_count() == 5 && welded.edge_count() == 7,
       "the weld leaves five chambers on seven passages");
  std::vector<uintlen_t> weld_row3(welded.range()[3].begin(),
                                   welded.range()[3].end());
  f.ck(weld_row3 == std::vector<uintlen_t>{2, 5},
       "the welded row inherits both latch doors, spoken in OLD ids");
  f.ck(!welded.is_graph(),
       "the weld's rows speak old ids until every target rides the block "
       "map: is_graph answers false here");

  std::vector<std::pair<uintlen_t, uintlen_t>> sites;
  for (uintlen_t b = 0; b < 6; ++b)
    sites.push_back({p.event_begin[b], p.event_begin[b + 1]});
  std::vector<uintlen_t> def_of_site{0, 1, 2, 3,  4,  5,  6, 7,
                                     0, 8, 9, 10, 11, 12, 13};
  std::vector<uintlen_t> const_of_site{1, 1, 1, 1, 0, 0, 0, 0,
                                       0, 0, 0, 0, 0, 0, 1};
  std::vector<uintlen_t> value_of_site{0, 7, 1, 99, 0, 0, 0, 0,
                                       0, 0, 0, 0,  0, 0, 13};
  auto census = opt_ns::calculate_census_tables<version_t{}>(
      sites, def_of_site, const_of_site, value_of_site, 14);
  f.ck(census.def_site[0] == 8 && census.def_block[0] == 3 &&
           census.const_mask[0] == 0,
       "the bestiary keeps the counter's LAST summoner: the tick, not the "
       "seed, and it is no stone");
  f.ck(census.def_site[1] == 1 && census.const_mask[1] == 1 &&
           census.const_value[1] == 7 && census.def_site[3] == 3 &&
           census.const_mask[3] == 1 && census.const_value[3] == 99 &&
           census.def_site[13] == 14 && census.const_mask[13] == 1 &&
           census.const_value[13] == 13,
       "the bestiary's stone rows: the seven, the hoard, the seal");
  auto wing_mask = opt_ns::calculate_defs_in_region_mask<version_t{}>(
      census, std::vector<char>{0, 1, 0, 0, 0, 0});
  f.ck(wing_mask == std::vector<char>{0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
       "the sealed-wing roster holds exactly the hoard and its mirror");
  std::vector<uintlen_t> inner{0, 1, 2, 3, 4, 5};
  std::vector<uintlen_t> nest{0, 1, 1, 2, 3, 1};
  auto order =
      opt_ns::calculate_innermost_first_headers<version_t{}>(inner, nest);
  f.ck(order == std::vector<uintlen_t>{4, 3, 1, 2, 5, 0},
       "the gaze sweeps the deepest lair first: 4, 3, then 1, 2, 5 tied "
       "ascending, then the gate");

  uintN_t<version_t{}, 128> power(1);
  for (uintlen_t i = 0; i < 18; ++i)
    power *= uintN_t<version_t{}, 128>(13);
  std::string power_str;
  {
    uint64_t hi = power.nth_word(1), lo = power.nth_word(0);
    uint32_t group[4] = {};
    uintlen_t groups = 0;
    while (groups < 4 && (hi || lo)) {
      const uint32_t limb[4] = {uint32_t(hi >> 32), uint32_t(hi),
                                uint32_t(lo >> 32), uint32_t(lo)};
      uint64_t quo[4] = {};
      uint64_t r = 0;
      for (uintlen_t i = 0; i < 4; ++i) {
        const uint64_t cur = (r << 32) | limb[i];
        quo[i] = cur / 1000000000u;
        r = cur % 1000000000u;
      }
      group[groups++] = uint32_t(r);
      hi = (quo[0] << 32) | quo[1];
      lo = (quo[2] << 32) | quo[3];
    }
    char tmp[24];
    for (uintlen_t i = groups; i-- > 0;) {
      const uintlen_t n = int_to_dec(tmp, sizeof tmp, group[i]);
      if (i + 1 == groups) {
        power_str.append(tmp, tmp + n);
      } else {
        for (uintlen_t pad = n; pad < 9; ++pad)
          power_str.push_back('0');
        power_str.append(tmp, tmp + n);
      }
    }
  }
  f.ck(power_str == "112455406951957393129",
       "the gaze's raw power: seal^seats, a 21-digit hit-point number "
       "carried by uintN and spelled in nine-digit groups");
  f.ck(power > uintN_t<version_t{}, 128>(0, 1),
       "the raw power runs past 2^64: the uintN engine carries it");

  uint64_t rng = 0x9e3779b97f4a7c15ull;
  uintlen_t checks = 0;
  uintlen_t fuzz_fails = 0;
  for (uintlen_t round = 0; round < 150; ++round) {
    const uintlen_t n = 4 + uintlen_t(sgx_lcg_(rng) % 7);
    sgx_prog_t q;
    q.entry = 0;
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t deg = uintlen_t(sgx_lcg_(rng) % 4);
      for (uintlen_t k = 0; k < deg; ++k)
        rows[b].push_back(uintlen_t(sgx_lcg_(rng) % n));
    }
    q.succs = make_basic_forest(rows);
    auto qinv = q.succs.make_inv_bij(n, false);
    q.preds = qinv.first;
    q.succ_to_pred = qinv.second;
    std::vector<uintlen_t> phi_of(n, uintlen_t(-1));
    q.phi_count = 0;
    for (uintlen_t b = 1; b < n; ++b)
      if (uintlen_t(std::ranges::size(q.preds.range()[b])) != 0 &&
          (sgx_lcg_(rng) % 2) == 0)
        phi_of[b] = q.phi_count++;
    std::vector<uintlen_t> ev_n(n);
    for (uintlen_t b = 0; b < n; ++b)
      ev_n[b] = uintlen_t(sgx_lcg_(rng) % 4);
    q.event_begin.assign(n + 1, 0);
    for (uintlen_t b = 0; b < n; ++b)
      q.event_begin[b + 1] = q.event_begin[b] + ev_n[b];
    q.source_count = q.event_begin[n];
    q.events.assign(n, {});
    for (uintlen_t b = 0; b < n; ++b) {
      q.events[b].assign(ev_n[b], sgx_event_t{});
      for (uintlen_t e = 0; e < ev_n[b]; ++e) {
        sgx_event_t &ev = q.events[b][e];
        uintlen_t op = uintlen_t(sgx_lcg_(rng) % 3);
        const uintlen_t options = e + (phi_of[b] == uintlen_t(-1) ? 0u : 1u);
        if (op != 0 && !options)
          op = 0;
        ev.op = uint8_t(op);
        if (op == 0) {
          ev.k = sgx_lcg_(rng) % 13;
          ev.read = uintlen_t(-1);
        } else {
          const uintlen_t pick = uintlen_t(sgx_lcg_(rng) % options);
          ev.read =
              pick < e ? q.source_of(b, pick) : q.source_count + phi_of[b];
          if (op == 2)
            ev.k = sgx_lcg_(rng) % 7;
        }
      }
    }
    std::vector<std::vector<uintlen_t>> phi_rows(n);
    for (uintlen_t b = 0; b < n; ++b)
      if (phi_of[b] != uintlen_t(-1))
        phi_rows[b].push_back(phi_of[b]);
    q.phis = make_basic_forest(phi_rows);
    q.phi_op.assign(q.phi_count, std::vector<uintlen_t>(q.preds.edge_count(),
                                                        uintlen_t(-1)));
    for (uintlen_t b = 0; b < n; ++b) {
      if (phi_of[b] == uintlen_t(-1))
        continue;
      for (uintlen_t pe : q.preds.index_range()[b]) {
        const uintlen_t from = q.preds.edges[pe];
        std::vector<uintlen_t> picks;
        for (uintlen_t e = 0; e < ev_n[from]; ++e)
          picks.push_back(q.source_of(from, e));
        if (picks.empty())
          picks.push_back(q.source_count + phi_of[b]);
        else if ((sgx_lcg_(rng) % 3) == 0)
          picks.push_back(q.source_count + phi_of[b]);
        q.phi_op[phi_of[b]][pe] =
            picks[uintlen_t(sgx_lcg_(rng) % picks.size())];
      }
    }
    q.cond.assign(n, uintlen_t(-1));
    for (uintlen_t b = 0; b < n; ++b) {
      if (uintlen_t(std::ranges::size(q.succs.range()[b])) < 2)
        continue;
      std::vector<uintlen_t> picks;
      for (uintlen_t e = 0; e < ev_n[b]; ++e)
        picks.push_back(q.source_of(b, e));
      if (phi_of[b] != uintlen_t(-1))
        picks.push_back(q.source_count + phi_of[b]);
      if (!picks.empty())
        q.cond[b] = picks[uintlen_t(sgx_lcg_(rng) % picks.size())];
    }

    std::vector<const_prop_value_t> qv;
    std::vector<char> qb, qe;
    sgx_run_prop_(q, qv, qb, qe);
    std::vector<const_prop_value_t> mv;
    std::vector<char> mb, me;
    sgx_mirror_(q, mv, mb, me);
    for (uintlen_t s = 0; s < q.total_sources(); ++s) {
      ++checks;
      if (!(qv[s] == mv[s]))
        ++fuzz_fails;
    }
    for (uintlen_t b = 0; b < n; ++b) {
      ++checks;
      if (qb[b] != mb[b])
        ++fuzz_fails;
    }
    for (uintlen_t se = 0; se < q.succs.edge_count(); ++se) {
      ++checks;
      if (qe[se] != me[se])
        ++fuzz_fails;
    }
    sgx_check_doors_(q, qv, qb, qe, checks, fuzz_fails);
    sgx_walk_(q, rng, true, qv, qb, qe, checks, fuzz_fails);
    sgx_walk_(q, rng, false, qv, qb, qe, checks, fuzz_fails);
    sgx_walk_(q, rng, false, qv, qb, qe, checks, fuzz_fails);

    std::vector<char> observable(q.source_count, 0);
    for (uintlen_t b = 0; b < n; ++b)
      if (q.cond[b] != uintlen_t(-1) && q.cond[b] < q.source_count)
        observable[q.cond[b]] = 1;
    for (uintlen_t b = 0; b < n; ++b)
      if (ev_n[b])
        observable[q.source_of(b, ev_n[b] - 1)] =
            char((sgx_lcg_(rng) % 2) != 0);
    std::vector<uintlen_t> lib_dead, lib_dead_phi;
    uintlen_t lib_dead_n = eliminate_dead_code<version_t{}>(
        q.succs, q.preds, q.phis, q.events, q.source_count,
        [&](uintlen_t b, uintlen_t e) noexcept {
          return observable[q.source_of(b, e)] != 0;
        },
        [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
          return q.events[b][e].read;
        },
        [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
          return q.source_of(b, e);
        },
        [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
          return q.phi_op[phi][pe];
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          lib_dead.push_back(q.source_of(b, e));
        },
        [&](uintlen_t, uintlen_t, uintlen_t var) noexcept {
          lib_dead_phi.push_back(var);
        },
        [](uintlen_t, uintlen_t) noexcept {});
    std::vector<char> brute_live_event, brute_live_phi;
    sgx_dce_brute_(q, observable, brute_live_event, brute_live_phi);
    std::sort(lib_dead.begin(), lib_dead.end());
    std::sort(lib_dead_phi.begin(), lib_dead_phi.end());
    uintlen_t brute_dead_n = 0;
    for (uintlen_t ord = 0; ord < q.source_count; ++ord) {
      ++checks;
      const bool lib_is_dead =
          std::binary_search(lib_dead.begin(), lib_dead.end(), ord);
      if (lib_is_dead != (brute_live_event[ord] == 0))
        ++fuzz_fails;
      if (lib_is_dead)
        ++brute_dead_n;
    }
    for (uintlen_t phi = 0; phi < q.phi_count; ++phi) {
      ++checks;
      const bool lib_is_dead =
          std::binary_search(lib_dead_phi.begin(), lib_dead_phi.end(), phi);
      if (lib_is_dead != (brute_live_phi[phi] == 0))
        ++fuzz_fails;
      if (lib_is_dead)
        ++brute_dead_n;
    }
    ++checks;
    if (lib_dead_n != brute_dead_n)
      ++fuzz_fails;

    uintlen_t lib_triv_n = 0;
    std::vector<uintlen_t> lib_rep(q.phi_count, uintlen_t(-2));
    lib_triv_n = eliminate_trivial_phis<version_t{}>(
        q.preds, q.phis, q.source_count,
        [&](uintlen_t phi, uintlen_t pe) noexcept -> uintlen_t {
          return q.phi_op[phi][pe];
        },
        [&](uintlen_t, uintlen_t phi, uintlen_t,
            uintlen_t replacement) noexcept { lib_rep[phi] = replacement; });
    uintlen_t brute_triv_n = 0;
    std::vector<uintlen_t> brute_rep;
    sgx_trivial_brute_(q, brute_triv_n, brute_rep);
    ++checks;
    if (lib_triv_n != brute_triv_n)
      ++fuzz_fails;
    for (uintlen_t phi = 0; phi < q.phi_count; ++phi) {
      ++checks;
      const bool lib_t = lib_rep[phi] != uintlen_t(-2);
      const bool brute_t = brute_rep[phi] != uintlen_t(-2);
      if (lib_t != brute_t || (lib_t && lib_rep[phi] != brute_rep[phi]))
        ++fuzz_fails;
    }
  }
  std::printf("self-fuzz: %llu checks, %llu fails\n",
              (unsigned long long)checks, (unsigned long long)fuzz_fails);

  std::printf("stonegaze: %llu facts, %llu failed\n",
              (unsigned long long)f.total, (unsigned long long)f.failed);
  return f.failed ? 1 : 0;
}

inline void tui_stonegaze_frame(uintlen_t frame, std::string &out) noexcept {
  frame = frame % sgx_frames_v;
  sgx_board_t b;
  if (frame == 0) {
    b.put(0, 2,
          "== STONE GAZE == the petrification duel of the constant arena");
    b.put(2, 2, "you are the gorgon; the foes are variables; your gaze is");
    b.put(3, 2, "sparse conditional constant propagation (SCCP).");
    b.put(5, 2, "prove a foe constant and it turns to STONE; let it vary and");
    b.put(6, 2, "it escapes as SMOKE (over); seal its wing and it stays");
    b.put(7, 2, "VEILED (top).");
    b.put(9, 2, "the duel's law is the lattice: top -> const -> over, and it");
    b.put(10, 2, "never walks back up. a stone verdict opens exactly one");
    b.put(11, 2, "door; smoke opens every door; a veiled verdict keeps every");
    b.put(12, 2, "door shut until the gaze resolves it.");
    b.put(14, 2, "the arena: six chambers, eight passages, one carousel loop,");
    b.put(15, 2, "one sealed vault, three wardens, three phis.");
    b.put(17, 2, "after the duel: the custodian sweeps unneeded seats (DCE),");
    b.put(18, 2, "the mimic collapses (trivial phis), the sealed wing is");
    b.put(19, 2, "evicted (unreachable blocks), the latch welds in (merging).");
    b.put(21, 2,
          "the gaze is optimistic: every unknown starts at top, and the");
    b.put(22, 2, "worklist re-runs exactly the moved source's readers.");
  } else if (frame == 1) {
    b.put(0, 2, "== STONE GAZE == the arena: six chambers, eight passages");
    b.put(2, 2, "0 GATE OF THE VERDICT   entry; warden: the verdict s2");
    b.put(3, 2, "1 THE SEALED VAULT      never runs; hoard s3, mirror s4");
    b.put(4, 2, "2 THE CAROUSEL          loop header; counter phi, mimic phi");
    b.put(5, 2, "3 THE TICK CHAMBER      the tick s8; the seven echo s9");
    b.put(6, 2, "4 THE LATCH             claims nine s11; warden s12");
    b.put(7, 2, "5 THE TROPHY HALL       exit; claim phi, the seal s14");
    b.put(9, 2, "the map (x = sealed at the start of the duel):");
    b.put(10, 4, "0 GATE ....... x 0->1    . 0->2");
    b.put(11, 4, "1 VAULT ...... x 1->2 (sealed with its whole wing)");
    b.put(12, 4, "2 CAROUSEL ... . 2->3    . 2->5   (two doors)");
    b.put(13, 4, "3 TICK ....... . 3->4");
    b.put(14, 4, "4 LATCH ...... . 4->2    . 4->5   (two doors)");
    b.put(15, 4, "5 TROPHY HALL  (exit; no passages)");
    b.put(17, 2, "the carousel: 2 -> 3 -> 4 -> 2, spinning on the latch edge.");
    b.put(18, 2, "the wings: the vault (sealed by the gate) and the hall.");
    b.put(20, 2, "summons: s0 seed counter, s1 lucky seven, s2 the verdict,");
    b.put(21, 2, "s3 hoard, s4 mirror, s5 echo, s6+s12 wardens, s7 watcher,");
    b.put(22, 2, "s8 tick, s9 echo rider, s10 ornament, s11 claim, s13+s14.");
  } else if (frame == 2) {
    b.put(0, 2, "== STONE GAZE == round 1: the verdict at the gate");
    b.put(2, 2, "the gate's three summons turn to stone on contact:");
    b.put(3, 4, "s0 the seed counter ..... STONE 0");
    b.put(4, 4, "s1 the lucky seven ...... STONE 7");
    b.put(5, 4, "s2 the verdict .......... STONE 1");
    b.put(7, 2, "the warden reads s2: stone 1 on a two-door gate means");
    b.put(8, 2, "door = 1 % 2 = 1: the RIGHT door (0->2) opens, the left");
    b.put(9, 2, "door 0->1 seals forever.");
    b.put(11, 2, "the vault's wing never executes, so its two seats never");
    b.put(12, 2, "even enter the duel:");
    b.put(13, 4, "s3 the hoard ............ VEILED (top forever)");
    b.put(14, 4, "s4 the hoard mirror ..... VEILED (top forever)");
    b.put(16, 2, "sealed passages: 0->1 and 1->2 -- two dead edges.");
    b.put(18, 2, "tally so far: 3 stones, 0 smoke, 2 veiled.");
    b.put(20, 2, "a const verdict opens exactly one door: the mask is");
    b.put(21, 2, "1 << (value % doors), and edge bits only ever turn on.");
    b.put(22, 2, "SCCP: block execution flows from the branch masks.");
  } else if (frame == 3) {
    b.put(0, 2,
          "== STONE GAZE == round 2: the carousel holds stone -- for now");
    b.put(2, 2, "the counter phi meets its first live operand: the seed.");
    b.put(3, 4, "counter (phi) ............ STONE 0");
    b.put(4, 4, "s5 the ringmaster echo ... STONE 0  (copy)");
    b.put(5, 4, "s6 the carousel warden .. STONE 0  (copy)");
    b.put(6, 4, "s7 the mimic watcher ..... STONE 7  (the mimic petrified)");
    b.put(8, 2, "the warden reads 0: door = 0 % 2 = 0: the body door 2->3");
    b.put(9, 2, "opens and the tick chamber runs:");
    b.put(10, 4, "s8 the tick .............. STONE 1  (counter + 1)");
    b.put(11, 4, "s9 the seven echo ....... STONE 7  (rides every lap)");
    b.put(12, 4, "s10 the ornament ........ STONE 6  (tick + 5)");
    b.put(14, 2, "the single-exit chambers need no warden: their one door");
    b.put(15, 2, "opens on the all-bits mask. the latch runs:");
    b.put(16, 4, "s11 the claim ........... STONE 9  (seven + 2)");
    b.put(17, 4, "s12 the latch warden .... STONE 0  (copy of the counter)");
    b.put(19, 2, "the latch warden's stone 0 opens the BACK door: 4->2!");
    b.put(21, 2, "the carousel's phi is about to meet its second operand,");
    b.put(22, 2, "and the seed and the tick do not agree...");
  } else if (frame == 4) {
    b.put(0, 2, "== STONE GAZE == round 3: THE ESCAPE -- the counter smokes");
    b.put(2, 2, "the latch edge 4->2 is live: the counter phi meets twice:");
    b.put(3, 4, "counter = meet(seed STONE 0, tick STONE 1) = SMOKE");
    b.put(4, 4, "s5 the ringmaster echo ... SMOKE");
    b.put(5, 4, "s6 the carousel warden .. SMOKE");
    b.put(6, 4, "s8 the tick .............. SMOKE  (smoke + 1)");
    b.put(7, 4, "s10 the ornament ......... SMOKE  (smoke + 5)");
    b.put(9, 2, "a smoke warden opens EVERY door -- masks only widen:");
    b.put(10, 4, "2->5 opens: the trophy hall finally executes");
    b.put(11, 4, "4->5 opens: the latch's exit joins the feast");
    b.put(13, 2, "the lattice only descends: top -> const -> over. the");
    b.put(14, 2, "counter's stone moment opened 2->3; its smoke moment");
    b.put(15, 2, "widened the mask and 2->5 caught fire too.");
    b.put(17, 2, "the counter is gone -- it varied, so it escaped. this is");
    b.put(18, 2, "the whole tragedy of a loop-carried variable: the meet of");
    b.put(19, 2, "the seed and the tick refuses to agree.");
    b.put(21, 2, "still stone: s0, s1, s2, s7, s9, s11, s14 and the mimic.");
  } else if (frame == 5) {
    b.put(0, 2, "== STONE GAZE == round 4: the claim breaks against nine");
    b.put(2, 2, "the claim phi in the trophy hall meets both live doors:");
    b.put(3, 4, "from the carousel 2->5: operand s1 .... STONE 7");
    b.put(4, 4, "from the latch     4->5: operand s11 ... STONE 9");
    b.put(5, 4, "claim = meet(7, 9) = SMOKE: seven and nine disagree");
    b.put(7, 4, "s13 the witnessed escape ....... SMOKE");
    b.put(9, 2, "but the mimic phi shows ONE foe in every mirror:");
    b.put(10, 4, "from 0->2: s1   from 1->2: s1   from 4->2: s1");
    b.put(11, 4, "mimic = meet(7, 7, 7) = STONE 7 -- the mimic PETRIFIES");
    b.put(13, 4, "s7 the mimic watcher .... STONE 7");
    b.put(15, 2, "and the seal needs no proof at all:");
    b.put(16, 4, "s14 the engraved seal ... STONE 13");
    b.put(18, 2, "final tally: 8 stones, 8 smoke wisps, 2 veiled seats.");
    b.put(20, 2, "the duel is over: the fixpoint is reached, no seat will");
    b.put(21, 2, "move again. the tally board hangs in the trophy hall.");
  } else if (frame == 6) {
    b.put(0, 2, "== STONE GAZE == the tally board: all eighteen seats");
    b.put(1, 3, "seat                  state    value");
    b.put(2, 4, "s0  seed counter      STONE    0");
    b.put(3, 4, "s1  lucky seven       STONE    7");
    b.put(4, 4, "s2  gate verdict      STONE    1");
    b.put(5, 4, "s3  vault hoard        VEILED  -");
    b.put(6, 4, "s4  vault mirror       VEILED  -");
    b.put(7, 4, "s5  ringmaster echo   SMOKE    -");
    b.put(8, 4, "s6  carousel warden   SMOKE    -");
    b.put(9, 4, "s7  mimic watcher     STONE    7");
    b.put(10, 4, "s8  the tick          SMOKE    -");
    b.put(11, 4, "s9  seven echo        STONE    7");
    b.put(12, 4, "s10 ornament          SMOKE    -");
    b.put(13, 4, "s11 claim feed        STONE    9");
    b.put(14, 4, "s12 latch warden      SMOKE    -");
    b.put(15, 4, "s13 witnessed escape  SMOKE    -");
    b.put(16, 4, "s14 engraved seal     STONE    13");
    b.put(17, 4, "phi counter           SMOKE    -");
    b.put(18, 4, "phi mimic             STONE    7");
    b.put(19, 4, "phi claim             SMOKE    -");
    b.put(21, 2, "doors: gate exact (stone 1); carousel + latch wide open");
    b.put(22, 2, "chambers lit: 0 2 3 4 5 -- only the vault stays dark");
  } else if (frame == 7) {
    b.put(0, 2,
          "== STONE GAZE == the custodian sweep: mark from the witnesses");
    b.put(2, 2, "witnesses (the observable seats): the three wardens");
    b.put(3, 2, "(s2, s6, s12) and the hall's two trophies (s13, s14).");
    b.put(5, 2, "the sweep marks backward: an event marks what it reads,");
    b.put(6, 2, "a phi marks EVERY operand, executable or not.");
    b.put(7, 2, "kept: s0 s1 s2 s3 s6 s8 s9 s11 s12 s13 s14 (eleven)");
    b.put(9, 2, "swept away (dead):");
    b.put(10, 4, "s4  the vault mirror ..... nobody reads it");
    b.put(11, 4, "s5  the ringmaster echo .. nobody reads it");
    b.put(12, 4, "s7  the mimic watcher .... nobody reads it");
    b.put(13, 4, "s10 the ornament ......... nobody reads it");
    b.put(15, 2, "and ONE dead phi: the mimic -- its only watcher is swept.");
    b.put(17, 2, "THE QUIRK: the vault's hoard s3 KEEPS its seat although");
    b.put(18, 2, "its wing never executed once. the carousel phi names it");
    b.put(19, 2, "as the operand for the sealed door 1->2, and the sweep");
    b.put(20, 2, "serves every phi operand without asking the lattice.");
    b.put(22, 2, "DCE is blind to executability: it is pure use-marking.");
  } else if (frame == 8) {
    b.put(0, 2, "== STONE GAZE == the mirror mimic: trivial phi discipline");
    b.put(2, 2, "the carousel keeps two phis. the counter's mirrors");
    b.put(3, 2, "disagree (seed 0 vs tick 1): not trivial. the claim's");
    b.put(4, 2, "mirrors disagree too (seven vs nine): not trivial.");
    b.put(6, 2, "the mimic's mirrors all show the same seven:");
    b.put(7, 4, "from 0->2: s1    from 1->2: s1    from 4->2: s1");
    b.put(9, 2, "one single other source, self nowhere: TRIVIAL (Briggs).");
    b.put(10, 2, "the pass only REPORTS the collapse:");
    b.put(11, 4, "on_trivial_phi(block 2, phi 1, var 1, replacement s1)");
    b.put(13, 2, "applying it (remapping reads, dropping the phi, fixing");
    b.put(14, 2, "debug rows) stays the caller's job -- the kernel only");
    b.put(15, 2, "reports, so it stays composable.");
    b.put(17, 2, "chains resolve to a fixpoint: phi -> phi walks collapse,");
    b.put(18, 2, "cycles and non-trivial ends land on undefined (-1).");
    b.put(20, 2, "the arena holds exactly ONE trivial phi. and note the");
    b.put(21, 2, "echo: the mimic is also the DCE's dead phi -- collapsed");
    b.put(22, 2, "by one pass, swept by the other.");
  } else if (frame == 9) {
    b.put(0, 2, "== STONE GAZE == the evictions: two sweeps and a torn door");
    b.put(2, 2, "while the sealed door hangs on its hinges, NO sweep can");
    b.put(3, 2, "evict the vault: the passage 0->1 exists, so the chamber is");
    b.put(4, 2, "reachable, and its pred edge still stands.");
    b.put(5, 4, "unreachable sweep: evicts nobody (all six reachable)");
    b.put(6, 4, "dead-block sweep: evicts nobody (every pred stands)");
    b.put(8, 2, "tear the sealed door off (filter_edges drops 0->1):");
    b.put(9, 4, "unreachable sweep: evicts the vault! 6 -> 5 chambers,");
    b.put(10, 4, "8 -> 6 passages; old->new = 0 1 2 3 4, hole at vault");
    b.put(11, 4, "dead-block sweep: evicts the vault too -- no pred stands.");
    b.put(13, 2, "only the gaze knew the chamber was dead all along: SCCP's");
    b.put(14, 2, "edge executability is a SEMANTIC verdict, not a structural");
    b.put(15, 2, "one. prove the door dead before you tear it off.");
    b.put(17, 2,
          "the straight-line weld (the structural pass that does fire):");
    b.put(18, 4, "the latch's only pred is the tick, the tick's only succ");
    b.put(19, 4, "is the latch: they weld. on_merge(4 -> 3); block 4 rides");
    b.put(20, 4, "block 3's seat; the welded row keeps BOTH doors, spoken");
    b.put(21, 4, "in old ids -- translate the targets through the map.");
    b.put(22, 4, "5 chambers, 7 passages.");
  } else if (frame == 10) {
    b.put(0, 2, "== STONE GAZE == the bestiary: the census and the raw power");
    b.put(2, 2, "the bestiary rows (per foe, the LAST summon wins):");
    b.put(3, 4, "counter a: site 8 in the tick chamber -- an add, no stone");
    b.put(4, 4, "lucky b: site 1 at the gate -- STONE 7");
    b.put(5, 4, "hoard h: site 3 in the vault -- STONE 99");
    b.put(6, 4, "seal u: site 14 in the hall -- STONE 13");
    b.put(8, 2, "the sealed-wing roster (the vault's region mask): exactly");
    b.put(9, 2, "the hoard and its mirror -- every other foe lives in a");
    b.put(10, 2, "lit wing.");
    b.put(12, 2, "the deep-lair order (innermost first, ties ascending):");
    b.put(13, 4, "4 the latch (depth 3), 3 the tick (2), then the depth-1");
    b.put(14, 4, "tie 1, 2, 5 by id, and 0 the gate -- deepest first.");
    b.put(16, 2, "THE GAZE'S RAW POWER (the seal ^ the seat count, a");
    b.put(17, 2, "128-bit hit-point number from uintN.hpp):");
    b.put(19, 4, "13^18 = 112455406951957393129");
    b.put(20, 4, "(21 digits -- the count runs past 2^64)");
    b.put(22, 2, "uintN_t<version,128> multiplies; groups spell the digits.");
  } else {
    b.put(0, 2, "== STONE GAZE == what the duel was");
    b.put(2, 2, "the arena was a CFG; the foes were SSA sources; the gaze");
    b.put(3, 2, "was Wegman-Zadeck sparse conditional constant propagation.");
    b.put(5, 2, "the lattice was the combat system: veiled (top) -> stone");
    b.put(6, 2, "(const) -> smoke (over); it only ever descends.");
    b.put(7, 2, "the wardens were branch conditions: a stone verdict opened");
    b.put(8, 2, "one door, smoke opened them all, the vault stayed dark.");
    b.put(10, 2, "the custodian was mark-sweep DCE; the mimic was a trivial");
    b.put(11, 2, "phi; the bestiary was the census; the evictions were the");
    b.put(12, 2, "three cfg passes of opt/ssa_opt.hpp.");
    b.put(14, 2, "the quirky bits worth remembering:");
    b.put(15, 4, "- DCE kept the sealed vault's hoard: phi operands are");
    b.put(16, 4, "  served whether or not their door ever executes.");
    b.put(17, 4,
          "- no sweep could evict the vault while the sealed door stood:");
    b.put(18, 4, "  the gaze's verdict is semantic, the sweeps structural;");
    b.put(19, 4, "  tearing the door off (filter_edges) lets both evict it.");
    b.put(20, 4, "- smoke opens every door because edge masks only widen.");
    b.put(21, 2, "facts: 47 pinned, hand-derived on this very arena;");
    b.put(22, 2, "fuzz: 150 programs, worklist vs naive sweep + walks.");
  }
  out = b.flatten();
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_g_usage_stonegaze(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_stonegaze();
}
} // namespace mjz::graph_ns::test_ns

#endif
