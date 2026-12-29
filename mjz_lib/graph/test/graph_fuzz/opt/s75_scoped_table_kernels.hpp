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
// the s75 round : the two scoped-table engines ( opt/vn.hpp
// value_number + opt/mem.hpp run_dom_scoped_table ) go under the
// fuzzer for the first time -- both differentially against their
// OLD hand-rolled frame stacks ( the very walks the shared
// for_each_dom_scoped_block replaced , the honest oracles : the
// visit order is identical , so every output must be identical ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_8_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_8_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// the old frame stack engine verbatim ( the replaced walk , the
// oracle -- identical visit order , so identical everything )
template <version_t version_v>
static mjz::graph_ns::opt_ns::vn_result_t<version_v>
vn_ref_(uintlen_t n_vars, const auto &dominator_tree,
        const auto &sites_of_block, const auto &site_info,
        const auto &args_of_site, const auto &preds_of_site,
        const auto &const_mask, const auto &const_val) noexcept {
  using namespace mjz::graph_ns::opt_ns;
  vn_result_t<version_v> ret{};
  ret.ren.assign(n_vars, none_v);
  const uintlen_t nb = uintlen_t(std::ranges::size(dominator_tree.range()));
  const uintlen_t n_sites = uintlen_t(std::ranges::size(site_info));
  ret.keep.assign(n_sites, 1);
  if (!nb)
    return ret;
  auto dom_rows = dominator_tree.range();
  // the scoped table: fixed fields per entry + three flat payload
  // stores (resolved phi args, phi preds, keyed bin operands), all
  // truncated together on scope exit via the frame's four marks
  struct ent_t {
    uintlen_t tag{}, op{}, dst{}, home{};
    int64_t c{};
    uintlen_t ab{}, ae{}; // resolved phi args [ab, ae)
    uintlen_t pb{}, pe{}; // phi preds [pb, pe)
    uintlen_t kb{}, ke{}; // keyed bin operands [kb, ke)
  };
  std::vector<ent_t> table;
  std::vector<uintlen_t> phi_args{}, phi_preds{};
  std::vector<vn_op_t> keyed{};
  auto resolve = [&](uintlen_t v) noexcept {
    while (v != none_v && v < n_vars && ret.ren[v] != none_v)
      v = ret.ren[v];
    return v;
  };
  // key one bin operand: const table first, absent -> const 0
  auto key_op = [&](uintlen_t raw) noexcept {
    vn_op_t o{};
    const uintlen_t r = resolve(raw);
    if (r != none_v && r < n_vars && const_mask[r]) {
      o.is_const = true;
      o.val = uint64_t(const_val[r]);
    } else if (r == none_v) {
      o.is_const = true; // absent operand: the historical const-0 key
      o.val = 0;
    } else {
      o.is_const = false;
      o.val = r;
    }
    return o;
  };
  struct frame_t {
    uintlen_t block, child_idx;
    uintlen_t mark_ent, mark_ab, mark_pb, mark_kb;
  };
  std::vector<frame_t> frames;
  frames.push_back({0, 0, 0, 0, 0, 0});
  while (!frames.empty()) {
    frame_t &fr = frames.back();
    const uintlen_t b = fr.block;
    if (fr.child_idx == 0) { // entering: scan the block's sites once
      for (const auto &ss : sites_of_block[b]) {
        const uintlen_t s = uintlen_t(ss);
        if (s >= n_sites)
          continue;
        const vn_site_t<version_v> &info = site_info[s];
        if (info.tag == vn_skip_v || info.dst == none_v || info.dst >= n_vars)
          continue;
        if (info.tag == vn_const_v) {
          bool found = false;
          for (const ent_t &t : table)
            if (t.tag == vn_const_v && t.c == info.c) {
              ret.ren[info.dst] = t.dst;
              found = true;
              break;
            }
          if (found) {
            ret.keep[s] = 0;
            ++ret.hits;
          } else {
            table.push_back(
                {.tag = vn_const_v, .dst = info.dst, .home = b, .c = info.c});
          }
          continue;
        }
        if (info.tag == vn_phi_v) {
          // resolved incoming map + the raw pred row
          const auto &arow = args_of_site[s];
          const auto &prow = preds_of_site[s];
          const uintlen_t alen = uintlen_t(std::ranges::size(arow));
          const uintlen_t plen = uintlen_t(std::ranges::size(prow));
          const uintlen_t ab = uintlen_t(phi_args.size());
          for (const auto &a : arow)
            phi_args.push_back(resolve(uintlen_t(a)));
          const uintlen_t pb = uintlen_t(phi_preds.size());
          for (const auto &p : prow)
            phi_preds.push_back(uintlen_t(p));
          bool found = false;
          for (const ent_t &t : table) {
            if (t.tag != vn_phi_v || t.home != b || t.dst == info.dst)
              continue;
            // taint: the current phi's raw args contain t.dst, or the
            // site DEFINING t.dst (an earlier phi of this block --
            // hit-dropped ones included, hence the site rows) has the
            // current phi's dst among its raw args
            bool taint = false;
            for (const auto &a : arow)
              taint |= (uintlen_t(a) == t.dst);
            if (!taint) {
              for (const auto &s2 : sites_of_block[b]) {
                const uintlen_t si = uintlen_t(s2);
                if (si >= n_sites || si == s)
                  continue;
                if (site_info[si].dst != t.dst)
                  continue;   // the unique definer of t.dst (SSA)
                if (si < s) { // strictly earlier in the block
                  for (const auto &a2 : args_of_site[si])
                    taint |= (uintlen_t(a2) == info.dst);
                }
              }
            }
            if (taint)
              continue;
            if (t.ae - t.ab != alen || t.pe - t.pb != plen)
              continue;
            bool eq = true;
            for (uintlen_t k = 0; k < alen && eq; ++k)
              eq &= phi_args[ab + k] == phi_args[t.ab + k];
            for (uintlen_t k = 0; k < plen && eq; ++k)
              eq &= phi_preds[pb + k] == phi_preds[t.pb + k];
            if (eq) {
              ret.ren[info.dst] = t.dst;
              found = true;
              break;
            }
          }
          if (found) {
            ret.keep[s] = 0;
            ++ret.hits;
            phi_args.resize(ab);
            phi_preds.resize(pb); // not entered: drop the scratch
          } else {
            table.push_back({.tag = vn_phi_v,
                             .dst = info.dst,
                             .home = b,
                             .ab = ab,
                             .ae = ab + uintlen_t(std::ranges::size(arow)),
                             .pb = pb,
                             .pe = pb + plen});
          }
          continue;
        }
        if (info.tag == vn_bin_v) {
          const auto &arow = args_of_site[s];
          const uintlen_t kb = uintlen_t(keyed.size());
          for (const auto &a : arow)
            keyed.push_back(key_op(uintlen_t(a)));
          // commutative canonicalization (binary form: swap on the
          // strict tag order -- a stable sort of two, kept exactly)
          if ((info.flags & vn_comm_v) && keyed.size() - kb == 2 &&
              keyed[kb + 1].sort_key() < keyed[kb].sort_key())
            std::swap(keyed[kb], keyed[kb + 1]);
          const uintlen_t klen = uintlen_t(keyed.size() - kb);
          bool found = false;
          for (const ent_t &t : table) {
            if (t.tag != vn_bin_v || t.op != info.op)
              continue;
            if (t.ke - t.kb != klen)
              continue;
            bool eq = true;
            for (uintlen_t k = 0; k < klen && eq; ++k)
              eq &= keyed[kb + k] == keyed[t.kb + k];
            if (eq) {
              ret.ren[info.dst] = t.dst;
              found = true;
              break;
            }
          }
          if (found) {
            ret.keep[s] = 0;
            ++ret.hits;
            keyed.resize(kb);
          } else {
            table.push_back({.tag = vn_bin_v,
                             .op = info.op,
                             .dst = info.dst,
                             .home = b,
                             .kb = kb,
                             .ke = kb + klen});
          }
          continue;
        }
      }
    }
    auto ch = dom_rows[b];
    if (fr.child_idx < uintlen_t(std::ranges::size(ch))) {
      const uintlen_t next = uintlen_t(ch[intlen_t(fr.child_idx++)]);
      frames.push_back({next, 0, uintlen_t(table.size()),
                        uintlen_t(phi_args.size()), uintlen_t(phi_preds.size()),
                        uintlen_t(keyed.size())});
      continue;
    }
    // leaving b: its entries go out of scope
    table.resize(fr.mark_ent);
    phi_args.resize(fr.mark_ab);
    phi_preds.resize(fr.mark_pb);
    keyed.resize(fr.mark_kb);
    frames.pop_back();
  }
  return ret;
}

