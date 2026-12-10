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

#ifndef MJZ_SRC_OPT_linform_FILE_
#define MJZ_SRC_OPT_linform_FILE_
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::opt_ns {
namespace linform_ns {

// ---------------------------------------------------------------------------
// linform_ns: the linear form, canonically collected
// ---------------------------------------------------------------------------
// THE CONTRACT. A linear form is sum(coeff_i * v_i) + K over a client
// id space (vreg ids, slot ids, any dense vocabulary): lin_form_t
// holds the (id, coeff) terms SORTED BY ID -- the canonical order
// that lets equal chains compare equal -- plus the folded constant,
// all in WRAPPING arithmetic (the two's-complement discipline: +,
// - and *c are exact mod 2^64 and never trap, so collecting a chain
// and re-emitting it is value-preserving). lin_term merges same-id
// terms, deletes zero coefficients, folds constants; lin_coeff
// scales a whole form; lin_equal is the canonical-shape test.
// THE EXPANSION is a callback walk, not a case dispatch: the client
// states, for one id, whether it is a KNOWN CONSTANT (and its
// value) and -- when not -- whether it should ABSORB into an operand
// pair instead of staying a leaf. absorb_fn(id) -> optional
// {neg, lhs, rhs}: the term k*id becomes k*(lhs - neg rhs), each
// side re-walked, and the CLIENT records the absorbed ids itself
// (its `absorbed` list is its own policy table). Everything the
// minijzc linform hard-codes per opcode (Add -> both, Sub ->
// negated right, Mul-by-const -> scaled, Copy -> identity) is one
// absorb callback over this IR's instruction tables; the kernel
// owns only the collection algebra.
// THEORY. Read x - y = x + (-1)*y, a chain of +, - and *c is one
// linear combination, and collecting it sorts terms by id, sums
// like coefficients and folds constants -- the canonical
// representative of the whole commutativity/associativity
// equivalence class (the Alpern-Wegman-Zadeck canonical-form
// discipline), the textual shape a dominator-scoped CSE locks onto
// and the affine recurrence reader (a coefficient on the feedback
// value, one on the induction, the folded constant) consumes.
struct lin_form_t {
  std::vector<std::pair<uintlen_t, int64_t>> t{}; // (id, coeff != 0), sorted
  int64_t c{};
};

// k*v into L: same-id terms merge, a zeroed coefficient deletes
// its term, the list stays sorted by id (insertion into the sorted
// span -- the forms are tiny, the walk is the cost).
MJZ_CX_FN void lin_term(lin_form_t &L, int64_t k, uintlen_t v) noexcept {
  if (k == 0)
    return;
  for (uintlen_t i = 0; i < L.t.size(); ++i) {
    if (L.t[i].first == v) {
      L.t[i].second = int64_t(uint64_t(L.t[i].second) + uint64_t(k));
      if (L.t[i].second == 0)
        L.t.erase(L.t.begin() + std::ptrdiff_t(i));
      return;
    }
  }
  uintlen_t i = 0;
  while (i < L.t.size() && L.t[i].first < v)
    ++i;
  L.t.insert(L.t.begin() + std::ptrdiff_t(i), {v, k});
}

// k*c into L: constants fold into the tail (scaling by k wraps, the
// two's-complement discipline -- exact for every k, c).
MJZ_CX_FN void lin_const(lin_form_t &L, int64_t k, int64_t cv) noexcept {
  L.c = int64_t(uint64_t(L.c) + uint64_t(k) * uint64_t(cv));
}

// k*L into L (a scaled form): every term and the constant scale.
MJZ_CX_FN void lin_scale(lin_form_t &L, int64_t k) noexcept {
  if (k == 0) {
    L.t.clear();
    L.c = 0;
    return;
  }
  L.c = int64_t(uint64_t(L.c) * uint64_t(k));
  for (auto &p : L.t)
    p.second = int64_t(uint64_t(p.second) * uint64_t(k));
}

// the canonical-shape test: same sorted terms, same coefficients,
// same constant (the empty form and the pure constant compare as
// themselves).
MJZ_CX_FN bool lin_equal(const lin_form_t &a, const lin_form_t &b) noexcept {
  if (a.c != b.c || a.t.size() != b.t.size())
    return false;
  for (uintlen_t i = 0; i < a.t.size(); ++i)
    if (a.t[i].first != b.t[i].first || a.t[i].second != b.t[i].second)
      return false;
  return true;
}

// ---------------------------------------------------------------------------
// the expansion walk: collect k*root into L
// ---------------------------------------------------------------------------
// One absorb answer: a NOT-constant id either stays a leaf (holds
// nothing) or dissolves into (lhs, rhs, neg_rhs) -- k*(lhs - neg_rhs)
// -- with both sides re-walked at the SAME coefficient. The client's
// callback states its own absorb policy (single-use gates, scope
// masks, def-before-use indices, the analysis-mode multi-use rule:
// all policy, all client-side -- the kernel never sees an opcode).
struct lin_absorb_t {
  uintlen_t lhs{}, rhs{}; // the dissolved operand pair
  bool neg_rhs{};         // rhs enters negated (the Sub shape)
  bool holds{};           // false: the id stays a leaf
};

// const_fn (id) -> {is_const, value}: the client's known-const table.
// absorb_fn (id) -> lin_absorb_t: the client's dissolve policy.
// The walk is RECURSIVE on the client's own chain shape; the ids it
// dissolved are the client's to record (it drives the callback, so
// it sees every dissolve as it happens -- the minijzc `absorbed` list
// is one push_back away in the lambda).
template <version_t version_v, class Const_fn, class Absorb_fn>
MJZ_CX_FN void lin_expand(lin_form_t &L, int64_t k, uintlen_t v,
                          const Const_fn &const_fn,
                          const Absorb_fn &absorb_fn) noexcept {
  if (v == none_v || k == 0)
    return;
  { // the constant test first: a known const folds, never dissolves
    auto [is_c, cv] = const_fn(v);
    if (is_c) {
      lin_const(L, k, cv);
      return;
    }
  }
  const lin_absorb_t ab = absorb_fn(v);
  if (ab.holds) {
    lin_expand<version_v>(L, k, ab.lhs, const_fn, absorb_fn);
    lin_expand<version_v>(L, ab.neg_rhs ? -k : k, ab.rhs, const_fn, absorb_fn);
    return;
  }
  lin_term(L, k, v); // a leaf: the chain's actual input
}

// ---------------------------------------------------------------------------
// the materialization cost: minimal-instruction count of emitting L
// ---------------------------------------------------------------------------
// THE CONTRACT. What lin_cost prices: the cheapest instruction
// sequence a client that emits Const / Mul-by-const / Add / Sub /
// Copy would need for L (the minijzc lin_emit shape, priced in
// client instructions): the first term is the accumulator seed (a
// bare +v is free, -v costs 0 - v, k*v costs Const + Mul), every
// further term costs one Add/Sub (k = +-1) or Const + Mul + Add/Sub
// (k = else), the constant costs Const + Add, the empty form is one
// Const, a lone +v is one Copy. The prices are the CLIENT's emission
// vocabulary; the kernel prices the canonical sequence every
// term-ordered emission shares.
MJZ_CX_FN uintlen_t lin_cost(const lin_form_t &L) noexcept {
  uintlen_t n = 0, terms = 0;
  bool first = true;
  for (const auto &p : L.t) {
    if (p.second == 0)
      continue;
    ++terms;
    if (first) {
      n += (p.second == 1) ? 0 : 2; // Mul by const k (any sign) or bare v
      first = false;
    } else {
      n += (p.second == 1 || p.second == -1) ? 1 : 3; // (Const+Mul) + Add/Sub
    }
  }
  if (!terms)
    return 1; // a pure constant
  if (L.c != 0)
    n += 2;         // Const + Add
  return n ? n : 1; // a single +x term: one Copy
}

}; // namespace linform_ns
} // namespace mjz::opt_ns
#endif // MJZ_SRC_OPT_linform_FILE_
