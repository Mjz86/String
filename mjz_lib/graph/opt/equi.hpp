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

#ifndef MJZ_SRC_OPT_equi_FILE_
#define MJZ_SRC_OPT_equi_FILE_
#include "base.hpp"
#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// equi_ns::refine_by_keys: class refinement over serial keys
// (identical-code folding)
// ---------------------------------------------------------------------------
// One refinement round: every candidate joins the class of the
// FIRST candidate with an equal key (rep-of-first-equal), changed
// reported against the previous map. The caller seeds with
// wildcarded keys, then re-serializes with the CURRENT
// representatives until a round changes nothing (the verified
// fixpoint the fold commits at) or the round cap declines. The
// keys are opaque -- what "identical" means is the client's
// serialization policy; the grouping is the algorithm.
// the face : keys COVERS [0, n) ( the retired raw-pointer keys +
// pairwise scan was the family 's one off-canon site -- a nullable
// pointer , no version_v , O ( n ^ 2 ) ) . the grouping is ONE stable
// sort of the candidates by ( key , id ) : a run of equal keys answers
// its lowest id as the class head -- exactly the rep-of-first-equal
// contract the pairwise walk gave , at O ( n log n ) .
template <version_t version_v>
MJZ_CX_FN bool refine_by_keys(std::span<const uint64_t> keys, const auto &cand,
                              std::vector<uintlen_t> &rep) noexcept {
  const uintlen_t n = uintlen_t(rep.size());
  std::vector<uintlen_t> by_key{}; // the candidates , id-ascending
  for (uintlen_t f = 0; f < n; ++f)
    if (f < uintlen_t(cand.size()) && cand[f])
      by_key.push_back(f);
  std::stable_sort(
      by_key.begin(), by_key.end(),
      [&](uintlen_t a, uintlen_t b) noexcept { return keys[a] < keys[b]; });
  std::vector<uintlen_t> nrep(n);
  for (uintlen_t f = 0; f < n; ++f)
    nrep[f] = f;
  for (uintlen_t i = 0; i < by_key.size();) {
    // one run of equal keys : the head is the run 's lowest id ( the
    // stable sort kept the entry order inside the run )
    uintlen_t j = i + 1;
    while (j < by_key.size() && keys[by_key[j]] == keys[by_key[i]])
      ++j;
    const uintlen_t head = by_key[i];
    for (uintlen_t k = i; k < j; ++k)
      nrep[by_key[k]] = head;
    i = j;
  }
  bool changed = false;
  for (uintlen_t f = 0; f < n; ++f)
    if (f < uintlen_t(cand.size()) && cand[f])
      changed |= (nrep[f] != rep[f]);
  rep = std::move(nrep);
  return changed;
}

};     // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_equi_FILE_
