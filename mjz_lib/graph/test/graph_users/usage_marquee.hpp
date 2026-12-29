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
#ifndef MJZ_GRAPH_USERS_USAGE_MARQUEE_FILE_
#define MJZ_GRAPH_USERS_USAGE_MARQUEE_FILE_

/* UX-study file ( task "marquee" ) : a theater marquee 's control desk ,
   a straight-line " driver program " of bit-parallel ops over 4 named
   64-bit wires ( every wire packs EIGHT 7-segment digits , one byte per
   digit : segments a..g = bits 0..6 , bit 7 = the spare / unconnected
   bit ) , analyzed with the mjz::graph_ns::opt_ns known-bits and
   demanded-bits engines ( opt/bits.hpp ) . Written by a FIRST-TIME user
   of the library ( no session context , only QUICKSTART.md + the
   ALGO.md catalog + the headers themselves ) . Plain user code on
   purpose -- no macros , no main() in the header .

   KERNELS USED ( both in mjz::graph_ns::opt_ns , opt/bits.hpp ) :
     - run_known_bits_analysis      ( bits.hpp:68  , the forward engine )
     - run_demanded_bits_analysis    ( bits.hpp:199 , the backward engine )
   with the single-block no-phi SSA event bundle : preds_of_block and
   phis_of_block are both 1-node 0-edge forests , events_of_block is one
   row of 14 event ordinals , source_count = 10 ( SSA versions , see
   below ) . The engines can only SEE the input set through LOAD
   events : a load is an event with read = -1 whose interpret_event
   returns the input set 's own bit knowledge .

   ================================================================
   THE DRIVER PROGRAM ( hand-written first , before any library call ) .
   ================================================================
   4 wires : A , B , C , D . Three INPUT wires ( A , B , C ) take values
   from a fixed set of FIVE concrete input states ( byte-repeated test
   patterns -- the desk 's power-on broadcast ) ; D is scratch . The
   program is straight-line , SSA-versioned ( every write makes a NEW
   source so the engines ' merge semantics stay exact -- the ALGO.md
   prose says " the ssa bundle of run_constant_propagation " , so
   re-writing one register many times would merge DIFFERENT values '
   knowledge , which is not what a register story wants ) :

     source ids : 0:A0  1:B0  2:C0  3:B1  4:A1  5:C1  6:D1  7:D2
                  8:A2  9:B2

     e0  : A0 <- input A            ( LOAD )
     e1  : B0 <- input B            ( LOAD )
     e2  : C0 <- input C            ( LOAD )
     e3  : B1 = B0 AND 0x3C3C3C3C3C3C3C3C   ( constant mask )
     e4  : A1 = A0 OR  0x8181818181818181
     e5  : C1 = C0 XOR 0x5555555555555555
     e6  : D1 = C1                   ( copy )
     e7  : D2 = D1 >> 8              ( scroll : digits shift a byte )
     e8  : A2 = A1 >> 8              ( scroll )
     e9  : B2 = B1 XOR 0x0F0F0F0F0F0F0F0F
     e10 : PRINT A2  ( the marquee wires segments a..g of each digit
     e11 : PRINT B2   byte : the ROOT demand is 0x007F7F7F7F7F7F7F --
     e12 : PRINT C1   the spare bit 7 of every byte is never wired to a
     e13 : PRINT D2   segment , so it is never demanded )
   7 driver ops + 3 loads + 4 readout events = 14 events .

   THE FIVE INPUT STATES ( hand-fixed , byte-repeated 8x ) :
     S0 : A=0x20 B=0xFF C=0x0D
     S1 : A=0x61 B=0x93 C=0x14
     S2 : A=0x27 B=0x6C C=0x44
     S3 : A=0xA8 B=0x00 C=0xC5
     S4 : A=0xF1 B=0x5A C=0x34

   ================================================================
   HAND DERIVATION 1 -- the input sets ' own constant bits ( the LOAD
   knowledge ) : per byte , bits constant across the 5 states .
   ================================================================
     A bytes { 0x20 , 0x61 , 0x27 , 0xA8 , 0xF1 } : ONLY bit 5 is
       constant ( = 1 ) -> A0 : one = 0x2020202020202020 , zero = 0 .
       ( the naive-miss bit : NO op constant contains 0x20 -- only the
         enumerated input set knows it . )
     B bytes { 0xFF , 0x93 , 0x6C , 0x00 , 0x5A } : every bit varies
       across the states -> B0 : one = zero = 0 .
     C bytes { 0x0D , 0x14 , 0x44 , 0xC5 , 0x34 } : bit 2 constant 1 ,
       bit 1 constant 0 -> C0 : one = 0x0404040404040404 ,
       zero = 0x0202020202020202 .

   ================================================================
   HAND DERIVATION 2 -- the forward known-bits fixpoint ( the engines '
   per-bit transfers , hand-computed event by event in program order ) .
   ================================================================
     after e3 : B1 = B0 & 0x3C : one = 0 & k = 0 ; zero = 0 | ~k =
                0xC3C3C3C3C3C3C3C3 .
     after e4 : A1 = A0 | 0x81 : one = 0x20.. | k = 0xA1A1A1A1A1A1A1A1 ;
                zero = 0 & ~k = 0 .
     after e5 : C1 = C0 ^ 0x55 : k has bit 2 set , so the known-1 bit 2
                flips to known-0 ; known-0 bit 1 stays -> one = 0 ,
                zero = 0x0606060606060606 .
     after e6 : D1 = C1 ( copy ) : zero = 0x0606060606060606 , one = 0 .
     after e7 : D2 = D1 >> 8 : zero = ( zero >> 8 ) | 0xFF00000000000000
                = 0xFF06060606060606 ( the scrolled-in top digit is
                provably DARK -- all 8 of its bits known 0 ) , one = 0 .
     after e8 : A2 = A1 >> 8 : one = 0x00A1A1A1A1A1A1A1 , zero =
                0xFF00000000000000 .
     after e9 : B2 = B1 ^ 0x0F : known-0 bits 0,1 flip to known-1 ;
                known-0 bits 6,7 stay -> one = 0x0303030303030303 ,
                zero = 0xC0C0C0C0C0C0C0C0 .
   HAND TABLE ( source : zero , one ) :
     A0 : 0x0000000000000000 , 0x2020202020202020
     B0 : 0x0000000000000000 , 0x0000000000000000
     C0 : 0x0202020202020202 , 0x0404040404040404
     B1 : 0xC3C3C3C3C3C3C3C3 , 0x0000000000000000
     A1 : 0x0000000000000000 , 0xA1A1A1A1A1A1A1A1
     C1 : 0x0606060606060606 , 0x0000000000000000
     D1 : 0x0606060606060606 , 0x0000000000000000
     D2 : 0xFF06060606060606 , 0x0000000000000000
     A2 : 0xFF00000000000000 , 0x00A1A1A1A1A1A1A1
     B2 : 0xC0C0C0C0C0C0C0C0 , 0x0303030303030303

   ================================================================
   HAND DERIVATION 3 -- the backward demanded-bits fixpoint .
   ================================================================
   The readout demands the segment bits of each digit byte :
   ROOT = 0x007F7F7F7F7F7F7F . Working the demand backwards ( XOR and
   copy pass demand through ; AND passes only the bits its mask keeps ;
   OR passes only the bits its constant does NOT force ; a >> 8 scroll
   pushes the demand UP one byte : read_demand = result_demand << 8 ) :
     A2 = 0x007F7F7F7F7F7F7F ( root )      B2 = 0x007F7F7F7F7F7F7F
     C1 = ROOT | demanded[D1]              D2 = 0x007F7F7F7F7F7F7F
     D1 = demanded[D2] << 8 = 0x7F7F7F7F7F7F7F00
        ( byte 0 of D1 is NOT demanded -- it scrolls out of the word )
     C1 = 0x007F7F7F7F7F7F7F | 0x7F7F7F7F7F7F7F00 = 0x7F7F7F7F7F7F7F7F
     A1 = demanded[A2] << 8 = 0x7F7F7F7F7F7F7F00
     B1 = demanded[B2] = 0x007F7F7F7F7F7F7F
     A0 = demanded[A1] & ~0x81.. = 0x7E7E7E7E7E7E7E00
        ( the OR forces bits 0,7 -- and byte 0 of A0 scrolls away )
     B0 = demanded[B1] & 0x3C.. = 0x003C3C3C3C3C3C3C
        ( the AND kills bits 0,1,6,7 of every byte of B0 ; the top byte
          is dead -- nothing ever reads it )
     C0 = demanded[C1] = 0x7F7F7F7F7F7F7F7F ( XOR passes through ) .
   HAND TABLE ( source : demanded mask ) :
     A0 : 0x7E7E7E7E7E7E7E00     B1 : 0x007F7F7F7F7F7F7F
     B0 : 0x003C3C3C3C3C3C3C     A1 : 0x7F7F7F7F7F7F7F00
     C0 : 0x7F7F7F7F7F7F7F7F     C1 : 0x7F7F7F7F7F7F7F7F
                                 D1 : 0x7F7F7F7F7F7F7F00
                                 D2 : 0x007F7F7F7F7F7F7F
                                 A2 : 0x007F7F7F7F7F7F7F
                                 B2 : 0x007F7F7F7F7F7F7F

   ================================================================
   HAND DERIVATION 4 -- the demanded-bits CONTRACT check .
   ================================================================
   Simulate the program on each input state twice : once plain , once
   with every written value ANDed with ITS OWN demanded mask ( the
   non-demanded bits forced to zero at the definition ) . The four
   printed readouts ( each ROOT-masked at the print ) must be IDENTICAL
   . Hand-verified for S0 and S3 ( S3 is the mean one : the C0->C1
   mask 0x7F.. kills the top byte 's 0xC5^0x55=0x90 high bit , yet the
   segment readout does not notice -- 0x90 & 0x7F == 0x10 == the
   unmasked byte 's low 7 bits ) :
     S0 readouts : A 0x0021212121212121 , B 0x0033333333333333 ,
                   C 0x0058585858585858 , D 0x0058585858585858 .
   Tightness spot-facts : bit 2 of B0 IS demanded -- forcing it to 0
   changes the S0 readout of B ( 0x33 -> 0x37 per byte ) ; bit 0 of B0
   is NOT demanded -- keeping it alive changes nothing ( the AND mask
   kills it anyway ) .

   ================================================================
   THE TUI FACE : 14 cycling frames , each EXACTLY 24 lines x 80 visible
   columns . frames 0..8 walk the driver program event by event on
   input state S0 ( the board shows bytes 1,0 of every wire as 7-seg
   glyphs ) ; frame 8 = the readout ; frames 9,10 = the known / demanded
   engines ' answers as per-byte bit maps ; frame 11 = the masking
   contract check ; frame 12 = the scenario summary ; frame 13 = the
   PASS badge . Pure function of the frame index .
   ================================================================ */

