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
// usage_patchbay.hpp -- "patchbay": a modular-synthesizer patch-bay manager
// over the mjz tuple + utility family (aggregate_tuple.hpp, tuple.hpp,
// packings.hpp, optional_ref.hpp, releasers.hpp, traits.hpp). first-time
// user; every expected answer below was hand-derived on paper BEFORE the
// first run (the derivations live in this header and in the check names).
//
// THE PATCH: "PLUCK" -- 4 modules, 2 oscillators + 1 filter + 1 envelope:
//   OSC1 {detune_cents = -7, mix = 0.8f, wave = 2 (saw)}
//   OSC2 {detune_cents = +7, mix = 0.6f, wave = 0 (sine)}
//   FLT {cutoff_hz = 2200.0f, resonance = 0.75f}
//   ENV {attack_ms = 2.5f, decay_ms = 240.0f, sustain = 0.5f,
//        release_ms = 120.0f}
// A (cv, gate, note) triple moves through the chain (tuple.hpp's tuple_t);
// each module's knobs live in a settings aggregate read through
// aggregate_tuple.hpp; the patch save blob is packed bit-exactly with
// packings.hpp's unaligned_holder_t; a cable jack is a connected-cable
// handle (optional_ref.hpp's optional_ref_t); tearing the patch down runs
// in reverse order (releasers.hpp's releaser_t / conditional_releaser_t).
//
// HAND-DERIVATION SUMMARY (paper, before the first run):
// * float bit patterns (IEEE-754 binary32, sign|8 exp|23 mantissa):
//   4.7f:    4.7/4=1.175=1.00101100110011001100110|0110..b, exp=129
//                                                         -> 0x40966666
//   2200.0f: 2200=0x898=100010011000b=1.00010011000b*2^11, exp=138=0x8A,
//            mantissa=00010011000<<12=0x098000             -> 0x45098000
//   0.75f:   1.1b*2^-1, exp=126, mantissa 0x400000        -> 0x3F400000
//   0.8f:    0.8=0.11001100...b (1100 repeating), rounded 24-bit mantissa
//            10011001100110011001101, exp=126             -> 0x3F4CCCCD
//   0.6f:    0.6=0.10011001...b (1001 repeating), rounded  -> 0x3F19999A
//   2.5f:    1.01b*2^1, exp=128                           -> 0x40200000
//   240.0f:  1.111b*2^7, exp=134                          -> 0x43700000
//   0.5f:    1.0b*2^-1, exp=126, mantissa 0               -> 0x3F000000
//   120.0f:  1.111b*2^6, exp=133                          -> 0x42F00000
// * the packed save blob (40 bytes, #pragma pack(1), little-endian host):
//   [0..1]="PL", [2..5]=cutoff 00 80 09 45, [6..9]=reso 00 00 40 3f,
//   [10..11]=detune1 f9 ff (-7 int16), [12..13]=detune2 07 00,
//   [14..17]=mix1 cd cc 4c 3f, [18..21]=mix2 9a 99 19 3f,
//   [22]=wave1 02, [23]=wave2 00, [24..27]=attack 00 00 20 40,
//   [28..31]=decay 00 00 70 43, [32..35]=sustain 00 00 00 3f,
//   [36..39]=release 00 00 f0 42. sizeof == 40, alignof == 1 (the same
//   fields unpacked need 44 bytes: a 2-byte hole before cutoff + a 2-byte
//   hole before attack). the wire copy is the same fields big-endian:
//   cutoff -> 45 09 80 00, resonance -> 3f 40 00 00.
// * the cv/gate/note chain sorts lexicographically (tuple_t's operator<=>,
//   element 0 first): F4{0.0f,false,0} < F3{4.7f,false,69} <
//   F2{4.7f,true,60} < F1{4.7f,true,69} < F0{4.9f,true,69} -- i.e. the
//   reverse of insertion order.
// * a releaser_t<Lambda, A, B, C, D> hands its resources to the lambda in
//   FORWARD index order (read off the recursive call() in releasers.hpp:
//   call() -> call(get<0>) -> ... -> lambda(get<0>,get<1>,get<2>,get<3>)),
//   while four NESTED releasers unwind in REVERSE construction order
//   (ENV, FLT, OSC2, OSC1) -- that reverse unwinding IS the teardown.
// * rotates (packings.hpp bit_rotate_t): rotl(0x97,3)=0xBC,
//   rotr(0x97,3)=0xF2 (first paper pass said 0xE2 -- MY arithmetic slip;
//   low 3 bits 111 wrap to the TOP: 111|10010 -> 1111 0010),
//   0x97 <<= 4 -> 0x79; bit_reverse(0x97)=0xE9 (traits.hpp).
//   (the run confirmed the lib; the derivation was fixed, not the lib)
//
// THE AGGREGATE-TUPLE KNOB (honest findings, pre-derived on paper):
// * MJZ_aggregate_tuple_workaround defaults to FALSE (all_macors.hpp:139)
//   -- with it off, is_small_aggregate_c is unconditionally false
//   (aggregate_tuple.hpp:1747, the "concept ... = false;" line) and NO
//   aggregate gets a tuple protocol.
// * We flip it ON below (before the first include) because that is the
//   knob's documented purpose. BUT: with it ON, every PUBLIC aggregate face
//   (mjz::get<I>(aggregate), mjz::tuple_size<aggregate>,
//   is_small_aggregate_c<aggregate>) is a HARD COMPILE ERROR on BOTH
//   g++ 14.2 and clang 19.1.7: the size-detection concept binds wrong-arity
//   structured bindings inside a lambda body (aggregate_tuple.hpp:1358-59,
//   "only 1 name provided ... decomposes into 3 elements"), which C++20
//   compilers treat as a hard error, not a substitution failure. the
//   author knows (all_macors.hpp:135: "dosent work in gcc :(").
// * Additionally the shipped header did not include traits.hpp (where
//   get_invalid_T_obj lives, traits.hpp:192) -- fixed this session by
//   adding the include at aggregate_tuple.hpp:24 (compile-breaking).
// * The ONE working aggregate face is the internal, arity-explicit
//   aggregate_ns_::get_sized<i, n>(obj) (the structured-binding ladder)
//   -- the demo reads and writes every knob through it, cross-checked
//   against native structured bindings.
//
// (graph-side note: mjz_lib/graph/test/graph_fuzz/sequence/
// s91_sequenced_tuple.hpp is the graph family's toposort TUPLE wrapper --
// a different "tuple" concept, deliberately not used here.)

