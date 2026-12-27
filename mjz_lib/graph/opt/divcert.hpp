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

#ifndef MJZ_SRC_OPT_divcert_FILE_
#define MJZ_SRC_OPT_divcert_FILE_
#include "../../uintN.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// divcert_ns: the magic-number exactness certificate, stated pure
// ---------------------------------------------------------------------------
// THE CONTRACT. Given a divisor D and a candidate reciprocal
// (m, s) -- m slightly OVER-estimating 2^s / D -- the certificate
// says whether floor(n * m / 2^s) == floor(n / D) for EVERY n in
// [0, 2^63]: eps = m*D - 2^s must be >= 0 (the reciprocal never
// under-shoots), and M' * eps < m, where M' = (2^63 + 1) / D is the
// largest n whose product with m could overflow the budget (the
// classical Granlund-Montgomery exactness theorem, cf. Hacker's
// Delight ch. 10 -- the inequality is the exactness gate). All in
// 128-bit unsigned arithmetic; every term fits (m < 2^64, D < 2^63,
// s <= 127, so m*D < 2^127 and M' * eps < m < 2^64 bounds the
// second product's operand well inside).
// THE SPLIT from the minijzc pass: the pass OWNS the lowering
// (the sign fixups, the power-of-two bias schedule -- x86-shaped
// policy) and pulls the reciprocal from the lib's own wide
// arithmetic; this kernel owns ONLY the certificate check, so any
// backend's candidate (its own table, a precomputed seed, a
// different generator) can be validated by the same call.
// THEORY. With q = floor(n/D) and q' = floor(n*m / 2^s), the
// error n*m - q'*2^s is at least (n mod D) * m / D bounded by eps
// terms; the certificate M'*eps < m is exactly the condition that
// the accumulated underestimate never reaches one unit of D for
// the largest audited dividend -- the 119M brute-force window the
// minijzc pass ran it against.
template <version_t version_v = version_t{}>
MJZ_CX_FN bool check_exactness(uint64_t m, uint32_t s, uint64_t D) noexcept {
  if (D == 0)
    return false; // no certificate over a zero divisor
  if (s >= 128)
    return false; // no certificate over an overflowing shift
  using u128 = mjz::uintN_t<version_v, 128>;
  const u128 prod = u128(m) * u128(D);
  const u128 two_s = u128(1) << s;
  if (prod < two_s)
    return false; // eps < 0: the reciprocal under-shoots
  const u128 eps = prod - two_s;
  const u128 Mp = ((u128(1) << 63) + u128(1)) / u128(D);
  return u128(Mp) * eps < u128(m);
}

// ---------------------------------------------------------------------------
// the candidate gate: is (m, s) valid AT ALL for the 2^63 dividend
// window?
// ---------------------------------------------------------------------------
// THE CONTRACT. A usable candidate must fit the 64-bit emission (m
// lands in one register), shift inside the sanded range (the mulhi
// discipline: s >= 64 so the high word carries the quotient, s <
// 128 so the shift stays a machine shift), and hold the exactness
// certificate. Powers of two and tiny divisors are the caller's
// separate paths (shifts only / the guard set) -- the kernel never
// assumes them.
template <version_t version_v = version_t{}>
MJZ_CX_FN bool check_candidate(uint64_t m, uint32_t s, uint64_t D) noexcept {
  if (m == 0)
    return false;
  if (s < 64 || s > 127)
    return false;
  return check_exactness<version_v>(m, s, D);
}

} // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_divcert_FILE_
