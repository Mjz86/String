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

#ifndef MJZ_SRC_OPT_fix_FILE_
#define MJZ_SRC_OPT_fix_FILE_
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// fix_ns: the bounded-round monotone fixpoint driver
// ---------------------------------------------------------------------------
// THE CONTRACT. A client transfer (one full sweep over its sites) is
// REPEATED until a quiet round (nothing changed) or the round cap:
// a fact MADE by round k is visible to round k+1 because the client
// re-collects its seeds at each round head (rebuild_fn -- the
// known-const table rebuilt from every Const def, the def tables
// rebuilt after a hoist removed one). The driver owns ONLY the
// loop: the rebuild, the sweep order and the cap are parameters.
//   step_fn(round) -> bool changed   (the client's whole round)
//   max_rounds                        (the patience cap -- policy)
// THE RETURN. The driver returns the rounds that RAN, quiet-round
// exit included in the count discipline the minijzc fold states
// (changed_any mirrors "any round changed something"; a quiet
// FIRST round runs and reports zero). The caller decides what to
// report (the pipeline driver's own os.iters).
// THEORY. Monotone descent (each rewrite moves a fact strictly up
// the client's lattice) bounds the rounds by the fact count; the
// cap is belt and braces for the pathological phi chains. The exact
// round count is OBSERVABLE (it feeds the outer fixpoint), so the
// driver pins it: rounds counts the rounds that CHANGED something;
// the quiet round that terminates the sweep ran but does not count
// (the fold's own discipline -- a quiet first round returns zero
// rounds and the pass reports no-change).
struct fix_result_t {
  uintlen_t rounds{}; // the rounds that changed something
  uintlen_t sweeps{}; // every round that ran, quiet one included
  bool changed_any{}; // did any round change something
};

template <version_t version_v = version_t{}, class Step_fn>
MJZ_CX_FN fix_result_t run_fixpoint(const Step_fn &step_fn,
                                    uintlen_t max_rounds) noexcept {
  fix_result_t R{};
  for (uintlen_t r = 0; r < max_rounds; ++r) {
    ++R.sweeps;
    if (!step_fn(r)) {
      break; // a quiet round: nothing this pass can see is left
    }
    R.rounds = r + 1;
    R.changed_any = true;
  }
  return R;
}

// ---------------------------------------------------------------------------
// the seed-rebuild face: the two-callback driver
// ---------------------------------------------------------------------------
// THE CONTRACT. The fold's own round shape, stated once: each round
// begins with the client REBUILDING its seed table (rebuild_fn --
// the known-const scan), then the sweep (step_fn). The driver calls
// rebuild before every step, so a fact made by round k is visible to
// round k+1 -- the fixpoint discipline above, with the rebuild made
// explicit (the one place the minijzc fold hand-rolls the pair).
template <version_t version_v = version_t{}, class Rebuild_fn, class Step_fn>
MJZ_CX_FN fix_result_t run_fixpoint_rebuild(const Rebuild_fn &rebuild_fn,
                                            const Step_fn &step_fn,
                                            uintlen_t max_rounds) noexcept {
  fix_result_t R{};
  for (uintlen_t r = 0; r < max_rounds; ++r) {
    ++R.sweeps;
    rebuild_fn(r);
    if (!step_fn(r)) {
      break; // quiet: the rebuilt table says nothing more moves
    }
    R.rounds = r + 1;
    R.changed_any = true;
  }
  return R;
}

} // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_fix_FILE_