#ifndef MJZ_USERS_USAGE_PATCHBAY_FILE_
#define MJZ_USERS_USAGE_PATCHBAY_FILE_

// THE STANDALONE KNOBS ( the 49th round , the per-file TU ask ) : in
// the all_users aggregate these two ride all_users ' own preamble ,
// BEFORE any mjz include ( the knob order rule ) -- the standalone
// door ( the generated wrapper TU ) owed the same pair or the
// aggregate faces compile differently and the demo dies on
// aggregate_ns_ . ifndef-guarded : the aggregate ' s own defines win
// there ( same values ) , the standalone gets the working face .
#ifndef MJZ_WITH_iostream
#define MJZ_WITH_iostream true
#endif
#ifndef MJZ_DO_DEBUG_COUT
#define MJZ_DO_DEBUG_COUT 1
#endif

// the knob must be defined BEFORE the first mjz include (all_macors.hpp
// defaults it to false). see the header comment for what it toggles.
#define MJZ_aggregate_tuple_workaround true

#include "../../../aggregate_tuple.hpp" // also pulls memories/packings/releasers
#include "../../../optional_ref.hpp"
#include "../../../packings.hpp"
#include "../../../releasers.hpp"
#include "../../../traits.hpp"
#include "../../../tuple.hpp"

