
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

#ifndef MJZ_SRC_OPT_dependence_FILE_
#define MJZ_SRC_OPT_dependence_FILE_
#include "../csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the gcd dependence test ==========================================
   THE MODEL : two accesses to the same array , both constant strides per
   nesting level : a . I + ca and b . I + cb ( I = the loop index vector ) .
   a dependence needs a . I + ca = b . I + cb for some integer I , that is
   ( a - b ) . I = cb - ca : solvable only when the gcd of every coefficient
   difference divides the constant difference . two ranges of the
   coefficients ( one per access ) and the constant difference answer the
   question without any search . returns true when the test PROVES that no
   dependence can exist ( the classic exact answer for the pure affine
   model ) .                                                         */
template <version_t version_v = version_t{}, class A_t, class B_t>
MJZ_CX_FN bool gcd_dependence_impossible(A_t &&coefs_a, B_t &&coefs_b,
                                         int64_t delta) noexcept {
  A_t &&a = std::forward<A_t>(coefs_a);
  B_t &&b = std::forward<B_t>(coefs_b);
  asserts(asserts.assume_rn, std::ranges::size(a) == std::ranges::size(b));
  int64_t gcd{};
  for (uintlen_t level = 0; level < std::ranges::size(a); level++) {
    const int64_t diff = int64_t(a[level]) - int64_t(b[level]);
    gcd = std::gcd(gcd, diff);
  }
  if (!gcd)
    return delta != 0;
  return (delta % gcd) != 0;
}

/* ===== the loop distribution partition ==================================
   THE MODEL : the client supplies the statement level dependence digraph of
   one loop body ( row s = the statements s ' s execution depends on , one
   row per statement -- the forest 's own node_count ( ) is the statement
   count ) , already normalized so every edge x -> y carries
   " x must happen before y " ( flow , anti and carried directions alike ) .
   an edge that points backwards in statement order ( x > y ) is a carried
   or reordered dependence : it can never be split across two loops , so it
   forbids every cut strictly between y and x . cutting at every position
   NOT forbidden by a backward edge is the classic minimal distribution :
     1 . every backward edge stays inside one segment ( forced cuts ) ,
     2 . every edge that does cross segments points forward ( the segment
        loops , run in statement order , respect it ) ,
     3 . ( 1 ) keeps every dependence cycle whole and ( 2 ) keeps the
        segment graph acyclic , both for free .
   THE CUT-INVERSION FIX : the opt-round beltline user found the final walk
   incrementing at the FORBIDDEN cuts -- splitting exactly the carried
   pairs the contract keeps whole -- while this banner 's own summary
   sentence ( and the s17 fuzz oracle , which had codified the inverted
   pole ) agreed with the wrong side . the condition now cuts at the
   NON-forbidden positions ( the numbered contracts above , ALGO.md 's
   " ascending non-forbidden cuts " ) ; the fuzz oracle flipped with it .
   THE ROWS : returns the segment id per statement ( contiguous , 0 based ,
   ascending ) .                                        */
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>>
MJZ_CX_FN std::vector<uintlen_t> calculate_dependence_distribution(
    const basic_forest_t<version_v, R> &dependence_of_statement_) noexcept {
  const uintlen_t statement_count = dependence_of_statement_.node_count();
  std::vector<uintlen_t> segment_of(statement_count, 0);
  if (!statement_count)
    return segment_of;
  const auto dependences = dependence_of_statement_.range();
  // a cut at position c ( between statements c - 1 and c ) is forbidden when
  // a backward edge spans it : the edge dep -> statement ( dep must happen
  // before statement ) with dep > statement forbids c in ( statement , dep ] .
  // the intervals are stabbed with a difference array : every edge marks its
  // span in O ( 1 ) , the prefix sum resolves the forbidden positions in one
  // linear pass ( the old nested span fill was quadratic in the span ) .
  std::vector<uintlen_t> cut_delta(statement_count + 1, 0);
  for (uintlen_t statement = 0; statement < statement_count; statement++) {
    for (uintlen_t dep : dependences[statement]) {
      if (dep <= statement || dep >= statement_count)
        continue;
      cut_delta[statement + 1]++;
      cut_delta[dep + 1]--;
    }
  }
  std::vector<uintlen_t> cut_forbidden(statement_count, 0);
  uintlen_t running{};
  for (uintlen_t position = 0; position < statement_count; position++) {
    running += cut_delta[position];
    cut_forbidden[position] = uintlen_t(running > 0);
  }
  uintlen_t segment_id = 0;
  for (uintlen_t statement = 0; statement < statement_count; statement++) {
    // the cut-inversion fix : a NEW segment starts where a cut is ALLOWED
    // ( no backward edge spans it ) -- the forbidden cuts are exactly the
    // ones a carried dependence refuses to cross .
    if (statement && !cut_forbidden[statement])
      segment_id++;
    segment_of[statement] = segment_id;
  }
  return segment_of;
}
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_dependence_FILE_