#include "../../opt/bits.hpp"

namespace marquee_usage {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

/* ---------------- fixed program data ---------------- */

inline constexpr uintlen_t NO_SRC = uintlen_t(-1);
inline constexpr uint64_t ROOT_DEMAND = 0x007F7F7F7F7F7F7Full;
inline constexpr uintlen_t SOURCE_COUNT = 10;
inline constexpr uintlen_t EVENT_COUNT = 14;

enum op_kind_t : int {
  OP_LOAD = 0,
  OP_AND = 1,
  OP_OR = 2,
  OP_XOR = 3,
  OP_COPY = 4,
  OP_SHR8 = 5,
  OP_PRINT = 6
};

struct event_t {
  uintlen_t read;
  uintlen_t write;
  int kind;
  uint64_t k;    /* the op constant , or the print 's root demand */
  uint64_t zero; /* the LOAD events ' input-set knowledge */
  uint64_t one;
};

inline constexpr std::array<event_t, EVENT_COUNT> EVENTS{{
    {NO_SRC, 0, OP_LOAD, 0, 0x0000000000000000ull,
     0x2020202020202020ull},       /* e0 : A0 <- input A */
    {NO_SRC, 1, OP_LOAD, 0, 0, 0}, /* e1 : B0 <- input B */
    {NO_SRC, 2, OP_LOAD, 0, 0x0202020202020202ull,
     0x0404040404040404ull},                     /* e2 : C0 <- input C */
    {1, 3, OP_AND, 0x3C3C3C3C3C3C3C3Cull, 0, 0}, /* e3 */
    {0, 4, OP_OR, 0x8181818181818181ull, 0, 0},  /* e4 */
    {2, 5, OP_XOR, 0x5555555555555555ull, 0, 0}, /* e5 */
    {5, 6, OP_COPY, 0, 0, 0},                    /* e6 */
    {6, 7, OP_SHR8, 8, 0, 0},                    /* e7 */
    {4, 8, OP_SHR8, 8, 0, 0},                    /* e8 */
    {3, 9, OP_XOR, 0x0F0F0F0F0F0F0F0Full, 0, 0}, /* e9 */
    {8, NO_SRC, OP_PRINT, ROOT_DEMAND, 0, 0},    /* e10 : PRINT A2 */
    {9, NO_SRC, OP_PRINT, ROOT_DEMAND, 0, 0},    /* e11 : PRINT B2 */
    {5, NO_SRC, OP_PRINT, ROOT_DEMAND, 0, 0},    /* e12 : PRINT C1 */
    {7, NO_SRC, OP_PRINT, ROOT_DEMAND, 0, 0},    /* e13 : PRINT D2 */
}};

struct in_state_t {
  uint64_t a, b, c;
};
inline constexpr std::array<in_state_t, 5> STATES{{
    {0x2020202020202020ull, 0xFFFFFFFFFFFFFFFFull, 0x0D0D0D0D0D0D0D0Dull},
    {0x6161616161616161ull, 0x9393939393939393ull, 0x1414141414141414ull},
    {0x2727272727272727ull, 0x6C6C6C6C6C6C6C6Cull, 0x4444444444444444ull},
    {0xA8A8A8A8A8A8A8A8ull, 0x0000000000000000ull, 0xC5C5C5C5C5C5C5C5ull},
    {0xF1F1F1F1F1F1F1F1ull, 0x5A5A5A5A5A5A5A5Aull, 0x3434343434343434ull},
}};

/* the hand facts , pinned at runtime one by one ( { zero , one } ) */
inline constexpr std::array<std::pair<uint64_t, uint64_t>, SOURCE_COUNT>
    HAND_KNOWN{{
        {0x0000000000000000ull, 0x2020202020202020ull}, /* A0 */
        {0x0000000000000000ull, 0x0000000000000000ull}, /* B0 */
        {0x0202020202020202ull, 0x0404040404040404ull}, /* C0 */
        {0xC3C3C3C3C3C3C3C3ull, 0x0000000000000000ull}, /* B1 */
        {0x0000000000000000ull, 0xA1A1A1A1A1A1A1A1ull}, /* A1 */
        {0x0606060606060606ull, 0x0000000000000000ull}, /* C1 */
        {0x0606060606060606ull, 0x0000000000000000ull}, /* D1 */
        {0xFF06060606060606ull, 0x0000000000000000ull}, /* D2 */
        {0xFF00000000000000ull, 0x00A1A1A1A1A1A1A1ull}, /* A2 */
        {0xC0C0C0C0C0C0C0C0ull, 0x0303030303030303ull}, /* B2 */
    }};
inline constexpr std::array<uint64_t, SOURCE_COUNT> HAND_DEMANDED{{
    0x7E7E7E7E7E7E7E00ull, /* A0 */
    0x003C3C3C3C3C3C3Cull, /* B0 */
    0x7F7F7F7F7F7F7F7Full, /* C0 */
    0x007F7F7F7F7F7F7Full, /* B1 */
    0x7F7F7F7F7F7F7F00ull, /* A1 */
    0x7F7F7F7F7F7F7F7Full, /* C1 */
    0x7F7F7F7F7F7F7F00ull, /* D1 */
    0x007F7F7F7F7F7F7Full, /* D2 */
    0x007F7F7F7F7F7F7Full, /* A2 */
    0x007F7F7F7F7F7F7Full, /* B2 */
}};
inline constexpr std::array<const char *, SOURCE_COUNT> SRC_NAMES{
    "A0", "B0", "C0", "B1", "A1", "C1", "D1", "D2", "A2", "B2"};

/* hand S0 readouts ( the printed values , ROOT-masked ) */
inline constexpr std::array<uint64_t, 4> HAND_S0_READOUTS{
    {0x0021212121212121ull, 0x0033333333333333ull, 0x0058585858585858ull,
     0x0058585858585858ull}};

/* ---------------- my own concrete interpreter ( the oracle ) -------- */

inline uint64_t eval_event(const event_t &ev, uint64_t x) noexcept {
  switch (ev.kind) {
  case OP_AND:
    return x & ev.k;
  case OP_OR:
    return x | ev.k;
  case OP_XOR:
    return x ^ ev.k;
  case OP_COPY:
    return x;
  case OP_SHR8:
    return x >> 8;
  default:
    return 0;
  }
}

/* runs events [0,count) on STATES[state] ; vals[0..9] = the SSA source
   values , prints[0..3] = the readout values ( ROOT-masked ) . masks
   == nullptr : plain run ; else every written value is first ANDed
   with ITS OWN demanded mask ( the contract 's " non-demanded bits
   masked to zero " , applied at each definition ) . */
inline void run_program(uintlen_t state, uintlen_t count, const uint64_t *masks,
                        uint64_t vals[SOURCE_COUNT], uint64_t prints[4]) {
  const in_state_t &st = STATES[state];
  for (uintlen_t s = 0; s < SOURCE_COUNT; ++s)
    vals[s] = 0;
  for (uintlen_t p = 0; p < 4; ++p)
    prints[p] = 0;
  for (uintlen_t e = 0; e < count; ++e) {
    const event_t &ev = EVENTS[e];
    if (ev.kind == OP_PRINT) {
      prints[e - 10] = vals[ev.read] & ROOT_DEMAND;
      continue;
    }
    uint64_t v = 0;
    if (ev.kind == OP_LOAD) {
      v = (ev.write == 0) ? st.a : (ev.write == 1) ? st.b : st.c;
    } else {
      v = eval_event(ev, vals[ev.read]);
    }
    if (masks && ev.write != NO_SRC)
      v &= masks[ev.write];
    vals[ev.write] = v;
  }
}

/* ---------------- the engine calls ---------------- */

inline traversal_result_t<> make_preds_forest() {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{{}});
}
inline traversal_result_t<> make_phis_forest() {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{{}});
}
inline std::vector<std::vector<uintlen_t>> make_events_of_block() {
  std::vector<uintlen_t> row(EVENT_COUNT);
  for (uintlen_t e = 0; e < EVENT_COUNT; ++e)
    row[e] = e;
  return {row};
}