namespace patchbay_demo {
using namespace mjz;
using ull = unsigned long long;

inline uintlen_t g_checks = 0;
inline uintlen_t g_failed = 0;
inline void check(const char *what, bool ok) noexcept {
  ++g_checks;
  std::printf("  [%s] check %2llu: %s\n", ok ? "PASS" : "FAIL", (ull)g_checks,
              what);
  if (!ok) {
    ++g_failed;
  }
}

// ------------------- the "PLUCK" patch data (hand) ----------------------
struct osc_t { // one oscillator's knob set (an aggregate)
  int16_t detune_cents;
  float mix;
  uint8_t wave;
};
struct filter_t { // the filter's knob set
  float cutoff_hz;
  float resonance;
};
struct env_t { // the envelope's knob set (4 knobs)
  float attack_ms;
  float decay_ms;
  float sustain;
  float release_ms;
};
inline constexpr osc_t osc1{-7, 0.8f, 2}; // saw, slightly flat
inline constexpr osc_t osc2{+7, 0.6f, 0}; // sine, slightly sharp
inline constexpr filter_t flt{2200.0f, 0.75f};
inline constexpr env_t envp{2.5f, 240.0f, 0.5f, 120.0f};

// hand-derived bit patterns of every float knob (see header comment):
inline constexpr uint32_t BITS_4p7 = 0x40966666u;
inline constexpr uint32_t BITS_2200 = 0x45098000u;
inline constexpr uint32_t BITS_0p75 = 0x3F400000u;
inline constexpr uint32_t BITS_0p8 = 0x3F4CCCCDu;
inline constexpr uint32_t BITS_0p6 = 0x3F19999Au;
inline constexpr uint32_t BITS_2p5 = 0x40200000u;
inline constexpr uint32_t BITS_240 = 0x43700000u;
inline constexpr uint32_t BITS_0p5 = 0x3F000000u;
inline constexpr uint32_t BITS_120 = 0x42F00000u;

// the (cv, gate, note) chain -- 5 frames, insertion order F0..F4:
inline constexpr std::array<mjz::tuple_t<float, bool, uint8_t>, 5> chain{{
    mjz::tuple_t<float, bool, uint8_t>{4.9f, true, uint8_t{69}},  // F0
    mjz::tuple_t<float, bool, uint8_t>{4.7f, true, uint8_t{69}},  // F1
    mjz::tuple_t<float, bool, uint8_t>{4.7f, true, uint8_t{60}},  // F2
    mjz::tuple_t<float, bool, uint8_t>{4.7f, false, uint8_t{69}}, // F3
    mjz::tuple_t<float, bool, uint8_t>{0.0f, false, uint8_t{0}},  // F4
}};
// hand-derived sorted order (tuple_t's operator<=> is lexicographic,
// cv first, then gate, then note): F4 < F3 < F2 < F1 < F0.
inline constexpr std::array<uint8_t, 5> sorted_notes{{0, 69, 60, 69, 69}};
inline constexpr std::array<uint8_t, 5> sorted_gates{{0, 0, 1, 1, 1}};

// ---------------------- the packed save blob ---------------------------
struct blob_t { // packed bit-exactly: 40 bytes, no padding holes
  char magic[2];
  unaligned_holder_t<float> cutoff;    // at offset 2 (unaligned float!)
  unaligned_holder_t<float> resonance; // at offset 6
  unaligned_holder_t<int16_t> detune1; // at offset 10
  unaligned_holder_t<int16_t> detune2; // at offset 12
  unaligned_holder_t<float> mix1;      // at offset 14
  unaligned_holder_t<float> mix2;      // at offset 18
  unaligned_holder_t<uint8_t> wave1;   // at offset 22
  unaligned_holder_t<uint8_t> wave2;   // at offset 23
  unaligned_holder_t<float> attack;    // at offset 24
  unaligned_holder_t<float> decay;     // at offset 28
  unaligned_holder_t<float> sustain;   // at offset 32
  unaligned_holder_t<float> release;   // at offset 36
};
struct unpacked_blob_t { // the same knobs, natural alignment -> 44 bytes
  char magic[2];
  float cutoff;
  float resonance;
  int16_t detune1;
  int16_t detune2;
  float mix1;
  float mix2;
  uint8_t wave1;
  uint8_t wave2;
  float attack;
  float decay;
  float sustain;
  float release;
};
// the 40 hand-derived bytes (see header comment for the derivations):
inline constexpr std::array<unsigned char, 40> hand_blob{{
    0x50,
    0x4c, // "PL"
    0x00,
    0x80,
    0x09,
    0x45, // 2200.0f
    0x00,
    0x00,
    0x40,
    0x3f, // 0.75f
    (unsigned char)0xf9,
    0xff, // -7
    0x07,
    0x00, // +7
    0xcd,
    0xcc,
    0x4c,
    0x3f, // 0.8f
    0x9a,
    0x99,
    0x19,
    0x3f, // 0.6f
    0x02, // wave1 = saw
    0x00, // wave2 = sine
    0x00,
    0x00,
    0x20,
    0x40, // 2.5f
    0x00,
    0x00,
    0x70,
    0x43, // 240.0f
    0x00,
    0x00,
    0x00,
    0x3f, // 0.5f
    0x00,
    0x00,
    (unsigned char)0xf0,
    0x42 // 120.0f
}};
// the wire copy of the two float knobs, big-endian (hand-derived):
inline constexpr std::array<unsigned char, 4> wire_2200{
    {0x45, 0x09, 0x80, 0x00}};
inline constexpr std::array<unsigned char, 4> wire_0p75{
    {0x3f, 0x40, 0x00, 0x00}};
// named knob values for the memcpy oracle packer:
inline constexpr float V_CUTOFF = 2200.0f;
inline constexpr float V_RESO = 0.75f;
inline constexpr float V_MIX1 = 0.8f;
inline constexpr float V_MIX2 = 0.6f;
inline constexpr float V_ATTACK = 2.5f;
inline constexpr float V_DECAY = 240.0f;
inline constexpr float V_SUSTAIN = 0.5f;
inline constexpr float V_RELEASE = 120.0f;

// ------------------------- small local helpers --------------------------
inline constexpr uint32_t bits_of(float f) noexcept { // float-equal-safe
  return std::bit_cast<uint32_t>(f);
}

// ------------------------------ the run --------------------------------
inline int run_patchbay() noexcept {
  std::printf("=== patchbay: a modular-synth patch manager (mjz tuple + "
              "utility family) ===\n");

  // == 1. the (cv, gate, note) triple -- tuple.hpp's tuple_t ==
  std::printf("\n== 1. the cv/gate/note triple: mjz::tuple_t ==\n");
  {
    static_assert(std::is_same_v<std::remove_cvref_t<decltype(chain[0])>,
                                 mjz::tuple_t<float, bool, uint8_t>>);
    static_assert(std::tuple_size_v<mjz::tuple_t<float, bool, uint8_t>> == 3);
    static_assert(
        std::is_same_v<
            std::tuple_element_t<1, mjz::tuple_t<float, bool, uint8_t>>, bool>);
    const mjz::tuple_t<float, bool, uint8_t> t = chain[1]; // {4.7f,t,69}
    // three different get paths must agree (std::get via the injected
    // std-namespace overload, the member get<I>, and mjz::get which routes
    // through std_tuple_like_c -> std::get -> member get -- two hops):
    const float cv_std = std::get<0>(t);
    const bool gate_mem = t.get<1>();
    const uint8_t note_mjz = mjz::get<2>(t);
    check("CTAD keeps the exact types; the three get paths agree with the "
          "hand table (cv 0x40966666, gate true, note 69)",
          bits_of(cv_std) == BITS_4p7 && gate_mem && note_mjz == 69);
    // the parallel std::tuple oracle (independent of the family):
    const std::tuple<float, bool, uint8_t> oracle{4.7f, true, uint8_t{69}};
    check("the std::tuple oracle carries the identical elements "
          "(bit-exact cv, gate, note)",
          bits_of(cv_std) == bits_of(std::get<0>(oracle)) &&
              gate_mem == std::get<1>(oracle) &&
              note_mjz == std::get<2>(oracle));
    // structured bindings ride the injected std protocol:
    const auto [bcv, bgate, bnote] = t;
    check("structured binding auto[cv,gate,note] (std::tuple_size/"
          "std::tuple_element are specialized for tuple_t) matches",
          bits_of(bcv) == bits_of(cv_std) && bgate == gate_mem &&
              bnote == note_mjz);
    // get by TYPE (partial_same_as strips cvref) + static index queries:
    const float cv_by_type = t.get_type<float>();
    const bool gate_by_type = t.get_type<bool>();
    static_assert(mjz::tuple_t<float, bool, uint8_t>::index<bool>() == 1);
    static_assert(mjz::tuple_t<float, bool, uint8_t>::exact_index<bool>() == 1);
    check("get_type<float>() / get_type<bool>() read by type; the static "
          "index<bool>()/exact_index<bool>() queries answer 1",
          bits_of(cv_by_type) == bits_of(cv_std) && gate_by_type &&
              mjz::tuple_t<float, bool, uint8_t>::index<bool>() == 1);
    // ordering: lexicographic, cv decides first even when note is larger
    const auto a = chain[1]; // {4.7f, true, 69}
    const auto b = chain[2]; // {4.7f, true, 60}
    const auto c = chain[0]; // {4.9f, true, 69}
    check("operator<=> is lexicographic: {4.7,t,69} > {4.7,t,60} (the note "
          "decides) BUT {4.7,t,69} < {4.9,t,69} (the cv decides first)",
          (a <=> b) > 0 && (a <=> c) < 0);
    check("equality via (<=> == 0) with a same-value copy -- while the "
          "tuple's operator== on float elements would trip -Wfloat-equal "
          "from inside the lib, so the demo never spells float ==",
          (a <=> mjz::tuple_t<float, bool, uint8_t>{4.7f, true, uint8_t{69}}) ==
                  0 &&
              !((a <=> b) == 0));
    check("std::tuple<float,bool,uint8_t> oracle agrees on all three "
          "ordering verdicts (>, <, ==)",
          (std::tuple{4.7f, true, uint8_t{69}} <=>
           std::tuple{4.7f, true, uint8_t{60}}) > 0 &&
              (std::tuple{4.7f, true, uint8_t{69}} <=>
               std::tuple{4.9f, true, uint8_t{69}}) < 0 &&
              (std::tuple{4.7f, true, uint8_t{69}} <=>
               std::tuple{4.7f, true, uint8_t{69}}) == 0);
    // the whole chain, sorted by the tuple's own <=>:
    std::array<mjz::tuple_t<float, bool, uint8_t>, 5> frames = chain;
    std::sort(frames.begin(), frames.end());
    bool sorted_ok = true;
    for (uintlen_t i = 0; i < 5; ++i) {
      sorted_ok = sorted_ok && std::get<2>(frames[i]) == sorted_notes[i] &&
                  std::get<1>(frames[i]) == (sorted_gates[i] != 0);
    }
    std::printf("  sorted chain notes: ");
    for (const auto &f : frames) {
      std::printf("%u ", unsigned(std::get<2>(f)));
    }
    std::printf("\n");
    check("the 5-frame chain sorts to the hand table F4,F3,F2,F1,F0 "
          "(notes 0 69 60 69 69, gates 0 0 1 1 1 -- reverse insertion "
          "order)",
          sorted_ok);
    // the oracle sort in parallel
    std::array<std::tuple<float, bool, uint8_t>, 5> oframes{
        {std::tuple{4.9f, true, uint8_t{69}},
         std::tuple{4.7f, true, uint8_t{69}},
         std::tuple{4.7f, true, uint8_t{60}},
         std::tuple{4.7f, false, uint8_t{69}},
         std::tuple{0.0f, false, uint8_t{0}}}};
    std::sort(oframes.begin(), oframes.end());
    bool oracle_sort_ok = true;
    for (uintlen_t i = 0; i < 5; ++i) {
      oracle_sort_ok = oracle_sort_ok &&
                       std::get<2>(oframes[i]) == std::get<2>(frames[i]) &&
                       std::get<1>(oframes[i]) == std::get<1>(frames[i]);
    }
    check("the std::tuple oracle sorts to the identical (note, gate) "
          "sequence",
          oracle_sort_ok);
  }

  // == 2. pair_t: the (jack number, cable) and (number, level) pairs ==
  std::printf("\n== 2. pair_t: jack numbers, cables, levels ==\n");
  {
    const pair_t<uint8_t, const char *> jack_info{3, "cv-plum"};
    auto [jack_no, cable_name] = jack_info; // binding via the std protocol
    const auto name_via_std = std::get<1>(jack_info);
    const auto no_via_member = jack_info.get<0>();
    static_assert(
        std::is_same_v<std::tuple_element_t<0, pair_t<uint8_t, const char *>>,
                       uint8_t>);
    static_assert(
        std::is_same_v<std::tuple_element_t<1, pair_t<uint8_t, const char *>>,
                       const char *>);
    check("pair_t: structured binding + std::get<1> + member get<0> + "
          "std::tuple_element_t<0/1> all agree (jack 3, cable cv-plum)",
          jack_no == 3 && no_via_member == 3 &&
              0 == std::strcmp(cable_name, "cv-plum") &&
              0 == std::strcmp(name_via_std, "cv-plum"));
    // ordering on numeric pairs only (a const char* member would compare
    // POINTER order across distinct literals -- unspecified):
    const pair_t<uint8_t, uint8_t> lvl_a{3, 4};
    const pair_t<uint8_t, uint8_t> lvl_b{4, 1};
    const pair_t<uint8_t, uint8_t> lvl_c{3, 32};
    check("pair_t operator<=> is lexicographic: first decides ({3,4} < "
          "{4,1}); equal firsts fall to second ({3,4} < {3,32}); identical "
          "pairs compare == 0",
          (lvl_a <=> lvl_b) < 0 && (lvl_a <=> lvl_c) < 0 &&
              (lvl_a <=> pair_t<uint8_t, uint8_t>{3, 4}) == 0);
    check("std::pair<uint8_t,uint8_t> oracle agrees on all three verdicts",
          (std::pair{uint8_t{3}, uint8_t{4}} <=>
           std::pair{uint8_t{4}, uint8_t{1}}) < 0 &&
              (std::pair{uint8_t{3}, uint8_t{4}} <=>
               std::pair{uint8_t{3}, uint8_t{32}}) < 0 &&
              (std::pair{uint8_t{3}, uint8_t{4}} <=>
               std::pair{uint8_t{3}, uint8_t{4}}) == 0);
  }

  // == 3. module settings aggregates -- aggregate_tuple.hpp ==
  std::printf("\n== 3. the knob aggregates: aggregate_tuple.hpp (knob ON) "
              "==\n");
  {
    // the knob is ON in this TU (the pre-include define above); the
    // PUBLIC faces (mjz::get / mjz::tuple_size / is_small_aggregate_c on
    // aggregates) are a hard compile error on both compilers -- see the
    // header comment -- so the demo drives the arity-explicit internal
    // ladder, the one working face:
    static_assert(MJZ_aggregate_tuple_workaround);
    static_assert(!std_tuple_like_c<osc_t>);    // the knob aggregates are
    static_assert(!std_tuple_like_c<filter_t>); // NOT std-tuple-like
    static_assert(!std_tuple_like_c<env_t>);
    static_assert(std_tuple_like_c<mjz::tuple_t<float, bool, uint8_t>>);
    static_assert(std_tuple_like_c<std::tuple<int, int>>);
    // get_sized<i, n> returns a reference to the i-th member:
    static_assert(std::is_same_v<decltype(aggregate_ns_::get_sized<0, 3>(
                                     std::declval<osc_t &>())),
                                 int16_t &>);
    static_assert(aggregate_ns_::get_sized<0, 3>(osc1) == -7);
    static_assert(aggregate_ns_::get_sized<2, 3>(osc1) == 2);
    static_assert(aggregate_ns_::get_sized<0, 3>(osc2) == 7);
    static_assert(aggregate_ns_::get_sized<2, 3>(osc2) == 0);
    static_assert(bits_of(aggregate_ns_::get_sized<1, 3>(osc1)) == BITS_0p8);
    static_assert(bits_of(aggregate_ns_::get_sized<1, 3>(osc2)) == BITS_0p6);
    static_assert(bits_of(aggregate_ns_::get_sized<0, 2>(flt)) == BITS_2200);
    static_assert(bits_of(aggregate_ns_::get_sized<1, 2>(flt)) == BITS_0p75);
    static_assert(bits_of(aggregate_ns_::get_sized<0, 4>(envp)) == BITS_2p5);
    static_assert(bits_of(aggregate_ns_::get_sized<1, 4>(envp)) == BITS_240);
    static_assert(bits_of(aggregate_ns_::get_sized<2, 4>(envp)) == BITS_0p5);
    static_assert(bits_of(aggregate_ns_::get_sized<3, 4>(envp)) == BITS_120);
    check("the internal get_sized ladder reads every knob of all three "
          "aggregates bit-exactly against the hand table (constexpr pins "
          "above; runtime re-check of detune/mix/cutoff/release)",
          aggregate_ns_::get_sized<0, 3>(osc1) == -7 &&
              aggregate_ns_::get_sized<2, 3>(osc1) == 2 &&
              aggregate_ns_::get_sized<0, 3>(osc2) == 7 &&
              bits_of(aggregate_ns_::get_sized<1, 3>(osc1)) == BITS_0p8 &&
              bits_of(aggregate_ns_::get_sized<0, 2>(flt)) == BITS_2200 &&
              bits_of(aggregate_ns_::get_sized<3, 4>(envp)) == BITS_120);
    // native structured bindings (the C++ face aggregates always had):
    const auto [d1, m1, w1] = osc1;
    const auto [cut, res] = flt;
    const auto [at, de, su, re] = envp;
    check("native structured bindings agree with get_sized on every knob",
          d1 == -7 && bits_of(m1) == BITS_0p8 && w1 == 2 &&
              bits_of(cut) == BITS_2200 && bits_of(res) == BITS_0p75 &&
              bits_of(at) == BITS_2p5 && bits_of(de) == BITS_240 &&
              bits_of(su) == BITS_0p5 && bits_of(re) == BITS_120);
    // writing THROUGH the ladder (it returns references):
    osc_t tuned = osc1;
    aggregate_ns_::get_sized<0, 3>(tuned) = -12;
    aggregate_ns_::get_sized<1, 3>(tuned) = 0.75f;
    const auto [nd, nm, nw] = tuned;
    check("get_sized returns WRITABLE references (retune -12 cents, mix "
          "0.75f) and native bindings see the writes",
          nd == -12 && bits_of(nm) == BITS_0p75 && nw == 2);
    // the pass-through faces for tuple-likes work for BOTH std::tuple and
    // mjz::tuple_t (the family's one healthy bridge):
    static_assert(mjz::tuple_size<std::tuple<int, int, int>>::value == 3);
    static_assert(mjz::tuple_size_v<std::tuple<int, int, int>> == 3);
    static_assert(
        std::is_same_v<mjz::tuple_element_t<1, std::tuple<int, float>>, float>);
    static_assert(mjz::get<1>(std::tuple<int, int, int>{1, 2, 3}) == 2);
    check("aggregate_tuple.hpp's pass-through: mjz::tuple_size/"
          "tuple_size_v/tuple_element_t/mjz::get work for std::tuple AND "
          "for mjz::tuple_t (via the std::get hop)",
          mjz::get<1>(std::tuple<int, int, int>{1, 2, 3}) == 2 &&
              mjz::get<2>(chain[1]) == 69 &&
              mjz::tuple_size<std::tuple<int, int, int>>::value == 3);
  }

  // == 4. the packed save blob -- packings.hpp ==
  std::printf("\n== 4. the patch save blob: unaligned_holder_t ==\n");
  {
    static_assert(sizeof(blob_t) == 40); // dense: 2+4+4+2+2+4+4+1+1+4+4+4+4
    static_assert(alignof(blob_t) == 1);
    static_assert(sizeof(unpacked_blob_t) == 44); // two 2-byte holes
    static_assert(alignof(unpacked_blob_t) == 4);
    blob_t blob{{'P', 'L'}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}};
    // write every knob into the unaligned holders:
    blob.cutoff.unaligned_data = V_CUTOFF;
    blob.resonance.unaligned_data = V_RESO;
    blob.detune1.unaligned_data = -7;
    blob.detune2.unaligned_data = 7;
    blob.mix1.unaligned_data = V_MIX1;
    blob.mix2.unaligned_data = V_MIX2;
    blob.wave1.unaligned_data = 2;
    blob.wave2.unaligned_data = 0;
    blob.attack.unaligned_data = V_ATTACK;
    blob.decay.unaligned_data = V_DECAY;
    blob.sustain.unaligned_data = V_SUSTAIN;
    blob.release.unaligned_data = V_RELEASE;
    check("the packed blob is exactly 40 bytes with alignment 1 (the same "
          "knobs unpacked need 44 = two 2-byte padding holes), and cutoff "
          "sits at byte offset 2 -- a genuinely unaligned float",
          sizeof(blob_t) == 40 && alignof(blob_t) == 1 &&
              sizeof(unpacked_blob_t) == 44 &&
              (reinterpret_cast<const unsigned char *>(&blob.cutoff) -
               reinterpret_cast<const unsigned char *>(&blob)) == 2);
    check("create_aligned() reads every knob back bit-exactly (0x45098000, "
          "0x3F400000, -7/+7, 0x3F4CCCCD, 0x3F19999A, 2/0, 0x40200000, "
          "0x43700000, 0x3F000000, 0x42F00000)",
          bits_of(blob.cutoff.create_aligned()) == BITS_2200 &&
              bits_of(blob.resonance.create_aligned()) == BITS_0p75 &&
              blob.detune1.create_aligned() == -7 &&
              blob.detune2.create_aligned() == 7 &&
              bits_of(blob.mix1.create_aligned()) == BITS_0p8 &&
              bits_of(blob.mix2.create_aligned()) == BITS_0p6 &&
              blob.wave1.create_aligned() == 2 &&
              blob.wave2.create_aligned() == 0 &&
              bits_of(blob.attack.create_aligned()) == BITS_2p5 &&
              bits_of(blob.decay.create_aligned()) == BITS_240 &&
              bits_of(blob.sustain.create_aligned()) == BITS_0p5 &&
              bits_of(blob.release.create_aligned()) == BITS_120);
    // the 40 hand-derived bytes:
    const unsigned char *raw = reinterpret_cast<const unsigned char *>(&blob);
    bool bytes_ok = true;
    for (uintlen_t i = 0; i < 40; ++i) {
      bytes_ok = bytes_ok && raw[i] == hand_blob[i];
    }
    std::printf("  blob: ");
    for (uintlen_t i = 0; i < 40; ++i) {
      std::printf("%02x", unsigned(raw[i]));
    }
    std::printf("\n");
    check("the blob's bytes equal the 40 hand-derived bytes exactly "
          "(50 4c 00 80 09 45 ... 00 00 f0 42)",
          bytes_ok);
    // the INDEPENDENT ORACLE: a manual std::memcpy packer at the same hand
    // offsets must produce identical bytes
    std::array<unsigned char, 40> oracle{};
    oracle[0] = 'P';
    oracle[1] = 'L';
    std::memcpy(&oracle[2], &V_CUTOFF, 4);
    std::memcpy(&oracle[6], &V_RESO, 4);
    const int16_t d1o = -7, d2o = 7;
    std::memcpy(&oracle[10], &d1o, 2);
    std::memcpy(&oracle[12], &d2o, 2);
    std::memcpy(&oracle[14], &V_MIX1, 4);
    std::memcpy(&oracle[18], &V_MIX2, 4);
    const uint8_t w1o = 2, w2o = 0;
    std::memcpy(&oracle[22], &w1o, 1);
    std::memcpy(&oracle[23], &w2o, 1);
    std::memcpy(&oracle[24], &V_ATTACK, 4);
    std::memcpy(&oracle[28], &V_DECAY, 4);
    std::memcpy(&oracle[32], &V_SUSTAIN, 4);
    std::memcpy(&oracle[36], &V_RELEASE, 4);
    check("oracle: a manual memcpy packer at the same hand offsets "
          "produces the identical 40 bytes (std::memcmp == 0)",
          0 == std::memcmp(oracle.data(), raw, 40));
    // unaligned_optional_holder_t: a wave slot that is 4 bytes wide even
    // though it holds a uint8_t (sizeof = max(minsize_, sizeof(T)))
    using slot_t = unaligned_optional_holder_t<uint8_t, 4>;
    static_assert(sizeof(slot_t) == 4);
    static_assert(alignof(slot_t) == 1);
    slot_t wave_slot{};
    wave_slot.unaligned_data = 2;
    check("unaligned_optional_holder_t<uint8_t, 4>: sizeof == 4, alignof == "
          "1, holds the saw wave, create_aligned() reads it",
          sizeof(slot_t) == 4 && alignof(slot_t) == 1 &&
              wave_slot.create_aligned() == 2);
    // the wire copy: big-endian floats via traits.hpp's get_XE_bitcast
    const auto be2200 = get_XE_bitcast<float, true, false>(V_CUTOFF);
    const auto be0p75 = get_XE_bitcast<float, true, false>(V_RESO);
    bool wire_ok = true;
    for (uintlen_t i = 0; i < 4; ++i) {
      wire_ok =
          wire_ok &&
          static_cast<unsigned char>(be2200[size_t(i)] & 0xff) ==
              wire_2200[i] &&
          static_cast<unsigned char>(be0p75[size_t(i)] & 0xff) == wire_0p75[i];
    }
    check("wire format: get_XE_bitcast<float, true, false> gives the "
          "hand-derived big-endian bytes (45 09 80 00 / 3f 40 00 00)",
          wire_ok);
    check("from_XE_bitcast round-trips both floats bit-exactly",
          bits_of(from_XE_bitcast<float, true, false>(be2200)) == BITS_2200 &&
              bits_of(from_XE_bitcast<float, true, false>(be0p75)) ==
                  BITS_0p75);
    // bit_rotate_t (packings.hpp) and bit_reverse (traits.hpp):
    check("bit_rotate_t: rotl(0x97,3)=0xBC, rotr(0x97,3)=0xF2 (my first "
          "paper pass said 0xE2 -- arithmetic slip, see the report), "
          "0x97 << bit_rotate_t{3} == 0xBC",
          bit_rotate_t::rotate_left(uint8_t(0x97), 3) == 0xBC &&
              bit_rotate_t::rotate_right(uint8_t(0x97), 3) == 0xF2 &&
              uint8_t(uint8_t(0x97) << bit_rotate_t{3}) == 0xBC);
    uint8_t rotvar = 0x97;
    rotvar <<= bit_rotate_t{4}; // rotate_left, in place
    check("bit_rotate_t's <<= mutates in place (0x97 <<= 4 -> 0x79) and "
          "traits.hpp's bit_reverse_bitcast(0x97) == 0xE9",
          rotvar == 0x79 && bit_reverse_bitcast(char(0x97)) == char(0xE9));
  }

