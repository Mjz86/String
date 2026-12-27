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

#ifndef MJZ_SRC_OPT_cse_FILE_
#define MJZ_SRC_OPT_cse_FILE_
#include "base.hpp"
#include "fix.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// cse_ns: the dominator-scoped memo table (pure-expression CSE)
// ---------------------------------------------------------------------------
// THE CONTRACT. A memo of ENTRIES lives along the dominator path:
// entering a child watermarks the table size, leaving truncates to
// the mark -- an entry is visible exactly at the blocks its entry
// site dominates (and for the rest of its own block). Per site the
// client states a QUERY: the key fields (client vocabulary -- a
// callee id plus an argument row, an opcode plus operands, any
// pure-expression identity) and the value the site produces. A hit
// names the DOMINATING site that produced the same key; a miss
// pushes the site as the new entry. Sites with eligible = 0 are
// transparent to the table (neither query nor record -- the client's
// policy: not pure, wrong arity, no def, ...).
// THE TABLE POLICY. First-match wins (the entry whose site dominates
// all later duplicates -- the CLIENT's rewrite keeps the first and
// redirects the rest to it, exactly the compiler's historical
// linear-scan table, "tables stay tiny"), and the lookup never
// removes the entry it hits (unlike mem_ns's load -- a hit here
// records the same value, so re-recording would be a no-op).
// THEORY. A hit's entry site dominates the query site, so the first
// execution covers the second on every path; purity (the client's
// eligibility) makes the key a function: same inputs, same result,
// same trap, same frame -- redirecting the dominated site to the
// dominating value is exact. Deleting value-less sites is NOT this
// kernel's business (a pure site may still trap, which is
// observable): the client dedupes, its DCE decides.
struct cse_query_t {
  uintlen_t key_a{}; // key payload A (the callee / opcode id)
  uintlen_t key_b{}; // key payload B (an arity / tag id)
  uintlen_t val{};   // the site's defined value (the redirect target)
  bool eligible{};   // policy: does this site take part at all
};
struct cse_hit_t {
  bool found{};     // a dominating entry with the same key exists
  uintlen_t val{};  // its value (the redirect target)
  uintlen_t site{}; // its site ordinal (client bookkeeping)
  MJZ_CX_FN bool operator==(const cse_hit_t &) const noexcept = default;
};

template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<cse_hit_t> calculate_dominator_scoped_memo_hits(
    const auto &dominator_tree, const auto &sites_of_block,
    const auto &key_args_of_site, const auto &queries_of_site) noexcept {
  struct ent_t {
    uintlen_t key_a{}, key_b{}, val{}, site{};
    std::vector<uintlen_t> args{}; // the entry's key argument row
  };
  std::vector<ent_t> table{};
  // the output is SITE-INDEXED like the input face: the walk order
  // (the dom-tree rows are not ascending -- make_dominator_forest_
  // given_dominators emits children in idom-scan order) must not
  // leak into the result rows, so every site writes its own slot
  // and the untouched ones (blocks the walk never reaches -- junk
  // roots, out-of-range rows) read as the quiet miss
  const uintlen_t n_sites = uintlen_t(std::ranges::size(queries_of_site));
  std::vector<cse_hit_t> hits(n_sites);
  auto same_key = [&](const ent_t &e, uintlen_t key_a, uintlen_t key_b,
                      const auto &args) noexcept {
    if (e.key_a != key_a || e.key_b != key_b)
      return false;
    if (e.args.size() != args.size())
      return false;
    for (size_t k = 0; k < e.args.size(); ++k)
      if (e.args[k] != uintlen_t(args[k]))
        return false;
    return true;
  };
  auto rows = dominator_tree.range();
  struct frame_t {
    uintlen_t b, child_idx, mark;
  };
  std::vector<frame_t> st;
  st.push_back({0, 0, uintlen_t(table.size())});
  while (!st.empty()) {
    frame_t &fr = st.back();
    const uintlen_t b = fr.b;
    if (fr.child_idx == 0) { // entering: scan the block's sites once
      if (b < uintlen_t(sites_of_block.size())) {
        for (const auto &ss : sites_of_block[b]) {
          const uintlen_t s = uintlen_t(ss);
          if (s >= n_sites)
            continue; // junk site id: not this table's business
          const cse_query_t &q = queries_of_site[s];
          if (!q.eligible)
            continue; // transparent to the table (a quiet miss)
          const ent_t *hit = nullptr;
          for (const ent_t &e : table) // tables stay tiny
            if (same_key(e, q.key_a, q.key_b, key_args_of_site[s])) {
              hit = &e;
              break;
            }
          if (hit)
            hits[s] = {true, hit->val, hit->site};
          else {
            ent_t e{};
            e.key_a = q.key_a;
            e.key_b = q.key_b;
            e.val = q.val;
            e.site = s;
            for (const auto &aa : key_args_of_site[s])
              e.args.push_back(uintlen_t(aa));
            table.push_back(std::move(e));
          }
        }
      }
    }
    auto ch = rows[b];
    if (fr.child_idx < uintlen_t(std::ranges::size(ch))) {
      const uintlen_t next =
          uintlen_t((*(std::ranges::begin(ch) + intlen_t(fr.child_idx++))));
      st.push_back({next, 0, uintlen_t(table.size())});
      continue;
    }
    table.resize(fr.mark); // leaving b: its entries go out of scope
    st.pop_back();
  }
  return hits;
}

// ---------------------------------------------------------------------------
// cse_ns::calculate_fixpoint_rounds: the rebuild / scan / quiet-exit
// driver (the local-fold round discipline, stated once)
// ---------------------------------------------------------------------------
// THE CONTRACT. The client's transfer (one full scan over the site
// rows) is REPEATED until a quiet round (nothing changed) or the
// round cap -- a value MADE by round k is visible to round k+1
// because the client's table rebuild (its own step_fn) re-collects
// the seeds at each round head. The driver owns ONLY the loop: the
// rebuild, the scan order and the cap are parameters.
//   step_fn(round) -> bool changed  (the client's whole round)
//   max_rounds                        (the patience cap -- policy)
// THEORY. Monotone descent (each rewrite moves a site strictly down
// the client's lattice) bounds the rounds; the cap is belt and
// braces for the pathological shapes. The EXACT round count is
// observable (the pass's return drives the pipeline driver's own
// fixpoint), so the driver pins it: the rounds that CHANGED
// something, the terminating quiet round excluded (the fold's own
// discipline -- a quiet first round answers zero). THE ONE DRIVER:
// run_fixpoint owns the loop body -- this face is the cse
// spelling of it ( the two contradictory quiet round definitions
// the tree carried are one now ) .
template <version_t version_v = version_t{}>
MJZ_CX_FN uintlen_t calculate_fixpoint_rounds(const auto &step_fn,
                                              uintlen_t max_rounds) noexcept {
  return run_fixpoint<version_v>(step_fn, max_rounds).rounds;
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_cse_FILE_
