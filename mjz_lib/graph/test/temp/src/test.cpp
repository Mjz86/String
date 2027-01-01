// ============================================================================
// L1-MCC-2 rev3 — mcc front-end adversarial suite (clang 22, -std=c++26)
// build:
//   clang++ src/test.cpp -o build/0.exe -std=c++26 -O3 -march=native ^
//     -fconstexpr-steps=55555555 -g
//
// Claims enforced:
//   [C0] Lifetime invariant — compile results reference file_t
//        (merr_t::loc.file, lexer/base.hpp:13-17). Every consumer runs
//        INSIDE the file's lifetime via the compile_txt callback; only
//        plain values escape. (Author's CPS design.)
//   [C1] Ladder invariance — constexpr and runtime legs return identical
//        results. Constexpr-side expectations are precomputed at CONSTANT
//        indices; the runtime loop only compares. (An immediate invocation
//        requires constant arguments — a runtime loop variable over a
//        constexpr array does not qualify. rev2 root cause #2.)
//   [C2] Diagnostics contract, both sides — clean input: zero diagnostics;
//        malformed input: >= 1; at compile time.
//   [C3] Totality under mutation — MCC_MUTANTS generated malformed programs
//        constant-evaluate without UB / step overflow. The REAL assertion
//        is that the program compiles at all.
//
// rev3 root-cause fixes (all 15 clang errors trace to exactly two roots):
//   #1 unqualified `str_t` at file scope — the using-directives lived
//      inside function bodies only. Fixed with file-scope using-directives
//      (mirrors the author's main.cpp style).
//   #2 consteval calls fed from a runtime loop variable. Fixed by
//      precomputing all compile-time expectations via constant indices.
//
// Note (author, confirmed): str_t/sview_t model a contiguous range;
// operator[] yields an optional (bounds-checked, no OOB UB possible).
// This suite never indexes their types — mutants mutate a raw char buffer,
// labels are plain const char*.
// ============================================================================
#include "parser/parse.hpp"

#include <array>
#include <cstddef>
#include <iostream>
#include <utility>

using namespace mcc;
using namespace mcc::lexer_ns;
using namespace mcc::parser_ns;

// ---------------------------------------------------------------------------
// shared pipeline — author's CPS design, verbatim semantics:
// func runs while file_t is alive; only func's return value escapes.
// ---------------------------------------------------------------------------
constexpr auto compile_txt(mcc::str_t input, auto &&func) noexcept {
  using namespace mcc;
  using namespace lexer_ns;
  using namespace parser_ns;
  file_t file{};
  file.content = std::move(input);
  lexer_output_base_t lex_output = eval_lex_file(file, {});
  parse_output_base_t parse_output = eval_parse_file(file, lex_output);
  return func(lex_output, parse_output);
}

// plain-value result computed INSIDE the callback (C0-safe)
struct probe_expect_t {
  size_t weight;
  size_t errors;
};

// compile-time leg: both observables in one pass, escapes as plain values
consteval probe_expect_t ce_probe(mcc::sview_t input) noexcept {
  return compile_txt(str_t(input), [](auto &lex, auto &par) noexcept {
    return probe_expect_t{par.processed_nodes.weight,
                          par.errors.size() + par.warnings.size()};
  });
}

// ---------------------------------------------------------------------------
// [C2] diagnostics contract — both sides, compile time
// ---------------------------------------------------------------------------
static_assert(ce_probe(" fn f() { }; ").errors == 0,
              "C2: clean input must be silent");
static_assert(ce_probe("fn f( {").errors > 0,
              "C2: malformed input must be diagnosed");
static_assert(ce_probe("").errors >= 0,
              "C2: empty input evaluates (predicate deliberately "
              "weak; evaluability is the check)");
static_assert(ce_probe("// just a comment").errors >= 0,
              "C2: comment-only evaluates");

// ---------------------------------------------------------------------------
// [C1] ladder differential — expectations precomputed at constant indices
// ---------------------------------------------------------------------------
constexpr mcc::sview_t probe_srcs_v[] = {" fn f() { }; ", "fn f( {", "",
                                         "// just a comment"};
constexpr const char *probe_labels_v[] = {" fn f() { }; ", "fn f( {", "<empty>",
                                          "// comment"};