  // == 5. the cable jack -- optional_ref.hpp ==
  std::printf("\n== 5. the cable jack: optional_ref_t ==\n");
  {
    struct cable_t { // one physical patch cable
      const char *name;
      uint8_t channel;
      bool operator==(const cable_t &) const = default;
    };
    static_assert(
        std::is_same_v<optional_of_t<cable_t &>, optional_ref_t<cable_t>>);
    static_assert(
        std::is_same_v<optional_of_t<cable_t>, std::optional<cable_t>>);
    cable_t plum{"plum", 3};
    cable_t spare{"spare", 9};
    optional_ref_t<cable_t> jack{plum};   // a connected-cable handle
    optional_ref_t<cable_t> empty_jack{}; // a free jack
    check("a connected jack reads true and an empty one reads false "
          "(operator bool, has_value, operator!)",
          bool(jack) && jack.has_value() && !empty_jack && !bool(empty_jack));
    // reference semantics: writing through the jack hits the cable itself
    jack->channel = 5;
    check("the handle is NON-OWNING: jack->channel = 5 is visible on the "
          "cable (a std::optional would have taken a copy)",
          plum.channel == 5 && (*jack).channel == 5);
    check("value_or returns the POINTEE when engaged and the fallback when "
          "empty (identity-checked by address)",
          &jack.value_or(spare) == &plum &&
              &empty_jack.value_or(spare) == &spare);
    int ran = 0;
    jack.perform([&](cable_t &) noexcept { ran += 1; });
    empty_jack.perform([&](cable_t &) noexcept { ran += 100; });
    empty_jack.else_do([&]() noexcept { ran += 10; });
    int branch_engaged = 0, branch_empty = 0;
    jack.perform_else([&](cable_t &) noexcept { branch_engaged = 1; },
                      [&]() noexcept { branch_engaged = 2; });
    empty_jack.perform_else([&](cable_t &) noexcept { branch_empty = 1; },
                            [&]() noexcept { branch_empty = 2; });
    check("perform/else_do/perform_else select the right branch "
          "(engaged -> LT, empty -> LF; perform on an empty jack is a "
          "no-op)",
          ran == 11 && branch_engaged == 1 && branch_empty == 2);
    // optval() / unary + produce a std::optional COPY
    std::optional<cable_t> snapshot = +jack;
    snapshot->channel = 200;
    check("optval()/operator+() yield a std::optional COPY: mutating the "
          "snapshot leaves the cable alone (channel still 5)",
          snapshot.has_value() && snapshot->channel == 200 &&
              plum.channel == 5);
    // moves steal; assignment steals; reset empties
    optional_ref_t<cable_t> stolen{std::move(jack)};
    optional_ref_t<cable_t> target{};
    target = std::move(stolen);
    check("moving steals the connection: the source is left empty and the "
          "destination points at the cable; reset() empties it",
          !bool(jack) && !bool(stolen) && bool(target) && (&*target == &plum) &&
              (target.reset(), !bool(target)));
    // equality: pointer identity short-circuit, then POINTEE equality
    cable_t plum_twin{"plum", 5}; // distinct object, equal contents
    check("operator==: two jacks on the SAME cable are ==; DISTINCT cables "
          "with equal contents are == too (pointee compare); two empties "
          "are ==; empty vs engaged is !=",
          (optional_ref_t<cable_t>{plum} == optional_ref_t<cable_t>{plum}) &&
              (optional_ref_t<cable_t>{plum} ==
               optional_ref_t<cable_t>{plum_twin}) &&
              (optional_ref_t<cable_t>{} == optional_ref_t<cable_t>{}) &&
              !(optional_ref_t<cable_t>{} == optional_ref_t<cable_t>{plum}));
    // adapter ctor from std::optional
    std::optional<cable_t> sopt{plum};
    optional_ref_t<cable_t> from_opt{sopt};
    check("constructing a jack handle from std::optional<cable_t>& adopts "
          "the engaged value",
          bool(from_opt) && from_opt->channel == 5);
    // NOTE (documented, deliberately not called): operator* / value() on
    // an EMPTY jack only asserts via asserts.assume_rn (trust level 0 --
    // a no-op unless the lib is built in debug); unlike
    // std::optional::value() it cannot throw. the demo never dereferences
    // an empty jack.
  }