// the old frame stack engine verbatim ( the oracle )
template <version_t version_v, class MayKill>
static std::vector<mjz::graph_ns::opt_ns::mem_hit_t>
mem_ref_(const auto &dominator_tree, MJZ_UNUSED const auto &sites_of_block,
         const auto &drop_at, const auto &events_of_block,
         const MayKill &may_kill) noexcept {
  using namespace mjz::graph_ns::opt_ns;
  struct ent_t {
    uintlen_t group{}, key_tag{}, key_a{}, key_b{}, val{};
    bool from_store{};
    uintlen_t seq{};
  };
  std::vector<ent_t> table;
  uintlen_t seq_ctr = 0;
  auto push_ent = [&](ent_t e) noexcept {
    e.seq = ++seq_ctr;
    table.push_back(e);
  };
  std::vector<mem_hit_t> hits{};
  auto rows = dominator_tree.range();
  struct frame_t {
    uintlen_t b, child_idx, w;
  };
  std::vector<frame_t> st;
  st.push_back({0, 0, seq_ctr});
  while (!st.empty()) {
    frame_t &fr = st.back();
    const uintlen_t b = fr.b;
    if (fr.child_idx == 0) { // entering: scan the block's events once
      if (b < drop_at.size() && drop_at[b])
        table.clear(); // join: the memory state merges
      for (const auto &ee : events_of_block[b]) {
        const mem_event_t &ev = ee;
        if (ev.kind == mem_store_v) {
          size_t w = 0;
          for (size_t r = 0; r < table.size(); ++r)
            if (!may_kill(table[r].group, table[r].key_tag, table[r].key_a,
                          table[r].key_b, ev))
              table[w++] = table[r];
          table.resize(w);
          if (ev.val != none_v)
            push_ent({.group = ev.group,
                      .key_tag = ev.key_tag,
                      .key_a = ev.key_a,
                      .key_b = ev.key_b,
                      .val = ev.val,
                      .from_store = true});
        } else if (ev.kind == mem_load_v) {
          mem_hit_t h{};
          for (const ent_t &e : table)
            if (e.group == ev.group && e.key_tag == ev.key_tag &&
                (ev.key_tag ? e.key_b == ev.key_b : e.key_a == ev.key_a)) {
              h = {.found = true, .val = e.val, .from_store = e.from_store};
              break;
            }
          hits.push_back(h);
          push_ent({.group = ev.group,
                    .key_tag = ev.key_tag,
                    .key_a = ev.key_a,
                    .key_b = ev.key_b,
                    .val = ev.val,
                    .from_store = false});
        } else if (ev.kind == mem_clear_v) {
          table.clear();
        }
      }
    }
    auto ch = rows[b];
    if (fr.child_idx < uintlen_t(std::ranges::size(ch))) {
      const uintlen_t next = uintlen_t(ch[intlen_t(fr.child_idx++)]);
      st.push_back({next, 0, seq_ctr});
      continue;
    }
    // leaving b: drop everything created inside its subtree
    {
      size_t wi = 0;
      for (size_t r = 0; r < table.size(); ++r)
        if (table[r].seq <= fr.w)
          table[wi++] = table[r];
      table.resize(wi);
    }
    st.pop_back();
  }
  return hits;
}

