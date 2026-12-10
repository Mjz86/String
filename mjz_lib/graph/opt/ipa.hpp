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

#ifndef MJZ_SRC_OPT_ipa_FILE_
#define MJZ_SRC_OPT_ipa_FILE_
#include "../use_lists.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::opt_ns {
namespace gns = ::mjz::graph_ns;

// ---------------------------------------------------------------------------
// ipa_ns::calculate_live_params: the interprocedural liveness
// fixpoint (dead arguments)
// ---------------------------------------------------------------------------
// alive[g][p] starts from the HARD roots (operands, observed
// values, surviving base vars -- client policy) and grows through
// the SOFT edges: param p of g forwarded as argument q of a call
// to h is alive once h's q is alive (or h is not a candidate, so
// its params can never die). The least fixpoint -- alive only
// grows -- is unique regardless of visit order.
struct soft_edge_t {
  uintlen_t h{}, q{}; // forwarded to (fn h, argument q)
};
// THE DRIVER: the reverse caller rows + the dedup worklist replace
// the round robin's whole-space sweeps. Each eligible fn is seeded
// once (its own scan); a scan that flips any param re queues the
// fn's callers -- exactly the fns whose soft edges watch it. A junk
// q on an eligible h never fires (junk tolerance); a non-candidate
// callee is hard alive; the pending flag dedups the ring while
// alive itself is the ever-marked face (an alive param is never
// rescanned).
template <version_t version_v>
MJZ_CX_FN void
calculate_live_params(const auto &eligible, const auto &softs,
                      std::vector<std::vector<char>> &alive) noexcept {
  const uintlen_t n = uintlen_t(eligible.size());
  // the caller rows, count then fill (the CSR discipline): the last
  // caller row dedups g per callee in both walks, so each row is the
  // ascending distinct caller list -- the census's own caller face.
  std::vector<uintlen_t> caller_row(n + 1, 0);
  std::vector<uintlen_t> last_caller(n, uintlen_t(-1));
  for (uintlen_t g = 0; g < n; ++g) {
    if (!eligible[g])
      continue;
    for (uintlen_t p = 0; p < alive[g].size(); ++p)
      for (const soft_edge_t &s : softs[g][p])
        if (s.h < n && last_caller[s.h] != g) {
          last_caller[s.h] = g;
          ++caller_row[s.h + 1];
        }
  }
  for (uintlen_t h = 0; h < n; ++h)
    caller_row[h + 1] += caller_row[h];
  std::vector<uintlen_t> callers_of(caller_row[n], uintlen_t(-1));
  {
    std::vector<uintlen_t> fill(caller_row.begin(), caller_row.end() - 1);
    std::ranges::fill(last_caller, uintlen_t(-1));
    for (uintlen_t g = 0; g < n; ++g) {
      if (!eligible[g])
        continue;
      for (uintlen_t p = 0; p < alive[g].size(); ++p)
        for (const soft_edge_t &s : softs[g][p])
          if (s.h < n && last_caller[s.h] != g) {
            last_caller[s.h] = g;
            callers_of[fill[s.h]++] = g;
          }
    }
  }
  gns::dedup_worklist_t<version_v> work{n};
  for (uintlen_t g = 0; g < n; ++g)
    if (eligible[g])
      work.push(g);
  while (work.has_next()) {
    const uintlen_t g = work.pop_next();
    bool flipped = false;
    for (uintlen_t p = 0; p < alive[g].size(); ++p) {
      if (alive[g][p])
        continue;
      for (const soft_edge_t &s : softs[g][p]) {
        // feeds a LIVE param (or a non-candidate callee)
        if (!(s.h < n && eligible[s.h]) ||
            (s.q < alive[s.h].size() && alive[s.h][s.q])) {
          alive[g][p] = 1;
          flipped = true;
          break;
        }
      }
    }
    if (flipped)
      for (uintlen_t i = caller_row[g]; i < caller_row[g + 1]; ++i)
        work.push(callers_of[i]);
  }
}

// ---------------------------------------------------------------------------
// ipa_ns::calculate_call_site_census: the site census (the shared
// IPA spine, stated generically)
// ---------------------------------------------------------------------------
// THE CONTRACT. The three IPA walks (argpromo / constcall /
// fnspec) all begin with the SAME census: every call site in the
// caller window (caller, site, callee), the callee ids dense over
// the window, the clone tail excluded (each pass's census runs on
// the ORIGINAL program -- the minijzc ipa_sites.hpp lift, with the
// IR types gone: the client supplies the site rows as (caller,
// site, callee) triples and the eligibility of each site's callee
// -- a callee out of the window, or the site's arity gate, is
// client policy). The kernel returns the census: the site list,
// per-callee site counts, and the per-callee caller sets -- the
// three passes' own acceptance gates consume these.
// THEORY. The census is one sweep over the site rows; grouping by
// callee is a counting sort over the dense callee ids (the window
// size bounds it), so the census order (caller ascending, site
// ascending within the caller -- the code order) is preserved
// inside every group: the passes' own deterministic walks ride it.
struct ipa_census_t {
  // the sites, in (caller, site) order: (caller, site, callee)
  std::vector<std::array<uintlen_t, 3>> sites{};
  // per callee: its site indices into `sites` (in census order)
  std::vector<std::vector<uintlen_t>> sites_of{};
  // per callee: the distinct callers (ascending, deduped)
  std::vector<std::vector<uintlen_t>> callers_of{};
};

template <version_t version_v>
MJZ_CX_FN ipa_census_t calculate_call_site_census(
    const auto &site_rows, uintlen_t n_callees) noexcept {
  ipa_census_t C{};
  C.sites.reserve(site_rows.size());
  for (const auto &r : site_rows)
    C.sites.push_back({uintlen_t(r[0]), uintlen_t(r[1]), uintlen_t(r[2])});
  C.sites_of.assign(n_callees, {});
  C.callers_of.assign(n_callees, {});
  for (uintlen_t i = 0; i < C.sites.size(); ++i)
    if (C.sites[i][2] < n_callees)
      C.sites_of[C.sites[i][2]].push_back(i);
  for (uintlen_t g = 0; g < n_callees; ++g) {
    for (const auto &i : C.sites_of[g]) {
      const uintlen_t caller = C.sites[i][0];
      if (C.callers_of[g].empty() || C.callers_of[g].back() != caller)
        C.callers_of[g].push_back(caller); // ascending: deduped by
    }                                      // the census order itself
  }
  return C;
}

};     // namespace mjz::opt_ns
#endif // MJZ_SRC_OPT_ipa_FILE_