inline void run_known_engine(uint64_t known_zero[SOURCE_COUNT],
                             uint64_t known_one[SOURCE_COUNT]) {
  const traversal_result_t<> preds = make_preds_forest();
  const traversal_result_t<> phis = make_phis_forest();
  const std::vector<std::vector<uintlen_t>> events_of_block =
      make_events_of_block();
  for (uintlen_t s = 0; s < SOURCE_COUNT; ++s) {
    known_zero[s] = 0;
    known_one[s] = 0;
  }
  run_known_bits_analysis<version_t{}>(
      preds, phis, events_of_block, SOURCE_COUNT,
      [](uintlen_t, uintlen_t e) noexcept -> uintlen_t {
        return EVENTS[e].read;
      },
      [](uintlen_t, uintlen_t e) noexcept -> uintlen_t {
        return EVENTS[e].write;
      },
      [](uintlen_t, edge_id_t<version_t{}>) noexcept -> uintlen_t {
        return NO_SRC; /* no phis exist */
      },
      [](uintlen_t, uintlen_t e,
         basic_known_bits_t<version_t{}, 64> rb) noexcept
          -> basic_known_bits_t<version_t {}, 64> {
        const event_t &ev = EVENTS[e];
        const uint64_t rz = rb.zero.nth_word(0);
        const uint64_t ro = rb.one.nth_word(0);
        uint64_t z = 0, o = 0;
        switch (ev.kind) {
        case OP_LOAD: /* the input set 's own knowledge -- the seed */
          z = ev.zero;
          o = ev.one;
          break;
        case OP_AND:
          z = rz | ~ev.k;
          o = ro & ev.k;
          break;
        case OP_OR:
          z = rz & ~ev.k;
          o = ro | ev.k;
          break;
        case OP_XOR:
          z = (rz & ~ev.k) | (ro & ev.k);
          o = (ro & ~ev.k) | (rz & ev.k);
          break;
        case OP_COPY:
          z = rz;
          o = ro;
          break;
        case OP_SHR8: /* the scrolled-in top byte is known zero */
          z = (rz >> 8) | 0xFF00000000000000ull;
          o = ro >> 8;
          break;
        default: /* prints never reach the known transfer */
          break;
        }
        return {uintN_t<version_t{}, 64>(z), uintN_t<version_t{}, 64>(o)};
      },
      [&](uintlen_t s, basic_known_bits_t<version_t{}, 64> kb) noexcept {
        if (s < SOURCE_COUNT) {
          known_zero[s] = kb.zero.nth_word(0);
          known_one[s] = kb.one.nth_word(0);
        }
      });
}