// a random dom tree : idom [ b ] in [ 0 , b ) , block 0 the root --
// the children CSR off the jagged rows ( make_basic_forest ) .
static traversal_result_t<pi_version_v>
s75_random_dom_tree_(std::mt19937_64 &rng, uint64_t seed, uintlen_t nb) {
  std::vector<std::vector<uintlen_t>> children(nb);
  for (uintlen_t b = 1; b < nb; ++b)
    children[uintlen_t(g_div.mod(rng(), b, seed))].push_back(b);
  return make_basic_forest<pi_version_v>(children);
}

// vn.hpp : value_number -- the shared walk vs the old frame stack ,
// byte identical outputs ( ren / keep / hits ) .
static void s75a_value_number(fuzz_state_t &st) {
  std::printf("  [s75a]\n");
  std::mt19937_64 rng(st.seed * 31 + 77);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 7, st.seed));
  const uintlen_t n_sites = g_div.mod(rng(), 16, st.seed);
  // THE UNIQUE-DEFINER CONTRACT ( SSA ) : the resolve walk chains
  // ren[x] onto an earlier table entry 's dst -- acyclic ONLY under
  // unique defs ( a dst collision can fold two sites onto each
  // other and the walk never lands ) . the draw sizes the var space
  // above the site count and hands each site its OWN dst var ( the
  // junk-dst sites below cover the skip face ) .
  const uintlen_t n_vars =
      n_sites + 2 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  auto dom_tree = s75_random_dom_tree_(rng, st.seed, nb);
  // the site rows : per block a few site ids ( dense over the blocks
  // in order , junk sites out of range ride in the row too )
  std::vector<std::vector<uintlen_t>> sites_of_block(nb);
  std::vector<mjz::graph_ns::opt_ns::vn_site_t<pi_version_v>> site_info(
      n_sites);
  std::vector<std::vector<uintlen_t>> args_of_site(n_sites),
      preds_of_site(n_sites);
  std::vector<char> const_mask(n_vars, 0);
  std::vector<int64_t> const_val(n_vars, 0);
  for (uintlen_t v = 0; v < n_vars; ++v) {
    const_mask[v] = char(g_div.mod(rng(), 3, st.seed) == 0);
    const_val[v] = int64_t(g_div.mod(rng(), 6, st.seed)) - 3;
  }
  uintlen_t next_site = 0;
  for (uintlen_t b = 0; b < nb && next_site < n_sites; ++b) {
    const uintlen_t cnt = g_div.mod(rng(), 4, st.seed);
    for (uintlen_t k = 0; k < cnt && next_site < n_sites; ++k) {
      sites_of_block[b].push_back(next_site);
      auto &info = site_info[next_site];
      info.tag = g_div.mod(rng(), 5, st.seed); // skip runs too
      // unique dst per site ( the SSA contract ) , a few junk-dst
      // sites ( the skip face ) -- the junk dst never renames
      info.dst = g_div.mod(rng(), 6, st.seed) == 0
                     ? n_vars + g_div.mod(rng(), 3, st.seed)
                     : next_site;
      info.op = g_div.mod(rng(), 3, st.seed);
      info.c = int64_t(g_div.mod(rng(), 5, st.seed)) - 2;
      info.flags = uint8_t(g_div.mod(rng(), 2, st.seed) *
                           mjz::graph_ns::opt_ns::vn_comm_v);
      const uintlen_t arity = g_div.mod(rng(), 4, st.seed);
      for (uintlen_t j = 0; j < arity; ++j) {
        args_of_site[next_site].push_back(
            g_div.mod(rng(), n_vars + 1, st.seed)); // junk vars ride
        preds_of_site[next_site].push_back(
            g_div.mod(rng(), nb + 1, st.seed)); // junk preds ride
      }
      next_site++;
    }
    // a junk site id in the row ( out of range ) -- the kernel skips
    if (g_div.mod(rng(), 3, st.seed) == 0)
      sites_of_block[b].push_back(n_sites + g_div.mod(rng(), 3, st.seed));
  }
  const auto got = mjz::graph_ns::opt_ns::value_number<pi_version_v>(
      n_vars, dom_tree, sites_of_block, site_info, args_of_site, preds_of_site,
      const_mask, const_val);
  const auto want =
      vn_ref_<pi_version_v>(n_vars, dom_tree, sites_of_block, site_info,
                            args_of_site, preds_of_site, const_mask, const_val);
  if (got.hits != want.hits)
    fail("s75a-hits", st.seed);
  if (got.ren.size() != want.ren.size() || got.keep.size() != want.keep.size())
    fail("s75a-shape", st.seed);
  for (uintlen_t v = 0; v < got.ren.size(); ++v)
    if (got.ren[v] != want.ren[v])
      fail("s75a-ren-diff", st.seed);
  for (uintlen_t s = 0; s < got.keep.size(); ++s)
    if (bool(got.keep[s]) != bool(want.keep[s]))
      fail("s75a-keep-diff", st.seed);
}

