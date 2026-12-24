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

#ifndef MJZ_SRC_OPT_edge_FILE_
#define MJZ_SRC_OPT_edge_FILE_
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// edge_ns: the per-edge state query over a solved abstract domain
// ---------------------------------------------------------------------------
// THE CONTRACT. The ai driver (ai.hpp) solves per-BLOCK states; the
// jump-threading question is per-EDGE: "given block a's exit state
// and the fact a's own comparison holds on its taken out-edge, what
// does every id look like ON THAT EDGE?" calculate_edge_state walks
// the same three steps the jthread pass hand-rolls:
//   1. exit_of(a) -- the solved exit state of the source block (the
//      client supplies it -- the ai result, re-transferred, or any
//      other solved state; the kernel never recomputes it),
//   2. refine_fn(ids...) -- the edge's own fact applied to the state
//      (the taken comparison's constraint -- policy: which ids the
//      fact touches and how),
//   3. the refined pair lands in `out`, ids the callback did not
//      touch keep their exit state.
// refine_fn(edge_state_t&) sees the WHOLE state and edits in place
// -- the caller's comparison reaches exactly its two operands, the
// same shapes as solve_forward's own refine_edge, so ONE
// callback serves both the solver and the query (jthread's v1
// hand-rolled iv_refine call becomes the shared one).
// THE ISOLATION RULE. ids the client cannot resolve on the edge
// (an elbow-local phi, a def deeper than the walk knows) stay at
// their exit state -- the sound default. The kernel adds no
// knowledge of its own; it is the walk's OWN state discipline
// (copy, hand to the callback, return), stated once so the pass
// stops re-deriving it per edge.
// THEORY. The exit state is the join over all out-edges; taking ONE
// edge replaces the join with the single refined branch state -- a
// strict narrowing of the same solved lattice values (the interval
// hull is monotone under meet, so an edge fact can only shrink
// boxes). The query is pure: no solver state is consumed, the
// answer is a fresh table each call.
struct edge_state_t {
  std::vector<int64_t> lo{}, hi{}; // per-id boxes (nv each)
  std::vector<char> bot{};         // per-id bottom flags
};

// out = refine(exit_state(a), the edge fact). exit_st carries the
// per-id exit boxes (lo/hi/bot -- the ai_result_t entry row shape,
// or any table with the three members); refine_fn receives the
// working copy and edits in place.
// THE ALIASED FACE: out MAY BE exit_st itself (the client's own view,
// refined in place) -- the copy is the identity then, so the assign
// sweep must NOT run first (it would wipe the state before the walk
// reads it back). The same object reads as "already copied".
template <version_t version_v = version_t{}, class Refine_fn>
MJZ_CX_FN void calculate_edge_state(edge_state_t &out, const auto &exit_st,
                                    uintlen_t nv,
                                    const Refine_fn &refine_fn) noexcept {
  if (static_cast<const void *>(&out) == static_cast<const void *>(&exit_st)) {
    refine_fn(out); // the state IS the exit row: the callback alone
    return;
  }
  out.lo.assign(nv, 0);
  out.hi.assign(nv, 0);
  out.bot.assign(nv, 0);
  for (uintlen_t v = 0; v < nv; ++v) {
    if (v < exit_st.lo.size())
      out.lo[v] = exit_st.lo[v];
    else
      out.lo[v] = INT64_MIN;
    if (v < exit_st.hi.size())
      out.hi[v] = exit_st.hi[v];
    else
      out.hi[v] = INT64_MAX;
    out.bot[v] = (v < exit_st.bot.size()) ? exit_st.bot[v] : 0;
  }
  refine_fn(out); // the edge's own fact, applied to the copy
}

// ---------------------------------------------------------------------------
// the walk-face twin: which ids stay at their exit state on the edge
// ---------------------------------------------------------------------------
// THE CONTRACT. The jthread shape test, stated as a table instead of
// a scan: eligible_fn(id) -> bool says whether the id is edge-
// readable (a param, a dominator def, an elbow phi, an elbow-local
// constant -- every vocabulary the pass's walk accepts); the mask is
// the answer. ids that fail are the too-deep ones (defined inside
// the skipped region and not materialized there) -- the pass's v1
// bail, now a query, so the next shape extension flips one callback
// instead of re-coding the scan.
template <version_t version_v = version_t{}, class Eligible_fn>
MJZ_CX_FN std::vector<char>
    calculate_edge_readable(uintlen_t nv, const auto &def_site,
                            uintlen_t window_lo, uintlen_t window_hi,
                            const Eligible_fn &extra_fn) noexcept {
  std::vector<char> mask(nv, 0);
  for (uintlen_t v = 0; v < nv; ++v) {
    const uintlen_t d = v < def_site.size() ? uintlen_t(def_site[v]) : none_v;
    if (d == none_v || d < window_lo || d >= window_hi) {
      mask[v] = 1; // param / dominator def / outside the window: the
      continue;    // exit state IS the edge state
    }
    mask[v] = extra_fn(v) ? 1 : 0; // window-local: the client's rule
  }
  return mask;
}

} // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_edge_FILE_