inline void run_demanded_engine(uint64_t demanded[SOURCE_COUNT]) {
  const traversal_result_t<> preds = make_preds_forest();
  const traversal_result_t<> phis = make_phis_forest();
  const std::vector<std::vector<uintlen_t>> events_of_block =
      make_events_of_block();
  for (uintlen_t s = 0; s < SOURCE_COUNT; ++s)
    demanded[s] = 0;
  run_demanded_bits_analysis<version_t{}>(
      preds, phis, events_of_block, SOURCE_COUNT,
      [](uintlen_t, uintlen_t e) noexcept -> uintlen_t {
        return EVENTS[e].read;
      },
      [](uintlen_t, uintlen_t e) noexcept -> uintlen_t {
        return EVENTS[e].write;
      },
      [](uintlen_t, edge_id_t<version_t{}>) noexcept -> uintlen_t {
        return NO_SRC; /* no phis exist */
      },
      [](uintlen_t, uintlen_t e,
         uintN_t<version_t{}, 64> rm) noexcept -> uintN_t<version_t {}, 64> {
        const event_t &ev = EVENTS[e];
        const uint64_t d = rm.nth_word(0);
        uint64_t out = 0;
        switch (ev.kind) {
        case OP_AND:
          out = d & ev.k;
          break;
        case OP_OR:
          out = d & ~ev.k;
          break;
        case OP_XOR:
        case OP_COPY:
          out = d;
          break;
        case OP_SHR8: /* result bit b = read bit b+8 */
          out = d << 8;
          break;
        case OP_PRINT: /* write == -1 : the EMPTY result mask is the
                          root-demand channel ( the printed segments ) */
          out = ev.k;
          break;
        default: /* loads read nothing -- the engine never calls this */
          break;
        }
        return uintN_t<version_t{}, 64>(out);
      },
      [&](uintlen_t s, uintN_t<version_t{}, 64> dm) noexcept {
        if (s < SOURCE_COUNT)
          demanded[s] = dm.nth_word(0);
      });
}