// mem.hpp : run_dom_scoped_table -- the shared walk vs the old
// frame stack , identical hits ( event order included ) .
static void s75b_dom_scoped_table(fuzz_state_t &st) {
  std::printf("  [s75b]\n");
  std::mt19937_64 rng(st.seed * 31 + 78);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 7, st.seed));
  auto dom_tree = s75_random_dom_tree_(rng, st.seed, nb);
  std::vector<std::vector<uintlen_t>> sites_of_block(nb); // dead face dropped
  std::vector<char> drop_at(nb, 0);
  std::vector<std::vector<mjz::graph_ns::opt_ns::mem_event_t>> events_of_block(
      nb);
  for (uintlen_t b = 0; b < nb; ++b) {
    drop_at[b] = char(g_div.mod(rng(), 4, st.seed) == 0);
    const uintlen_t cnt = g_div.mod(rng(), 6, st.seed);
    for (uintlen_t k = 0; k < cnt; ++k) {
      mjz::graph_ns::opt_ns::mem_event_t ev{};
      ev.kind = g_div.mod(rng(), 6, st.seed); // store/load/clear + junk
      ev.group = g_div.mod(rng(), 3, st.seed);
      ev.key_tag = g_div.mod(rng(), 2, st.seed);
      ev.key_a = g_div.mod(rng(), 4, st.seed);
      ev.key_b = g_div.mod(rng(), 6, st.seed);
      ev.val = g_div.mod(rng(), 6, st.seed); // none_v ( a kill only ) rides
      events_of_block[b].push_back(ev);
    }
  }
  // the may kill policy : same group + same key slot answers kill
  auto may_kill = [](uintlen_t g, uintlen_t tag, uintlen_t a, uintlen_t b,
                     const mjz::graph_ns::opt_ns::mem_event_t &ev) noexcept {
    return g == ev.group && tag == ev.key_tag &&
           (ev.key_tag ? b == ev.key_b : a == ev.key_a);
  };
  const auto got = mjz::graph_ns::opt_ns::run_dom_scoped_table<pi_version_v>(
      dom_tree, drop_at, events_of_block, may_kill);
  const auto want = mem_ref_<pi_version_v>(dom_tree, sites_of_block, drop_at,
                                           events_of_block, may_kill);
  if (got.size() != want.size())
    fail("s75b-hits-size", st.seed);
  for (uintlen_t i = 0; i < got.size(); ++i) {
    if (got[i].found != want[i].found || got[i].val != want[i].val ||
        got[i].from_store != want[i].from_store)
      fail("s75b-hit-diff", st.seed);
  }
}

static void s75_scoped_table_kernels(fuzz_state_t &st) {
  s75a_value_number(st);
  s75b_dom_scoped_table(st);
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_opt_s75_scoped_table_kernels(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s75_scoped_table_kernels",
      [](fn::fuzz_state_t &st) { fn::s75_scoped_table_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_8_FILE_