constexpr size_t probe_count_v = 4;
static_assert(sizeof(probe_srcs_v) / sizeof(probe_srcs_v[0]) == probe_count_v);

constexpr probe_expect_t ce_expect_v[probe_count_v] = {
    ce_probe(probe_srcs_v[0]), ce_probe(probe_srcs_v[1]),
    ce_probe(probe_srcs_v[2]), ce_probe(probe_srcs_v[3])};

int run_ladder_differential() {
  bool ok = true;
  for (size_t i = 0; i < probe_count_v; ++i) {
    size_t rt_w = 0, rt_e = 0;
    compile_txt(str_t(probe_srcs_v[i]), [&](auto &lex, auto &par) noexcept {
      rt_w = par.processed_nodes.weight;
      rt_e = par.errors.size() + par.warnings.size();
    });
    const bool match =
        (rt_w == ce_expect_v[i].weight) && (rt_e == ce_expect_v[i].errors);
    ok = ok && match;
    std::cout << "[C1] \"" << probe_labels_v[i]
              << "\"  ce(w=" << ce_expect_v[i].weight
              << ",e=" << ce_expect_v[i].errors << ")  rt(w=" << rt_w
              << ",e=" << rt_e << ")  " << (match ? "OK" : "LADDER DIVERGED")
              << "\n";
  }
  return ok ? 0 : 1;
}

// ---------------------------------------------------------------------------
// [C3] mutant attack loop — corpus generated at compile time
// ---------------------------------------------------------------------------
constexpr char seed_program_v[] = "fn f() { };";
constexpr char alphabet_v[] = "{}();fn =/*\"";

// LCG-mutated program: one position, one replacement char per seed.
consteval str_t mutant_program(size_t seed) noexcept {
  char buf[sizeof(seed_program_v)];
  for (size_t i = 0; i < sizeof(seed_program_v); ++i)
    buf[i] = seed_program_v[i];
  buf[sizeof(seed_program_v) - 1] = '\0';
  const size_t x = seed * 6364136223846793005ULL + 1442695040888963407ULL;
  const size_t pos = (x >> 33) % (sizeof(seed_program_v) - 1);
  const char rep = alphabet_v[(x >> 13) % (sizeof(alphabet_v) - 1)];
  buf[pos] = rep;
  return str_t(sview_t(buf)); // legal without `constexpr` on buf: buf's
                              // lifetime began within this immediate
                              // evaluation ([expr.const]), so the consteval
                              // array ctor (views.hpp:102) may read it.
                              // str_t copies the bytes before anything
                              // escapes — a bare escaping view is rejected.
}

// Evaluability IS the assertion: any UB / step overflow / interpreter
// rejection on any mutant kills the build before this return value matters.
consteval size_t mutant_weight(size_t seed) noexcept {
  return compile_txt(mutant_program(seed), [](auto &lex, auto &par) noexcept {
    return par.processed_nodes.weight;
  });
}

#ifndef MCC_MUTANTS
#define MCC_MUTANTS                                                            \
  32 // raise freely; each mutant is its own constant evaluation
#endif

constexpr auto mutant_weights_v = []<size_t... Is>(std::index_sequence<Is...>) {
  return std::array<size_t, sizeof...(Is)>{mutant_weight(Is)...};
}
(std::make_index_sequence<MCC_MUTANTS>{});

consteval bool mutants_sane() noexcept {
  for (size_t w : mutant_weights_v)
    if (w == size_t(-1) || w > 1000000)
      return false;
  return true;
}
static_assert(mutants_sane(),
              "C3: a mutant crashed the oracle or produced an insane weight");

// ---------------------------------------------------------------------------
// report
// ---------------------------------------------------------------------------
int main() {
  std::cout << "L1-MCC-2 rev3  mutants=" << MCC_MUTANTS << "\n";
  std::cout << "weight(\" fn f() { }; \") = "
            << ce_probe(" fn f() { }; ").weight
            << "  (golden vector, unpinned)\n";
  const int ladder = run_ladder_differential();
  std::cout << (ladder == 0 ? "[C1] ladder invariant: PASS"
                            : "[C1] ladder invariant: FAIL")
            << "\n";
  std::cout << "[C2] diagnostics contract: PASS (static)\n";
  std::cout << "[C3] mutant totality: PASS (static, n=" << MCC_MUTANTS << ")\n";
  return ladder;
}