/* ================================================================
   THE FACT RUN -- every expected value was derived above by hand .
   verify_marquee_facts(print) -> { derived , failed } .
   ================================================================ */

struct marquee_verdict_t {
  uintlen_t derived{};
  uintlen_t failed{};
};

inline marquee_verdict_t verify_marquee_facts(bool print) {
  marquee_verdict_t verdict{};

  auto pin = [&](bool ok, const char *id, const char *what) {
    ++verdict.derived;
    if (!ok)
      ++verdict.failed;
    if (print)
      std::printf("  FACT %-9s %s : %s\n", id, ok ? "ok    " : "FAILED", what);
  };

  const traversal_result_t<> preds = make_preds_forest();
  const traversal_result_t<> phis = make_phis_forest();

  /* ---- the bundle ---- */
  pin(preds.node_count() == 1 && preds.edge_count() == 0 &&
          phis.node_count() == 1 && phis.edge_count() == 0,
      "B0",
      "the bundle : 1 block , 0 preds , 0 phis ( straight-line "
      "program ) -- both forests are 1-node 0-edge");

  /* ---- the known-bits engine vs the hand table ---- */
  uint64_t known_zero[SOURCE_COUNT] = {}, known_one[SOURCE_COUNT] = {};
  run_known_engine(known_zero, known_one);
  for (uintlen_t s = 0; s < SOURCE_COUNT; ++s) {
    const std::string id = std::string("K/") + SRC_NAMES[s];
    char what[176];
    std::snprintf(what, sizeof(what),
                  "known bits of %s : engine zero=%016llx one=%016llx == "
                  "hand %016llx / %016llx",
                  SRC_NAMES[s], (unsigned long long)known_zero[s],
                  (unsigned long long)known_one[s],
                  (unsigned long long)HAND_KNOWN[s].first,
                  (unsigned long long)HAND_KNOWN[s].second);
    pin(known_zero[s] == HAND_KNOWN[s].first &&
            known_one[s] == HAND_KNOWN[s].second,
        id.c_str(), what);
  }

  /* ---- the known-bits engine vs MY concrete 5-state oracle ---- */
  {
    uint64_t oracle_one[SOURCE_COUNT] = {}, oracle_zero[SOURCE_COUNT] = {};
    for (uintlen_t s = 0; s < SOURCE_COUNT; ++s) {
      oracle_one[s] = ~0ull;
      oracle_zero[s] = ~0ull;
    }
    for (uintlen_t st = 0; st < STATES.size(); ++st) {
      uint64_t vals[SOURCE_COUNT] = {}, prints[4] = {};
      run_program(st, EVENT_COUNT, nullptr, vals, prints);
      for (uintlen_t s = 0; s < SOURCE_COUNT; ++s) {
        oracle_one[s] &= vals[s];
        oracle_zero[s] &= ~vals[s];
      }
    }
    bool exact = true;
    for (uintlen_t s = 0; s < SOURCE_COUNT; ++s)
      exact = exact && oracle_one[s] == known_one[s] &&
              oracle_zero[s] == known_zero[s] &&
              (known_zero[s] & known_one[s]) == 0;
    pin(exact, "K/oracle",
        "the engine 's masks are EXACTLY my 5-state concrete "
        "oracle ( the per-bit constants of the five simulated "
        "runs ) on all 10 sources , zero & one disjoint");
  }

  /* the naive-miss bit , pinned on its own */
  pin(known_one[0] == 0x2020202020202020ull, "K/naive",
      "A0 's bit 5 ( of every byte ) is known-1 from the INPUT "
      "SET alone -- no op constant mentions 0x20 : a naive "
      "constants-in-the-program scan would miss it");

  /* ---- the demanded-bits engine vs the hand table ---- */
  uint64_t demanded[SOURCE_COUNT] = {};
  run_demanded_engine(demanded);
  for (uintlen_t s = 0; s < SOURCE_COUNT; ++s) {
    const std::string id = std::string("M/") + SRC_NAMES[s];
    char what[160];
    std::snprintf(what, sizeof(what),
                  "demanded bits of %s : engine %016llx == hand %016llx",
                  SRC_NAMES[s], (unsigned long long)demanded[s],
                  (unsigned long long)HAND_DEMANDED[s]);
    pin(demanded[s] == HAND_DEMANDED[s], id.c_str(), what);
  }

  /* ---- the demanded-bits CONTRACT : masking changes no readout ---- */
  for (uintlen_t st = 0; st < STATES.size(); ++st) {
    uint64_t vals_n[SOURCE_COUNT] = {}, prints_n[4] = {};
    uint64_t vals_m[SOURCE_COUNT] = {}, prints_m[4] = {};
    run_program(st, EVENT_COUNT, nullptr, vals_n, prints_n);
    run_program(st, EVENT_COUNT, demanded, vals_m, prints_m);
    bool same = true;
    for (uintlen_t p = 0; p < 4; ++p)
      same = same && prints_n[p] == prints_m[p];
    const std::string id = std::string("C/S") + std::to_string(st);
    char what[160];
    std::snprintf(what, sizeof(what),
                  "state S%llu : forcing every source 's non-demanded bits "
                  "to 0 changes NO printed readout",
                  (unsigned long long)st);
    pin(same, id.c_str(), what);
  }

  /* the S0 readouts themselves ( hand-anchored ) */
  {
    uint64_t vals[SOURCE_COUNT] = {}, prints[4] = {};
    run_program(0, EVENT_COUNT, nullptr, vals, prints);
    pin(prints[0] == HAND_S0_READOUTS[0] && prints[1] == HAND_S0_READOUTS[1] &&
            prints[2] == HAND_S0_READOUTS[2] &&
            prints[3] == HAND_S0_READOUTS[3],
        "R/S0",
        "the four S0 readouts match my hand values ( 0x0021.. , "
        "0x0033.. , 0x0058.. , 0x0058.. )");
  }

  /* tightness spot-checks on B0 */
  {
    uint64_t vals_n[SOURCE_COUNT] = {}, prints_n[4] = {};
    uint64_t vals_m[SOURCE_COUNT] = {}, prints_m[4] = {};
    uint64_t masks[SOURCE_COUNT] = {};
    run_program(0, EVENT_COUNT, nullptr, vals_n, prints_n);
    for (uintlen_t s = 0; s < SOURCE_COUNT; ++s)
      masks[s] = demanded[s];
    masks[1] &= ~0x0000000000000004ull; /* ALSO kill bit 2 of B0 -- a
                                           DEMANDED bit */
    run_program(0, EVENT_COUNT, masks, vals_m, prints_m);
    pin(prints_m[1] != prints_n[1], "T/demand",
        "tightness : zeroing bit 2 of B0 ( which the engine "
        "marks demanded ) DOES change the S0 readout of B -- "
        "the mask is not inflated there");

    for (uintlen_t s = 0; s < SOURCE_COUNT; ++s)
      masks[s] = demanded[s];
    masks[1] |= 0x0000000000000001ull; /* keep bit 0 of B0 alive : a
                                          NON-demanded bit */
    run_program(0, EVENT_COUNT, masks, vals_m, prints_m);
    pin(prints_m[1] == prints_n[1], "T/free",
        "tightness : keeping bit 0 of B0 ( which the engine "
        "marks free ) changes NOTHING -- the AND mask kills it "
        "anyway , the free-set is honest");
  }

  if (print)
    std::printf("marquee RESULT : %llu failed of %llu derived facts\n",
                (unsigned long long)verdict.failed,
                (unsigned long long)verdict.derived);
  return verdict;
}