  // == 6. tearing the patch down -- releasers.hpp ==
  std::printf("\n== 6. patch teardown: releaser_t / conditional_releaser_t "
              "==\n");
  {
    static const char *td_log[8]; // the teardown log
    // (a) ONE releaser holding all four module names: the lambda receives
    // the resources in FORWARD index order (hand-derived from the
    // recursive call() in releasers.hpp:253-261)
    int n = 0;
    {
      const char *m0 = "OSC1", *m1 = "OSC2", *m2 = "FLT", *m3 = "ENV";
      releaser_t all{[&](const char *a0, const char *a1, const char *a2,
                         const char *a3) noexcept {
                       td_log[n++] = a0;
                       td_log[n++] = a1;
                       td_log[n++] = a2;
                       td_log[n++] = a3;
                     },
                     std::move(m0), std::move(m1), std::move(m2),
                     std::move(m3)};
      // the resources are stored in the PUBLIC data member -- a
      // mjz::tuple_t (cross-file proof: releasers.hpp stores its state in
      // tuple.hpp's tuple_t, readable through the std protocol)
      check(
          "releaser_t::data is a public mjz::tuple_t: std::get<0> reads "
          "\"OSC1\" and std::get<3> reads \"ENV\" BEFORE the fire",
          0 == std::strcmp(std::get<0>(all.data), "OSC1") &&
              0 == std::strcmp(std::get<3>(all.data), "ENV") &&
              std::tuple_size_v<std::remove_reference_t<decltype(all.data)>> ==
                  4);
    } // <- the fire happens here
    check("the single 4-resource releaser hands its lambda the resources "
          "in FORWARD index order (OSC1, OSC2, FLT, ENV)",
          n == 4 && 0 == std::strcmp(td_log[0], "OSC1") &&
              0 == std::strcmp(td_log[1], "OSC2") &&
              0 == std::strcmp(td_log[2], "FLT") &&
              0 == std::strcmp(td_log[3], "ENV"));
    // (b) four NESTED releasers, one per module in chain order: the
    // unwinding runs in REVERSE construction order -- the patch tears
    // down tail-first (hand: ENV, FLT, OSC2, OSC1)
    n = 0;
    {
      const char *a0 = "OSC1", *a1 = "OSC2", *a2 = "FLT", *a3 = "ENV";
      releaser_t osc1_r{[&](const char *m) noexcept { td_log[n++] = m; },
                        std::move(a0)};
      {
        releaser_t osc2_r{[&](const char *m) noexcept { td_log[n++] = m; },
                          std::move(a1)};
        {
          releaser_t flt_r{[&](const char *m) noexcept { td_log[n++] = m; },
                           std::move(a2)};
          {
            releaser_t env_r{[&](const char *m) noexcept { td_log[n++] = m; },
                             std::move(a3)};
            check("no teardown has fired while the patch is live (4 "
                  "releasers armed, log still empty)",
                  n == 0);
          }
        }
      }
    }
    check("the nested chain unwinds in REVERSE construction order: ENV, "
          "FLT, OSC2, OSC1 -- the tail of the chain is released first",
          n == 4 && 0 == std::strcmp(td_log[0], "ENV") &&
              0 == std::strcmp(td_log[1], "FLT") &&
              0 == std::strcmp(td_log[2], "OSC2") &&
              0 == std::strcmp(td_log[3], "OSC1"));
    // (c) conditional_releaser_t: an armed power-down fires, a disarmed
    // one never does, run_now() fires early and disarms (no double fire)
    n = 0;
    static_assert(
        conditional_releaser_t<decltype([]() noexcept {})>::noexcept_v);
    {
      conditional_releaser_t powerdown{
          [&]() noexcept { td_log[n++] = "POWERDOWN"; }};
      conditional_releaser_t bypass{[&]() noexcept { td_log[n++] = "NEVER"; }};
      bypass.dont_run();
      check("conditional_releaser_t: bool(armed)==true, bool(disarmed)=="
            "false after dont_run()",
            bool(powerdown) && !bool(bypass) && n == 0);
    }
    check("at scope exit the armed one fired and the disarmed one never "
          "did (exactly one POWERDOWN, zero NEVER)",
          n == 1 && 0 == std::strcmp(td_log[0], "POWERDOWN"));
    n = 0;
    {
      conditional_releaser_t early{[&]() noexcept { td_log[n++] = "EARLY"; }};
      early.run_now();
      check("run_now() fires immediately and disarms (bool -> false)",
            n == 1 && 0 == std::strcmp(td_log[0], "EARLY") && !bool(early));
    }
    check("the destructor does NOT double-fire after run_now() "
          "(still exactly one EARLY)",
          n == 1);
    // NOTE (documented, not pinned by failure): releaser_t takes its
    // lambda AND its resources as rvalue references with no deduction
    // guide, so lvalue resources (including string literals) fail to
    // bind -- every resource above is moved in. see the report.
  }

