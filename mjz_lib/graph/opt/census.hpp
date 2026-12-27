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

#ifndef MJZ_SRC_OPT_census_FILE_
#define MJZ_SRC_OPT_census_FILE_
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// census_ns: the per-var site census + the region masks over it
// ---------------------------------------------------------------------------
// THE CONTRACT. Every IR pass over vregs starts with the SAME three
// flat tables -- def site (the last writer), def block (its row),
// const mask + const value (a def that is a constant) -- and the
// D-audit counted the re-roll five times ( licm 's build_fn ,
// loop_scan , unroll 's UnrScan , rotate 's RotScan , the shared
// readers in between ) . calculate_census_tables states it once :
// ONE pass over the site stream ( the client supplies rows as
// ( block , site ) pairs in block order -- the stream the CSR face
// already speaks ) , the LAST def wins ( the single-def discipline
// the passes assume ) , the const discipline is the client 's own
// predicate ( is_const_site : which site is a constant IS the
// vocabulary ) .
// calculate_defs_in_region_mask : the vreg -> " defined inside the
// region " mask over the census -- one sweep over the table , the
// region 's own block mask the only input . rotate 's
// rot_mark_def_sets , unswitch 's loopdef and the clone mints '
// def-region questions are this mask stated by hand .
// calculate_innermost_first_headers : the innermost-first header
// order over nest depths -- the walk licm and loop_shape both
// rolled ( the tiny pair-sort is the same code twice ) .
// Everything here is INDEX MATH ONLY : no IR , no vocabulary , the
// client 's predicates are parameters . Fuzz ( s70 ) : the census
// vs a spec-coded re-derivation over the same stream ( the naive
// rebuild ) , the masks vs the direct loops , the order vs the
// spec sort -- differential , the family 's own pattern .

// THE CENSUS TABLES. def_site / def_block : the LAST site ( and
// its block ) that defines var v , none_v when never defined .
// const_mask / const_value : v 's def is a constant ( the client 's
// is_const_site predicate ) and its value -- the kc / kv pair every
// pass re-rolled . The stream discipline : block_sites gives each
// block 's site span ; def_of_site / const_of_site / value_of_site
// read one site ( none_v = no def ) -- THE SAME TABLE SHAPES THE
// LIVENESS + INTERFERENCE KERNELS ALREADY SPEAK ( the family face ) .
struct census_t {
  std::vector<uintlen_t> def_site{}, def_block{};
  std::vector<char> const_mask{};
  std::vector<uintlen_t> const_value{};
};

template <version_t version_v = version_t{}>
MJZ_CX_FN census_t calculate_census_tables(const auto &block_sites,
                                           const auto &def_of_site,
                                           const auto &const_of_site,
                                           const auto &value_of_site,
                                           uintlen_t n_vars) noexcept {
  census_t C{};
  C.def_site.assign(n_vars, none_v);
  C.def_block.assign(n_vars, none_v);
  C.const_mask.assign(n_vars, 0);
  C.const_value.assign(n_vars, 0);
  const uintlen_t nb = uintlen_t(block_sites.size());
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t begin = uintlen_t(block_sites[b].first);
    const uintlen_t end = uintlen_t(block_sites[b].second);
    for (uintlen_t i = begin; i < end && i < def_of_site.size(); ++i) {
      const uintlen_t d = uintlen_t(def_of_site[i]);
      if (d >= n_vars)
        continue;        // no def at this site ( or junk ) : untouched
      C.def_site[d] = i; // the LAST def wins ( single-def discipline )
      C.def_block[d] = b;
      C.const_mask[d] = (i < const_of_site.size() && const_of_site[i]) ? 1 : 0;
      C.const_value[d] =
          (i < value_of_site.size()) ? uintlen_t(value_of_site[i]) : 0;
    }
  }
  return C;
}

// THE REGION MASK : which vars are defined inside the region 's
// block mask . One sweep over the census , the region mask the
// only input ; junk block ids stay out ( def_block == none_v ) .
template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<char>
    calculate_defs_in_region_mask(const census_t &C,
                                  const auto &in_region) noexcept {
  const uintlen_t nv = uintlen_t(C.def_block.size());
  std::vector<char> out(nv, 0);
  for (uintlen_t v = 0; v < nv; ++v) {
    const uintlen_t b = C.def_block[v];
    if (b == none_v)
      continue;
    if (b < in_region.size() && in_region[b])
      out[v] = 1;
  }
  return out;
}

// THE INNERMOST-FIRST HEADER ORDER. inner[] : each header 's inner
// representative ( inner[h] == h -- the header IS its innermost
// loop ) ; nest[] : the nesting depth . The order : innermost
// ( deepest ) first -- the walk every loop pass opens with . The
// sort is STABLE for equal depths ( the headers enter ascending )
// -- ids ascend within a depth , the licm walk 's own behavior .
template <version_t version_v = version_t{}>
MJZ_CX_FN std::vector<uintlen_t>
    calculate_innermost_first_headers(const auto &inner,
                                      const auto &nest) noexcept {
  const uintlen_t n = uintlen_t(inner.size());
  std::vector<uintlen_t> headers{};
  for (uintlen_t h = 0; h < n; ++h)
    if (h < inner.size() && uintlen_t(inner[h]) == h)
      headers.push_back(h);
  const auto depth_of = [&](uintlen_t h) noexcept -> uintlen_t {
    return h < uintlen_t(nest.size()) ? uintlen_t(nest[h]) : uintlen_t(0);
  };
  // the stable sort : deepest first , ids ascend within a depth ( the
  // headers were pushed ascending ) . the retired exchange sort did
  // non-adjacent swaps -- a deeper id hopped OVER a same-depth mate
  // and the promised tie order was lost ( nest = [1,2,1,9] answered
  // [3,1,2,0] , id 2 before same-depth id 0 ) . O ( H log H ) , not
  // the exchange sort 's O ( H ^ 2 ) .
  std::stable_sort(headers.begin(), headers.end(),
                   [&](uintlen_t a, uintlen_t b) noexcept {
                     return depth_of(a) > depth_of(b);
                   });
  return headers;
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_census_FILE_