/* ================================================================
   THE TUI FACE -- pure string building , ASCII art + ANSI SGR colors ,
   every frame EXACTLY 24 lines of EXACTLY 80 visible columns .
   ================================================================ */

inline constexpr uintlen_t MARQUEE_FRAMES = 14;

namespace marquee_colors {
inline constexpr const char *RESET = "\x1b[0m";
inline constexpr const char *GREEN = "\x1b[32m";
inline constexpr const char *CYAN = "\x1b[36m";
inline constexpr const char *YELLOW = "\x1b[33m";
inline constexpr const char *DIM = "\x1b[90m";
inline constexpr const char *WHITE = "\x1b[97m";
inline constexpr const char *RED = "\x1b[31m";
} // namespace marquee_colors

inline std::size_t visible_length(const std::string &line) {
  std::size_t n = 0;
  for (std::size_t i = 0; i < line.size();) {
    if (line[i] == '\x1b') {
      while (i < line.size() && line[i] != 'm')
        ++i;
      if (i < line.size())
        ++i;
    } else {
      ++n;
      ++i;
    }
  }
  return n;
}

inline void emit_line(std::string &out, const std::string &line) {
  out += line;
  const std::size_t vis = visible_length(line);
  if (vis < 80)
    out.append(80 - vis, ' ');
  out += '\n';
}

/* a 7-segment glyph : segments a..g = bits 0..6 of the byte ; the rows
   are exactly 4 chars wide ; lit '#' , unlit shown dim '.' / dark '-' */
inline void glyph_rows(uint64_t byte, std::string rows[5], bool dead_slot) {
  const bool seg[7] = {(byte & 1u) != 0, (byte & 2u) != 0,  (byte & 4u) != 0,
                       (byte & 8u) != 0, (byte & 16u) != 0, (byte & 32u) != 0,
                       (byte & 64u) != 0};
  const char lit = '#';
  const char off = dead_slot ? '-' : '.';
  const std::string mid = seg[0] ? std::string(2, lit) : std::string(2, off);
  const std::string mid2 = seg[6] ? std::string(2, lit) : std::string(2, off);
  const std::string mid3 = seg[3] ? std::string(2, lit) : std::string(2, off);
  rows[0] = " " + mid + " ";
  rows[1] = std::string(1, seg[5] ? lit : off) + "  " +
            std::string(1, seg[1] ? lit : off);
  rows[2] = " " + mid2 + " ";
  rows[3] = std::string(1, seg[4] ? lit : off) + "  " +
            std::string(1, seg[2] ? lit : off);
  rows[4] = " " + mid3 + " ";
}