  // == 7. traits.hpp -- the utility pins ==
  std::printf("\n== 7. traits.hpp utility pins ==\n");
  {
    struct nontriv_t { // a knob holder that needs a real destructor
      ~nontriv_t() noexcept {}
    };
    static_assert(is_totaly_trivial<osc_t>);    // the knob aggregates are
    static_assert(is_totaly_trivial<filter_t>); // totally trivial
    static_assert(is_totaly_trivial<env_t>);
    static_assert(is_totaly_trivial<float>);
    static_assert(!is_totaly_trivial<nontriv_t>);
    static_assert(is_one_of_c<uint8_t, uint8_t, int16_t, float>);
    static_assert(!is_one_of_c<double, uint8_t, int16_t, float>);
    static_assert(partial_same_as<const float &, float>);
    static_assert(std::is_same_v<total_decay_t<const float &>, float>);
    static_assert(mjz_integral_constant_t<[]() noexcept { return 7; }>::value ==
                  7);
    using consts_t = mjz_integral_constants_t<[]() noexcept { return 1; },
                                              []() noexcept { return 2; }>;
    static_assert(consts_t::get<1>() == 2);
    check("traits pins: is_totaly_trivial on all three knob aggregates "
          "(and NOT on a destructible type), is_one_of_c, partial_same_as<"
          "const float&, float>, total_decay_t, "
          "mjz_integral_constant_t value == 7, "
          "mjz_integral_constants_t::get<1> == 2",
          is_totaly_trivial<osc_t> && !is_totaly_trivial<nontriv_t> &&
              consts_t::get<1>() == 2 &&
              mjz_integral_constant_t<[]() noexcept { return 7; }>::value == 7);
    const auto detune_lambda = [](const osc_t &) noexcept -> int16_t {
      return -7;
    };
    static_assert(
        callable_c<decltype(detune_lambda), int16_t(const osc_t &) noexcept>);
    check("callable_c pins the lambda signature exactly "
          "(int16_t(const osc_t&) noexcept)",
          callable_c<decltype(detune_lambda), int16_t(const osc_t &) noexcept>);
  }

  std::printf("\nRESULT: patchbay %llu/%llu checks passed, %llu failed\n",
              (ull)(g_checks - g_failed), (ull)g_checks, (ull)g_failed);
  return int(g_failed);
}

} // namespace patchbay_demo

using patchbay_demo::run_patchbay;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_usage_patchbay(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_patchbay();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_USAGE_PATCHBAY_FILE_