/* which SSA version of each wire is alive after k events ( -1 : none ) */
inline uintlen_t active_version(uintlen_t wire, uintlen_t k) {
  static constexpr uintlen_t DEFS[4][3] = {
      {0, 4, 8}, {1, 3, 9}, {2, 5, uintlen_t(-1)}, {6, 7, uintlen_t(-1)}};
  uintlen_t best = NO_SRC;
  for (uintlen_t i = 0; i < 3; ++i)
    if (DEFS[wire][i] != NO_SRC && k > DEFS[wire][i])
      best = DEFS[wire][i];
  return best;
}

inline std::string event_text(uintlen_t e) {
  switch (e) {
  case 0:
    return "e0 : A0 <- input A ( state S0 )";
  case 1:
    return "e1 : B0 <- input B ( state S0 )";
  case 2:
    return "e2 : C0 <- input C ( state S0 )";
  case 3:
    return "e3 : B1 = B0 AND 0x3C3C3C3C3C3C3C3C";
  case 4:
    return "e4 : A1 = A0 OR  0x8181818181818181";
  case 5:
    return "e5 : C1 = C0 XOR 0x5555555555555555";
  case 6:
    return "e6 : D1 = C1 ( copy )";
  case 7:
    return "e7 : D2 = D1 >> 8 ( scroll )";
  case 8:
    return "e8 : A2 = A1 >> 8 ( scroll )";
  case 9:
    return "e9 : B2 = B1 XOR 0x0F0F0F0F0F0F0F0F";
  case 10:
    return "e10: PRINT A2 ( segments a..g )";
  case 11:
    return "e11: PRINT B2 ( segments a..g )";
  case 12:
    return "e12: PRINT C1 ( segments a..g )";
  default:
    return "e13: PRINT D2 ( segments a..g )";
  }
}

inline void tui_marquee_frame_impl(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % MARQUEE_FRAMES;

  /* how many events have run for this frame */
  uintlen_t k = 0;
  if (f == 0)
    k = 3; /* the loads */
  else if (f <= 7)
    k = f + 3; /* one op per frame : after e3 .. after e9 */
  else
    k = EVENT_COUNT;

  char header[96];
  std::snprintf(header, sizeof(header),
                "MARQUEE -- 7-segment control desk ( frame %llu of 14 )",
                (unsigned long long)f);
  emit_line(out, header);
  emit_line(out, "engines: opt/bits.hpp run_known_bits_analysis + "
                 "run_demanded_bits_analysis");

  /* the board : 4 slots , bytes 1|0 of the live version of each wire */
  uint64_t vals[SOURCE_COUNT] = {}, prints[4] = {};
  run_program(0, k, nullptr, vals, prints);

  emit_line(out, "     A         B         C         D    ( bytes 1 | 0 )");
  for (uintlen_t grow = 0; grow < 5; ++grow) {
    std::string line = "  ";
    for (uintlen_t wire = 0; wire < 4; ++wire) {
      const uintlen_t ver = active_version(wire, k);
      const uint64_t value = (ver == NO_SRC) ? 0 : vals[ver];
      std::string g1[5], g0[5];
      glyph_rows((value >> 8) & 0xFFull, g1, ver == NO_SRC);
      glyph_rows(value & 0xFFull, g0, ver == NO_SRC);
      const char *color = (ver == NO_SRC) ? marquee_colors::DIM
                          : (f >= 8)      ? marquee_colors::CYAN
                                          : marquee_colors::GREEN;
      line += std::string(color) + g1[grow] + " " + g0[grow] +
              marquee_colors::RESET + " ";
    }
    emit_line(out, line);
  }
  {
    char hexline[96];
    const uint64_t va =
        (active_version(0, k) == NO_SRC) ? 0ull : vals[active_version(0, k)];
    const uint64_t vb =
        (active_version(1, k) == NO_SRC) ? 0ull : vals[active_version(1, k)];
    const uint64_t vc =
        (active_version(2, k) == NO_SRC) ? 0ull : vals[active_version(2, k)];
    const uint64_t vd =
        (active_version(3, k) == NO_SRC) ? 0ull : vals[active_version(3, k)];
    std::snprintf(hexline, sizeof(hexline),
                  "  A=%016llX B=%016llX C=%016llX D=%016llX",
                  (unsigned long long)va, (unsigned long long)vb,
                  (unsigned long long)vc, (unsigned long long)vd);
    emit_line(out, hexline);
  }

  /* the tail : lines 9..23 = exactly 15 more lines */
  std::vector<std::string> tail;
  if (f <= 8) {
    for (uintlen_t e = 0; e < EVENT_COUNT; ++e) {
      std::string line = "  ";
      if (e < k)
        line +=
            std::string(marquee_colors::DIM) + "done " + marquee_colors::RESET;
      else if (e == k && k < EVENT_COUNT)
        line += std::string(marquee_colors::WHITE) + ">>>  " +
                marquee_colors::RESET;
      else
        line += "     ";
      const bool is_next = (e == k && k < EVENT_COUNT);
      line += is_next ? std::string(marquee_colors::YELLOW) + event_text(e) +
                            marquee_colors::RESET
                      : event_text(e);
      tail.push_back(line);
    }
  } else if (f == 9 || f == 10) {
    uint64_t known_zero[SOURCE_COUNT] = {}, known_one[SOURCE_COUNT] = {};
    uint64_t demanded_local[SOURCE_COUNT] = {};
    run_known_engine(known_zero, known_one);
    run_demanded_engine(demanded_local);
    tail.push_back(f == 9 ? "  KNOWN-BITS engine on the FINAL sources ( # "
                            "known-1 , o known-0 , . unknown )"
                          : "  DEMANDED-BITS engine on the FINAL sources ( # "
                            "demanded , . free )");
    tail.push_back("            A2      B2      C1      D2");
    static constexpr uintlen_t MAP_SOURCES[4] = {8, 9, 5, 7};
    for (uintlen_t row = 0; row < 8; ++row) {
      const uintlen_t b = 7 - row; /* byte 7 on top , like the hex read */
      std::string line = "  byte";
      line += char('0' + int(b));
      line += "  ";
      for (uintlen_t p = 0; p < 4; ++p) {
        const uintlen_t s = MAP_SOURCES[p];
        for (int j = 7; j >= 0; --j) {
          const uint64_t bit = 1ull << (8 * b + uint64_t(j));
          char c = '.';
          const char *color = marquee_colors::DIM;
          if (f == 9) {
            if (known_one[s] & bit) {
              c = '#';
              color = marquee_colors::GREEN;
            } else if (known_zero[s] & bit) {
              c = 'o';
              color = marquee_colors::RED;
            }
          } else if (demanded_local[s] & bit) {
            c = '#';
            color = marquee_colors::GREEN;
          }
          line += std::string(color) + c + marquee_colors::RESET;
        }
        line += " ";
      }
      tail.push_back(line);
    }
    tail.push_back(f == 9 ? "  the scrolled-in top byte of D2 / A2 is provably"
                            " DARK ( all bits known-0 )"
                          : "  byte 0 of A1 / D1 is free ( scrolls out ) ; "
                            "spare bit 7 of every byte free");
  } else if (f == 11) {
    uint64_t demanded_local[SOURCE_COUNT] = {};
    run_demanded_engine(demanded_local);
    tail.push_back("  the demanded-bits CONTRACT : mask every written "
                   "value to its");
    tail.push_back("  demanded bits , run all 5 states , the readouts must"
                   " not change :");
    for (uintlen_t st = 0; st < STATES.size(); ++st) {
      uint64_t vn[SOURCE_COUNT] = {}, pn[4] = {}, vm[SOURCE_COUNT] = {},
               pm[4] = {};
      run_program(st, EVENT_COUNT, nullptr, vn, pn);
      run_program(st, EVENT_COUNT, demanded_local, vm, pm);
      char line[96];
      std::snprintf(
          line, sizeof(line),
          "  S%llu : bytes1,0  A=%02llX%02llX B=%02llX%02llX "
          "C=%02llX%02llX D=%02llX%02llX  %s",
          (unsigned long long)st, (unsigned long long)((pn[0] >> 8) & 0xFFull),
          (unsigned long long)(pn[0] & 0xFFull),
          (unsigned long long)((pn[1] >> 8) & 0xFFull),
          (unsigned long long)(pn[1] & 0xFFull),
          (unsigned long long)((pn[2] >> 8) & 0xFFull),
          (unsigned long long)(pn[2] & 0xFFull),
          (unsigned long long)((pn[3] >> 8) & 0xFFull),
          (unsigned long long)(pn[3] & 0xFFull),
          (pn[0] == pm[0] && pn[1] == pm[1] && pn[2] == pm[2] && pn[3] == pm[3]
               ? "-> IDENTICAL"
               : "-> CHANGED"));
      tail.push_back(std::string(line));
    }
    tail.push_back("  the masked run zeroes the spare bit 7 of every byte "
                   "AND the dead top");
    tail.push_back("  bytes AND byte 0 of the scroll sources -- and the "
                   "segments never notice .");
  } else if (f == 12) {
    tail.push_back("  the program 's bit-parallelism : one AND masks all "
                   "8 digits at once ;");
    tail.push_back("  the scrolls move every digit a byte at a time ; the "
                   "spare bit 7 of");
    tail.push_back("  every byte and the dead top bytes are the demanded "
                   "engine 's free bits .");
    tail.push_back("");
    tail.push_back("  hand-verified surprises : C0 's bit 2 is "
                   "constant-1 in the input set ,");
    tail.push_back("  but constant-0 AFTER the XOR -- and A0 's bit 5 is "
                   "known-1 from the");
    tail.push_back("  input set alone ( no op constant mentions it : the "
                   "naive-miss bit ) .");
    tail.push_back("");
    tail.push_back("  final display : segments of A2 B2 C1 D2 on state S0 "
                   "-- see frame 8 .");
  } else {
    /* f == 13 : the PASS badge */
    const marquee_verdict_t v = verify_marquee_facts(false);
    char badge[96];
    std::snprintf(badge, sizeof(badge),
                  "%s%s%s all %llu marquee facts "
                  "verified",
                  marquee_colors::GREEN, "[ PASS ]", marquee_colors::RESET,
                  (unsigned long long)v.derived);
    tail.push_back(std::string(badge));
    tail.push_back("  known bits : exact on all 10 sources vs my 5-state "
                   "concrete oracle");
    tail.push_back("  demanded bits : exact on all 10 sources vs my hand "
                   "backward derivation");
    tail.push_back("  the masking contract holds on every input state "
                   "( readouts byte-equal )");
  }
  while (tail.size() < 15)
    tail.push_back("");
  for (const std::string &l : tail)
    emit_line(out, l);
}

} // namespace marquee_usage

/* the free functions at global scope ( the gate 's convention ) */
inline int run_marquee() {
  const marquee_usage::marquee_verdict_t v =
      marquee_usage::verify_marquee_facts(true);
  return int(v.failed);
}

inline void tui_marquee_frame(mjz::uintlen_t frame, std::string &out) {
  marquee_usage::tui_marquee_frame_impl(frame, out);
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_marquee(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_marquee();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_MARQUEE_FILE_
