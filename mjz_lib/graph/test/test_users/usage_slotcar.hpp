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
// usage_slotcar.hpp -- "slotcar": a slot-car club timing system over the
// allocs family ( mjz_lib/allocs/alllib.hpp ). first-time user; every
// expected answer below was hand-derived on paper BEFORE the library ran
// ( the few places where my first derivation was wrong are marked ORACLE:
// the pre-run probes -- plain std::vector accounting + manual arithmetic --
// disagreed, i investigated, and either fixed my derivation or the lib ) .
//
// the club: 4 named cars ( Aria , Bolt , Comet , Duster ) run 3 timed
// sessions; lap times are integer milliseconds .
//   laps[car][session] = { {4120,4090,3945}, {3980,3960,3990},
//                          {4310,4275,4210}, {4050,4060,4015} }
// hand-derived on paper: car bests Aria 3945 ( S3 ) , Bolt 3960 ( S2 ) ,
// Comet 4210 ( S3 ) , Duster 4015 ( S3 ) ; session bests 3980 ( Bolt ) ,
// 3960 ( Bolt ) , 3945 ( Aria ) ; overall best 3945 Aria S3 .
//
// ---------------- subsystem -> allocator mapping + derivations
// ----------------
//
// A. LAP RECORDS = pool_alloc ( pool_alloc_info_t<V,5> over a 254-byte
//    16-aligned buffer , upstream = +null_alloc ). N=5 size classes with
//    block sizes { 1,2,4,8,16 }; class i data grows at buffer offset
//    sum_{j>i} 16*count_j ... with byte_count 253 ( 254 minus the reserved
//    mutex byte ): calculate_block_count_for_each_container<5>(253):
//    base = 8*253/(5 + 8*(2^5-1)) = 2024/253 = 8 ; remainder = 253-31*8 = 5
//    minus (8/8)*5 = 0 ; base%8==0 -> the greedy "bad base vals" loop has 0
//    remainder -> counts { 8,8,8,8,8 } . layout ( hand ): container 4 data
//    [0,128) , 3 [128,192) , 2 [192,224) , 1 [224,240) , 0 [240,248) ;
//    the mutex gap byte at [248] ; metadata 1 byte per container packed
//    from the end : c4 at [253] , c3 [252] , c2 [251] , c1 [250] , c0 [249] .
//    bitmap semantics ( block_states.hpp ): bit SET = FREE , bit CLEAR =
//    allocated . a 16-byte lap record = exactly 1 block of class 4 :
//    records land at +0,+16,...,+112 ( 8 of them ) ; the 9th record spills
//    to the 8-byte class as 2 blocks = +128 .. +143 . score order
//    ( get_best_index_es ) for a 16-byte ask is [4,3,2,1,0] ( score
//    size/blk + 8*unused + 2*(size-4*blk)+ ) ; for an 8-byte ask it is
//    [3,2,1,0,4] ( scores 1,2,4,16,64 ) -- the 8-byte ask PREFERS class 3 .
//
// B. TELEMETRY BLACK BOX = bump arena ( stack_alloc_t , bump_alloc.hpp ,
//    via generic_alloc_maker.on_stack , upstream = +null_alloc so an
//    overflow DROPS the sample instead of escaping ) over a 64-byte
//    16-aligned buffer . has_lock reserves the LAST byte ( capacity 63 );
//    monotonic_allocate aligns ptr up and consumes distance+size :
//      session 1: header 10 @+0 ( left 53 ) ; sample 3B align-8 @+16
//      ( distance 6 ) ; sample 6B align-16 @+32 ( distance 13 ) ; sample
//      20B @+38 ( left 5 ) ; the next 6-byte ask ( 6 > 5 ) is REFUSED .
//      total consumed 10+9+19+20 = 58 of 63 .
//      session 3: 10 @+0 , 24B align-16 @+16 ( distance 6 , delta 30 ) ,
//      23 @+40 ( left 0 ) , any further byte refused .
//    "reset each session" = RECONSTRUCT the arena over the same buffer
//    ( the vtable has no refresh_call: refresh_cache() answers false );
//    session 2/3's first write re-lands at +0 , the identical addresses .
//    the has_lock=false variant splits the buffer: the first half is the
//    LIFO stack region , monotonic keeps [mid,end): a relaxed non-threaded
//    ask bumps @+mid , an alloca-mode ask pops the stack half @+0 .
//    TRAP pinned: with the DEFAULT EMPTY upstream ( empty_alloc ) an
//    over-capacity ask is silently forwarded to GLOBAL NEW ( uses_default_
//    upst_forwarding defaults 1 and a null ref == the global allocator ):
//    the black box would quietly escape its arena .
//
// C. PIT-LANE SCRATCH = the arena 's insert/delete/reuse cycle
//    ( stack_alloc_ns::areana_t<V,128> , page_alloc_base.hpp ) :
//    fn_alloca rounds up to the 16-byte grain and bumps sptr ;
//    fn_dealloca rewinds sptr ( LIFO -- popping a non-top block is the
//    documented CATION-UB ) . plan: 96 @+0 ; 1 -> 16 bytes @+96 ; 20
//    ( ->32 ) > 16 left -> EMPTY ; 1 -> 16 @+112 ( full ) ; pop @+96 ;
//    re-ask -> SAME +96 ( reuse ) . the alloc_ref face ( alloca_bytes )
//    serves the arena even from a NULL ref ( the ref is only the
//    fallback ); popping a NON-top block through a ref whose upstream is
//    null_alloc silently no-ops ( with an EMPTY upstream the same call
//    would global-delete arena memory -- printed warning , NOT executed ) .
//
// D. DISPLAY SUBSYSTEM = null_alloc ( null_alloc.hpp ): must NEVER
//    allocate . allocate/allocate<T>/allocate_obj all answer null ;
//    deallocate no-ops ( success ) ; is_owner answers no ; identity:
//    +na == +na but two distinct null_alloc objects are NOT equal ( the
//    vtable has no is_equal ) . the pmr facade ( pmr_adaptor_t ) over null
//    THROWS std::bad_alloc ( the do_allocate fallback is
//    null_memory_resource ) -- the display must catch .
//
// E. REPLAY BUFFER = page/block allocator ( page_alloc.hpp +
//    blocks_alloc.hpp ) . pages: a 512-byte 16-aligned data buffer = 32
//    blocks , 1 metadata word ( 64 blocks/word , val_page ) ;
//    simple_page_alloc_t::allocate(80,16) = 5 blocks -> the lowest free
//    run ( bits 0-4 @+0 , then 5-9 @+80 ) ; freeing the first returns the
//    next ask to @+0 . align 32 > the 16-byte grain -> empty . 65 blocks
//    > val_page 64 -> empty ; ORACLE NOTE: the exactly-64-block ask used
//    to shift 1<<64 ( UB ) -- page_alloc_base.hpp now guards
//    val_page <= blk_count so it refuses cleanly too . the generic page
//    face REFUSES the default THREADED strategy ( bad |= is_thread_safe )
//    and serves the non-threaded one . blocks ( bucket_alloc_info_t ):
//    256-byte 32-aligned buffer , blk_size 32 -> num_blocks = 255*8/(1+
//    32*8) = 7 ; metadata 1 byte at [255] , mutex byte [254] , data
//    [0,224) : 7 frames @ +0..+192 , the 8th refused ; freeing frame 3
//    (+96) -> the next ask reuses +96 .
//
// F. THE BLOCK BITMAP ITSELF ( block_states.hpp ): init sets every bit
//    ( all free -> metadata 0xFF ); alloc exact 3 clears bits 0-2 ->
//    byte 0xF8 . first-fit STOPS AT min ( the FAST MODE returns exactly
//    min blocks ) while best-fit returns the SMALLEST whole free run
//    clamped to max: on free runs [0..6] and [8..10] a min2/max4 ask
//    answers first-fit {0,2} vs best-fit {8,3} . deinit() answers true
//    even with a block held: the leak check is
//    `if constexpr (!MJZ_IN_DEBUG_MODE) return true` -- a release no-op
//    ( and byte-granular even in debug ) .
//
// four of my own first derivations were WRONG and got caught -- three by the
// oracle , one by the sanitizer:
//  1. i read pages_meta_t::release() 's memset as std::memset with
//     transposed args ( a 0-count no-op ) -- it is actually the lib 's own
//     mjz::memset ( memories.hpp:458 ) whose signature IS ( ptr , len ,
//     val ) : release() really does zero the metadata . NOT a bug .
//  2. i predicted the std_alloc_ref_t vector ( 8-byte ask ) at +128
//     forgetting the 9th record had already taken the 8-byte class blocks
//     0-1: the correct hand answer is +160 ( class 3 block 4 ) .
//  3. i claimed kref.deallocate_bytes(std::move(blk)) leaves the caller 's
//     blk nulled ( a moved-from block ) -- WRONG in release: the
//     block_info parameter is cleared ONLY when check_the_alloc_info
//     ( MJZ_IN_DEBUG_MODE ) is on ( alloc_ref.hpp:1033 ); the wrong-
//     allocator no-op itself was derived correctly .
//  4. ( caught by ASAN , not by my paper oracle ) my first draft returned
//     `+other` for a null_alloc LOCAL TO A LAMBDA , then destroyed the ref
//     after the lambda 's object died: a ref adds NO lifetime for a
//     null_alloc ( no ref_call in its vtable ) , and the ref 's own
//     destructor reads the dead object 's vtable ( stack-use-after-scope ,
//     alloc_ref.hpp:700 ) . fixed by keeping the second null_alloc alive
//     next to its ref .

#ifndef MJZ_USERS_USAGE_SLOT_CAR_FILE_
#define MJZ_USERS_USAGE_SLOT_CAR_FILE_

#include "../../../allocs/alllib.hpp" // THE family under test ( alloc_ref ,
// block_states , blocks_alloc , bump_alloc , generic_alloc , null_alloc ,
// page_alloc , page_alloc_base , pmr_adaptor , pool_alloc )

namespace slotcar_demo {
using namespace mjz;
using namespace mjz::allocs_ns;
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

inline constexpr version_t V{};

// --------------------- the scenario data (hand) ------------------------
inline constexpr uintlen_t N_CARS = 4;
inline constexpr uintlen_t N_SESSIONS = 3;
inline constexpr const char *car_names[N_CARS] = {"Aria", "Bolt", "Comet",
                                                  "Duster"};
// laps[car][session], integer milliseconds:
inline constexpr std::array<std::array<uint32_t, N_SESSIONS>, N_CARS> hand_laps{
    {{4120, 4090, 3945},
     {3980, 3960, 3990},
     {4310, 4275, 4210},
     {4050, 4060, 4015}}};
inline constexpr std::array<uint32_t, N_CARS> hand_best{
    {3945, 3960, 4210, 4015}}; // car bests
inline constexpr std::array<uint32_t, N_SESSIONS> hand_session_best{
    {3980, 3960, 3945}}; // session bests ( Bolt , Bolt , Aria )

// one lap record == exactly one 16-byte block of the pool 's largest class:
struct lap_record_t {
  char name[8];
  uint32_t best_ms;
  uint32_t laps;
};
static_assert(sizeof(lap_record_t) == 16);

// the club 's memory pools ( all static so the address relations in the
// derivations are stable ) :
alignas(16) inline char pool_buf[254]{};   // lap records ( 5 size classes )
alignas(16) inline char bump_buf[64]{};    // telemetry black box
alignas(16) inline char esc_buf[32]{};     // the escape-trap arena
alignas(16) inline char nolock_buf[128]{}; // the has_lock=false arena
alignas(16) inline char page_data[512]{};  // replay segments
alignas(32) inline char bucket_buf[256]{}; // replay frames
inline uintlen_t page_meta[1]{};           // page bitmap ( 64 blocks/word )

// ---------------------- small local helpers ---------------------------
// my own manual accounting oracle: the handed-out spans must be pairwise
// disjoint and live inside [0,cap) of the buffer they came from .
inline bool spans_ok(const std::array<std::array<size_t, 2>, 10> &spans,
                     uintlen_t used, size_t cap) noexcept {
  for (uintlen_t i = 0; i < used; ++i) {
    if (spans[i][0] >= cap || spans[i][1] == 0 ||
        spans[i][0] + spans[i][1] > cap) {
      return false;
    }
    for (uintlen_t j = 0; j < i; ++j) {
      const size_t a0 = spans[i][0], a1 = spans[i][0] + spans[i][1];
      const size_t b0 = spans[j][0], b1 = spans[j][0] + spans[j][1];
      if (a0 < b1 && b0 < a1) {
        return false; // overlap
      }
    }
  }
  return true;
}
inline uintlen_t off(const void *p, const char *base) noexcept {
  return uintlen_t(size_t(static_cast<const char *>(p) - base));
}

// ------------------------------ the run --------------------------------
inline int run_slotcar() noexcept {
  std::printf("=== slotcar: a slot-car club timing system (allocs/"
              "alllib.hpp) ===\n");
  null_alloc_t<V> na{}; // the display subsystem 's allocator ( section D )

  // == 1. the hand derivation (self-pins) ==
  std::printf("\n== 1. the hand derivation (self-pins) ==\n");
  {
    bool ok = true;
    for (uintlen_t c = 0; c < N_CARS; ++c) {
      uint32_t best = hand_laps[c][0];
      for (uintlen_t s = 1; s < N_SESSIONS; ++s) {
        best = std::min(best, hand_laps[c][s]);
      }
      ok = ok && best == hand_best[c];
    }
    check("my own min-sweep over the lap table reproduces the hand car "
          "bests {Aria 3945, Bolt 3960, Comet 4210, Duster 4015}",
          ok);
  }
  {
    bool ok = true;
    for (uintlen_t s = 0; s < N_SESSIONS; ++s) {
      uint32_t best = hand_laps[0][s];
      for (uintlen_t c = 1; c < N_CARS; ++c) {
        best = std::min(best, hand_laps[c][s]);
      }
      ok = ok && best == hand_session_best[s];
    }
    check("session bests == {3980 (Bolt), 3960 (Bolt), 3945 (Aria)}; the "
          "overall best is Aria 3945 in session 3",
          ok && hand_session_best[2] == 3945 && hand_best[0] == 3945);
  }

  // == 2. lap records: the pool allocator ==
  std::printf("\n== 2. lap records (pool_alloc, 5 size classes {1,2,4,8,16}"
              " over 254 bytes) ==\n");
  check("sizeof(lap_record_t) == 16 -> one record == exactly ONE block of "
        "the 16-byte class ( the pool 's largest )",
        sizeof(lap_record_t) == 16);
  auto pool = generic_alloc_maker<V>.on_stack(
      +na, pool_alloc_info_t<V, 5>{pool_buf, sizeof pool_buf, 16});
  auto pref = +pool;
  {
    std::array<std::array<size_t, 2>, 10> spans{};
    uintlen_t used = 0;
    lap_record_t *recs[N_CARS]{};
    bool ok = true;
    for (uintlen_t c = 0; c < N_CARS; ++c) {
      auto blk = pref.allocate<lap_record_t>(1);
      recs[c] = blk.ptr;
      // one block of the 16-byte class, 16 bytes apart, in class order:
      ok = ok && !!blk.ptr && blk.length == 1 &&
           off(blk.ptr, pool_buf) == 16 * c;
      spans[used++] = std::array<size_t, 2>{off(blk.ptr, pool_buf), 16};
      std::construct_at(recs[c], lap_record_t{});
      std::snprintf(recs[c]->name, sizeof recs[c]->name, "%s", car_names[c]);
      uint32_t best = hand_laps[c][0];
      for (uintlen_t s = 1; s < N_SESSIONS; ++s) {
        best = std::min(best, hand_laps[c][s]);
      }
      recs[c]->best_ms = best;
      recs[c]->laps = uint32_t(N_SESSIONS);
    }
    check("the 4 car records land at +0,+16,+32,+48 ( 16-byte class blocks"
          " 0..3 ) and my accounting oracle says the spans are pairwise "
          "disjoint and inside the buffer",
          ok && spans_ok(spans, used, sizeof pool_buf));
    bool rt = true;
    for (uintlen_t c = 0; c < N_CARS; ++c) {
      rt = rt && recs[c]->best_ms == hand_best[c] &&
           recs[c]->laps == N_SESSIONS &&
           std::string_view(recs[c]->name) == car_names[c];
    }
    check("the records round-trip: name/best/laps stored and read back == "
          "the hand table",
          rt);
    check("ownership: the pool owns its record; an UNALLOCATED byte "
          "inside the 1-byte class data (+240) answers YES ( is_owner is a "
          "range check , not liveness ); a foreign block answers NO",
          pref.is_owner<lap_record_t>(block_info_t<V, lap_record_t>{recs[0], 1},
                                      alloc_info_t<V>{}) == may_bool_t::yes &&
              pref.is_owner<char>({pool_buf + 240, 1}, alloc_info_t<V>{}) ==
                  may_bool_t::yes &&
              pref.is_owner<char>({page_data, 16}, alloc_info_t<V>{}) ==
                  may_bool_t::no);
    // the retired-car reuse: free Bolt's record (+16) and re-register
    block_info_t<V, lap_record_t> bolt_blk{recs[1], 1};
    pref.deallocate<lap_record_t>(std::move(bolt_blk));
    auto bolt_again = pref.allocate<lap_record_t>(1);
    check("retired car: freeing Bolt's record (+16) and re-registering "
          "gives the SAME address +16 ( the bitmap block is reused )",
          bolt_again.ptr == recs[1] && off(bolt_again.ptr, pool_buf) == 16);
    // 4 loaners fill the 16-byte class; the 9th record spills
    bool fillok = true;
    for (uintlen_t l = 0; l < 4; ++l) {
      auto blk = pref.allocate<lap_record_t>(1);
      fillok = fillok && off(blk.ptr, pool_buf) == 16 * (4 + l);
    }
    auto jetta = pref.allocate<lap_record_t>(1);
    check("4 loaners fill 16-byte class blocks 4..7 (+64..+112); the NINTH "
          "record ( Jetta ) SPILLS to the 8-byte class as 2 blocks at "
          "+128",
          fillok && off(jetta.ptr, pool_buf) == 128);
    // the raw bitmap bytes of MY OWN buffer ( white-box ):
    const unsigned char b248 = (unsigned char)pool_buf[248];
    const unsigned char b249 = (unsigned char)pool_buf[249];
    const unsigned char b250 = (unsigned char)pool_buf[250];
    const unsigned char b251 = (unsigned char)pool_buf[251];
    const unsigned char b252 = (unsigned char)pool_buf[252];
    const unsigned char b253 = (unsigned char)pool_buf[253];
    check("raw bitmap: [253]==0x00 ( 16B class all taken ) , [252]==0xFC "
          "( 8B class blocks 0-1 taken ) , [249..251]==0xFF ( untouched "
          "classes ) , [248]==0 ( the reserved mutex gap byte )",
          b248 == 0x00 && b249 == 0xFF && b250 == 0xFF && b251 == 0xFF &&
              b252 == 0xFC && b253 == 0x00);
    std::printf("  bitmap: [248]=0x%02X [249]=0x%02X [250]=0x%02X "
                "[251]=0x%02X [252]=0x%02X [253]=0x%02X\n",
                b248, b249, b250, b251, b252, b253);
  }
  {
    // the pmr facade + the std allocator face over the same pool
    pmr_adaptor_t<V> pad{pref};
    std_alloc_ref_t<uint32_t, V> sref{pref.get_ptr(), true};
    uint32_t *pmr_data = nullptr;
    uint32_t *std_data = nullptr;
    {
      std::pmr::vector<uint32_t> pv{&pad};
      pv.reserve(4);
      pmr_data = pv.data();
      for (uint32_t s = 0; s < N_SESSIONS; ++s) {
        pv.push_back(hand_session_best[s]);
      }
      std::vector<uint32_t, std_alloc_ref_t<uint32_t, V>> sv{sref};
      sv.reserve(2);
      std_data = sv.data();
      check("pmr facade: std::pmr::vector<uint32_t> ( 16 bytes ) draws "
            "from the pool at +144 ( the 8-byte class blocks 2,3 ) and "
            "round-trips the session bests",
            pmr_data == (uint32_t *)(pool_buf + 144) && pv.size() == 3 &&
                pv[0] == 3980 && pv[1] == 3960 && pv[2] == 3945);
      check("std_alloc_ref_t face: a std::vector<uint32_t> ( 8 bytes ) "
            "lands at +160 ( 8-byte class block 4 ) -- the score order "
            "for an 8-byte ask prefers the 8-byte class ( score 1 ) over "
            "4 ( 2 ) , 2 ( 4 ) , 1 ( 16 ) , 16 ( 64 )",
            std_data == (uint32_t *)(pool_buf + 160));
    } // pv and sv die here -> their blocks go back to the pool
    auto back = pref.allocate_bytes(16);
    check("after both vectors die the freed blocks are REUSED: a 16-byte "
          "ask returns to +144",
          back.ptr == pool_buf + 144 && back.length == 16);
  }

  // == 3. the telemetry black box: the bump arena ==
  std::printf("\n== 3. telemetry black box (bump arena, 64 bytes, "
              "upstream = null_alloc) ==\n");
  {
    auto bump = generic_alloc_maker<V>.on_stack(
        +na, stack_alloc_t<V>{bump_buf, sizeof bump_buf, 16});
    auto bref = +bump;
    const block_info_t<V> s1h = bref.allocate_bytes(10);
    alloc_info_t<V> a8{};
    a8.set_alignof_z(8);
    const block_info_t<V> s1a = bref.allocate_bytes(3, a8);
    alloc_info_t<V> a16info{};
    a16info.set_alignof_z(16);
    const block_info_t<V> s1b = bref.allocate_bytes(6, a16info);
    const block_info_t<V> s1c = bref.allocate_bytes(20);
    const block_info_t<V> s1d = bref.allocate_bytes(6); // only 5 left
    std::printf("  s1: h@+%llu a@+%llu b@+%llu c@+%llu d.len=%llu\n",
                (ull)off(s1h.ptr, bump_buf), (ull)off(s1a.ptr, bump_buf),
                (ull)off(s1b.ptr, bump_buf), (ull)off(s1c.ptr, bump_buf),
                (ull)s1d.length);
    check("session 1 write plan == the hand table: header 10 @+0; the 3-"
          "byte align-8 sample @+16 ( 6 bytes of alignment padding ); the "
          "6-byte align-16 sample @+32 ( 13 bytes of padding ); a plain "
          "20-byte sample @+38 ( total 58 of the 63 usable -- has_lock "
          "reserves the last byte )",
          off(s1h.ptr, bump_buf) == 0 && s1h.length == 10 &&
              off(s1a.ptr, bump_buf) == 16 && s1a.length == 3 &&
              off(s1b.ptr, bump_buf) == 32 && s1b.length == 6 &&
              off(s1c.ptr, bump_buf) == 38 && s1c.length == 20);
    check("the 4th sample ( 6 bytes > 5 left ) is REFUSED with the "
          "null_alloc upstream: {nullptr, 0} -- the black box DROPS the "
          "sample , it does not escape to the heap",
          s1d.ptr == nullptr && s1d.length == 0);
    check("alignment oracle ( my own modulo math ): the align-8 sample "
          "sits at a multiple of 8 and the align-16 sample at a multiple "
          "of 16",
          off(s1a.ptr, bump_buf) % 8 == 0 && off(s1b.ptr, bump_buf) % 16 == 0);
    check("the arena owns what it handed out and nothing else ( a foreign "
          "block answers NO )",
          bref.is_owner<char>({s1h.ptr, 10}, alloc_info_t<V>{}) ==
                  may_bool_t::yes &&
              bref.is_owner<char>({page_data, 16}, alloc_info_t<V>{}) ==
                  may_bool_t::no);
    check("no reset face: refresh_cache(...) answers false -- a session "
          "reset means RECONSTRUCTING the arena object ( refresh_call is "
          "null in the vtable )",
          !bref.refresh_cache(0, 1, 0, 1) && !bref.release_all(0, 1, 0, 1));
  }
  {
    // session 2: the reset ( reconstruct over the same buffer )
    auto bump = generic_alloc_maker<V>.on_stack(
        +na, stack_alloc_t<V>{bump_buf, sizeof bump_buf, 16});
    auto bref = +bump;
    const block_info_t<V> s2h = bref.allocate_bytes(10);
    check("session 2 ( reset = a fresh arena over the SAME buffer ): the "
          "first write re-lands at +0 -- the identical address as session "
          "1 's first write",
          off(s2h.ptr, bump_buf) == 0 && s2h.length == 10);
  }
  {
    // session 3: a different plan; consume exactly everything
    auto bump = generic_alloc_maker<V>.on_stack(
        +na, stack_alloc_t<V>{bump_buf, sizeof bump_buf, 16});
    auto bref = +bump;
    alloc_info_t<V> a16info{};
    a16info.set_alignof_z(16);
    const block_info_t<V> s3h = bref.allocate_bytes(10);
    const block_info_t<V> s3a = bref.allocate_bytes(24, a16info);
    const block_info_t<V> s3b = bref.allocate_bytes(23);
    const block_info_t<V> s3c = bref.allocate_bytes(1);
    check("session 3: 10 @+0 , a 24-byte align-16 sample @+16 ( distance "
          "6 , delta 30 ) , 23 @+40 -- exactly the 63 usable bytes "
          "consumed; the next single byte is refused",
          off(s3h.ptr, bump_buf) == 0 && off(s3a.ptr, bump_buf) == 16 &&
              s3a.length == 24 && off(s3b.ptr, bump_buf) == 40 &&
              s3b.length == 23 && s3c.ptr == nullptr && s3c.length == 0);
  }
  {
    // the has_lock=false arena: split buffer + the is_stack ownership fix
    auto bump3 = generic_alloc_maker<V>.on_stack(
        +na, stack_alloc_t<V, false>{nolock_buf, sizeof nolock_buf, 16});
    auto b3ref = +bump3;
    alloc_info_t<V> nth{};
    nth.make_non_threaded();
    const block_info_t<V> mono = b3ref.allocate_bytes(16, nth);
    block_info_t<V> stk = b3ref.alloca_bytes(16, 16);
    std::printf("  nolock arena: monotonic @+%llu alloca @+%llu\n",
                (ull)off(mono.ptr, nolock_buf), (ull)off(stk.ptr, nolock_buf));
    b3ref.dealloca_bytes(std::move(stk), 16); // LIFO pop of the stack half
    const block_info_t<V> stk2 = b3ref.alloca_bytes(8, 16);
    check("the has_lock=false arena splits the buffer: a relaxed "
          "non-threaded write bumps the MONOTONIC half @+64 while an "
          "alloca-mode write pops the STACK half @+0; popping and "
          "re-asking reuses +0",
          off(mono.ptr, nolock_buf) == 64 && mono.length == 16 &&
              off(stk2.ptr, nolock_buf) == 0 && stk2.length == 16);
    char local_probe[16]{}; // a stack local -- way above the static buffer
    check("ownership AFTER the is_stack fix ( page_alloc_base.hpp:386 "
          "used `stack_ptr - stack_left` as the region LENGTH -- a "
          "pointer-minus-count that claimed nearly everything above the "
          "arena ): the arena's own block answers YES and the foreign "
          "stack-local probe answers NO",
          b3ref.is_owner<char>({nolock_buf, 16}, alloc_info_t<V>{}) ==
                  may_bool_t::yes &&
              b3ref.is_owner<char>({local_probe, 16}, alloc_info_t<V>{}) ==
                  may_bool_t::no);
  }
  {
    // the escape trap: the DEFAULT EMPTY upstream silently forwards to
    // global new when the arena is full
    auto bump2 = generic_alloc_maker<V>.on_stack(
        empty_alloc<V>, stack_alloc_t<V>{esc_buf, sizeof esc_buf, 16});
    auto b2ref = +bump2;
    const block_info_t<V> e1 = b2ref.allocate_bytes(10);
    block_info_t<V> esc = b2ref.allocate_bytes(40); // > 31 usable
    const bool inside = memory_is_inside(esc_buf, sizeof esc_buf, esc.ptr,
                                         uintlen_t(!!esc.length));
    std::printf("  escape: e1@+%llu esc=%p len=%llu\n",
                (ull)off(e1.ptr, esc_buf), (void *)esc.ptr, (ull)esc.length);
    const may_bool_t own =
        b2ref.is_owner<char>({esc.ptr, 40}, alloc_info_t<V>{});
    check("TRAP pinned: with the DEFAULT empty upstream an over-capacity "
          "ask ( 40 > 31 ) quietly returns a GLOBAL-NEW block OUTSIDE the "
          "arena ( uses_default_upstream_forwarding defaults 1 and a null "
          "ref routes to the global allocator ); the arena answers IDK "
          "when asked if it owns the escaped block",
          off(e1.ptr, esc_buf) == 0 && !!esc.ptr && esc.length == 40 &&
              !inside && own == may_bool_t::idk);
    check("the escaped block round-trips: deallocating it through the "
          "same ref routes back to global delete ( clean -- no leak , no "
          "crash )",
          b2ref.deallocate_bytes(std::move(esc)));
  }

  // == 4. pit-lane scratch: the arena's insert/delete/reuse cycle ==
  std::printf("\n== 4. pit-lane scratch (stack_alloc_ns::areana_t<128>, "
              "16-byte grain) ==\n");
  {
    stack_alloc_ns::areana_t<V, 128> arena{};
    // raw_buffer_ is PRIVATE; the public sptr IS it at birth ( the ctor pins
    // sptr to the buffer base ) -- capture the base before any fn_alloca :
    const char *const arena_base = arena.sptr;
    const std::span<char> a1 = arena.fn_alloca(96); // 96 -> 96 ( multiple )
    const std::span<char> a2 = arena.fn_alloca(1);  // 1 -> ROUNDED to 16
    const std::span<char> a3 = arena.fn_alloca(20); // 20 -> 32 > 16 left
    check("the pit lane rounds up to the 16-byte grain: 1 byte answers a "
          "16-byte scratch @+96 on top of the 96-byte scratch @+0; the "
          "20-byte ask ( ->32 ) exceeds the 16 remaining bytes and "
          "answers an EMPTY span without moving sptr",
          a1.data() == arena_base && a1.size() == 96 &&
              off(a2.data(), arena_base) == 96 && a2.size() == 16 &&
              a3.size() == 0);
    const std::span<char> a4 = arena.fn_alloca(1); // the last 16 bytes
    check("the last 16 bytes still fit: @+112 -> the arena is now FULL "
          "( sptr == send )",
          off(a4.data(), arena_base) == 112 && a4.size() == 16 &&
              arena.sptr == arena.send);
    arena.fn_dealloca(std::span<char>{a2}); // LIFO pop of the @+96 block
    const std::span<char> a5 = arena.fn_alloca(1);
    check("insert/delete/REUSE: popping the @+96 scratch and re-asking "
          "lands at the SAME address +96 ( LIFO reuse )",
          a5.data() == a2.data() && a5.size() == 16);
    // the alloc_ref face over the arena -- even from a NULL ref
    const block_info_t<V> a6 = empty_alloc<V>.alloca_bytes(arena, 8, 16);
    check("the alloc_ref face ( empty_alloc<V>.alloca_bytes(arena,...) ) "
          "serves arena blocks even from a NULL ref ( the ref is only the "
          "fallback ): {+112, 16}",
          a6.ptr == arena_base + 112 && a6.length == 16);
    // a NON-top pop through a ref whose upstream is a null_alloc
    auto bumpd = generic_alloc_maker<V>.on_stack(
        +na, stack_alloc_t<V>{bump_buf, sizeof bump_buf, 16});
    auto bdref = +bumpd;
    char *sptr_before = arena.sptr;
    block_info_t<V> non_top{a1.data(), a1.size()};
    bdref.dealloca_bytes(&arena, std::move(non_top), 16);
    check("popping a NON-top block ( @+0 , under the live @+96/@+112 "
          "scratches ) through a bump ref whose upstream is null_alloc "
          "silently no-ops: the arena 's sptr is UNCHANGED and nothing "
          "crashes ( with an EMPTY upstream the same call global-deletes "
          "arena memory -- printed warning , NOT executed )",
          arena.sptr == sptr_before);
    std::printf("  WARNING ( not executed ): a non-top pop through a ref "
                "whose upstream is the DEFAULT EMPTY ref routes to "
                "global_dealloc on arena memory -- documented CATION-UB "
                "in alloc_ref.hpp:1384\n");
  }

  // == 5. the display subsystem: null_alloc must never allocate ==
  std::printf("\n== 5. display subsystem (null_alloc: must NEVER allocate) "
              "==\n");
  {
    auto nref = +na;
    const block_info_t<V> n1 = nref.allocate_bytes(64);
    const block_info_t<V, char> n2 = nref.allocate<char>(64);
    const uint32_t *n3 = nref.allocate_obj<uint32_t>(true, 7u);
    check("allocate_bytes(64) == {nullptr,0}; allocate<char>(64) == null; "
          "allocate_obj<uint32_t> == nullptr ( the object is never "
          "constructed )",
          n1.ptr == nullptr && n1.length == 0 && n2.ptr == nullptr &&
              n2.length == 0 && n3 == nullptr);
    check("deallocate of a foreign block answers success and is a no-op "
          "( the display must never free anything either )",
          nref.deallocate_bytes({page_data, 16}));
    // a SECOND display card , ALIVE for the check: a ref adds NO lifetime
    // for a null_alloc ( its vtable carries no ref_call ) -- my first draft
    // returned `+other` from a lambda whose local `other` died at the `}` ,
    // and ASAN rightly flagged the dangling ref 's own destructor
    // ( stack-use-after-scope , alloc_ref.hpp:700 destroy_obj ) . keep the
    // object alive next to its ref .
    null_alloc_t<V> other_na{};
    auto oref = +other_na;
    check("is_owner( foreign ) == no; the ref itself is truthy; +na == "
          "+na ( the same object ); two DIFFERENT null_alloc objects are "
          "NOT equal ( the vtable carries no is_equal ); NOTE the ref "
          "grants NO lifetime -- a ref to a DEAD null_alloc is a dangling "
          "pointer whose destruction reads the dead vtable ( pinned by "
          "ASAN in my first draft )",
          nref.is_owner<char>({page_data, 16}, alloc_info_t<V>{}) ==
                  may_bool_t::no &&
              bool(nref) && nref == +na && !(nref == oref));
    pmr_adaptor_t<V> nad{nref};
    bool threw = false;
    try {
      (void)nad.allocate(64, 16);
    } catch (const std::bad_alloc &) {
      threw = true;
    }
    check("the pmr facade over null THROWS std::bad_alloc ( do_allocate "
          "falls back to null_memory_resource ) -- a display subsystem "
          "must catch; the facade never returns a pointer",
          threw);
  }

  // == 6. the replay buffer: page + block allocator ==
  std::printf("\n== 6. replay buffer (page_alloc: 32 blocks x 16 bytes; "
              "blocks_alloc: 7 frames x 32 bytes) ==\n");
  {
    page_alloc_ns::simple_page_alloc_t<V> simple{};
    simple.data_ptr = page_alloc_ns::data_meta_t<V>{
        std::span<char>{page_data, sizeof page_data}, 16};
    simple.data_meta.pages = std::span<uintlen_t>{page_meta, 1};
    page_meta[0] = uintlen_t(-1); // dirty: every block "allocated"
    simple.data_meta.release();
    check("pages_meta_t::release() zeroes the metadata ( the dirty "
          "0xFF..FF word becomes 0 ) -- NOTE: this looked like a "
          "transposed-args std::memset bug on paper; it is NOT: the "
          "unqualified call resolves to the lib 's own mjz::memset "
          "( memories.hpp:458 ) whose signature IS ( ptr , len , val )",
          page_meta[0] == 0);
    const std::span<char> seg1 = simple.allocate(80, 16); // blocks 0-4
    const std::span<char> seg2 = simple.allocate(80, 16); // blocks 5-9
    check("page placement: an 80-byte ask = 5 blocks -> the lowest free "
          "run @+0 , the next @+80",
          seg1.data() == page_data && seg1.size() == 80 &&
              seg2.data() == page_data + 80 && seg2.size() == 80);
    simple.deallocate(seg1, 16);
    const std::span<char> seg3 = simple.allocate(80, 16);
    check("freeing the first segment returns the next 80-byte ask to +0 "
          "( lowest-free-run reuse )",
          seg3.data() == page_data && seg3.size() == 80);
    check("an over-aligned ask ( align 32 > the 16-byte block grain ) "
          "answers an EMPTY span; so does a 65-block ask ( 1040 bytes > "
          "val_page 64 ) and the exact 64-block ask ( 1024 bytes -- the "
          "1<<64 UB shift boundary , now guarded by val_page <= "
          "blk_count )",
          simple.allocate(80, 32).size() == 0 &&
              simple.allocate(1040, 16).size() == 0 &&
              simple.allocate(1024, 16).size() == 0);
    // the generic page face: the threaded-default refusal
    auto page = generic_alloc_maker<V>.on_stack(
        +na, page_alloc_ns::page_alloc_t<V>{simple});
    auto gref = +page;
    alloc_info_t<V> pnth{};
    pnth.make_non_threaded();
    const block_info_t<V> t1 = gref.allocate_bytes(80);
    const block_info_t<V> t2 = gref.allocate_bytes(80, pnth);
    check("the generic page face REFUSES the default THREADED strategy "
          "( {nullptr,0} -- bad = strategy.cant_bother_with_good_size()."
          "is_thread_safe in page_alloc.hpp:134 ) and serves the non-"
          "threaded one @+160 ( blocks 10-14 , the lowest free run at that "
          "point )",
          t1.ptr == nullptr && t1.length == 0 &&
              off(t2.ptr, page_data) == 160 && t2.length == 80);
  }
  {
    auto bucket = generic_alloc_maker<V>.on_stack(
        +na, bucket_alloc_info_t<V>{bucket_buf, sizeof bucket_buf, 32, 32});
    auto kref = +bucket;
    bool fillok = true;
    block_info_t<V> frames[7]{};
    for (uintlen_t f = 0; f < 7; ++f) {
      frames[f] = kref.allocate_bytes(32);
      fillok = fillok && frames[f].ptr == bucket_buf + 32 * f &&
               frames[f].length == 32;
    }
    const block_info_t<V> eighth = kref.allocate_bytes(32);
    check("replay frames: the 256-byte buffer with blk_size 32 holds "
          "exactly 7 blocks ( 255*8/(1+32*8) ) at +0,+32,...,+192; the "
          "8th frame is refused",
          fillok && eighth.ptr == nullptr && eighth.length == 0);
    kref.deallocate_bytes(block_info_t<V>{frames[3]}); // free @+96
    const block_info_t<V> again = kref.allocate_bytes(32);
    check("freeing frame 3 ( +96 ) and re-asking reuses +96",
          again.ptr == bucket_buf + 96 && again.length == 32);
    check("bucket ownership: {+64,32} yes; {+240,32} no ( past the "
          "7*32=224-byte data region -- the slack/metadata zone is not "
          "owned )",
          kref.is_owner<char>({bucket_buf + 64, 32}, alloc_info_t<V>{}) ==
                  may_bool_t::yes &&
              kref.is_owner<char>({bucket_buf + 240, 32}, alloc_info_t<V>{}) ==
                  may_bool_t::no);
    // a WRONG-allocator deallocate: a pool block freed through the
    // bucket ref silently no-ops ( forwarded to the null_alloc upstream )
    auto blk = pref.allocate_bytes(8);
    char *const wrong_blk = blk.ptr; // release mode keeps it after the move
    check("the wrong-allocator victim: the last 8-byte pool ask lands at "
          "+160 ( class 3 block 4 -- the lowest free block after the two "
          "vectors died , per the score order [3,2,1,0,4] )",
          wrong_blk == pool_buf + 160 && blk.length == 8);
    check("freeing a POOL block through the BUCKET ref silently no-ops: "
          "the bucket answers is_owner NO , the null_alloc upstream "
          "swallows the free , the call still answers SUCCESS -- the block "
          "is simply LEAKED inside the pool ( a wrong-allocator deallocate "
          "is a silent success , not an error ) . ORACLE #3: my first "
          "draft also claimed the std::move leaves blk nulled -- WRONG in "
          "release ( deallocate_bytes clears the parameter only when "
          "check_the_alloc_info / MJZ_IN_DEBUG_MODE is on , "
          "alloc_ref.hpp:1033 )",
          kref.is_owner<char>({wrong_blk, 8}, alloc_info_t<V>{}) ==
                  may_bool_t::no &&
              kref.deallocate_bytes(std::move(blk)) &&
              pref.is_owner<char>({wrong_blk, 8}, alloc_info_t<V>{}) ==
                  may_bool_t::yes);
  }

  // == 7. the block bitmap itself (block_states.hpp) ==
  std::printf("\n== 7. the block bitmap (blk_state_t: bit SET = free, bit "
              "CLEAR = allocated) ==\n");
  {
    char meta[2];
    blk_state_t<V> bs{};
    bs.num_blocks = 16;
    bs.bits_of_block_aliveness_metadata_ptr = meta;
    bs.init();
    blk_state_t<V>::blocks_ncx_info info{}; // align_mask 0: always aligned
    const bool init_ff =
        (unsigned char)meta[0] == 0xFF && (unsigned char)meta[1] == 0xFF;
    const auto r3 = bs.alloc_block_range(3, 3, false, info);
    const bool took = (unsigned char)meta[0] == 0xF8;
    bs.dealloc_block_range(r3);
    check("init sets every bit ( all free -> 0xFF ); alloc exact 3 "
          "answers {0,3} and clears bits 0-2 -> byte 0xF8; dealloc "
          "restores 0xFF",
          init_ff && r3.begin_index == 0 && r3.len == 3 && took &&
              (unsigned char)meta[0] == 0xFF);
    // fragmentation contrast on IDENTICAL state: free runs [0..6] [8..10]
    const auto all16 = bs.alloc_block_range(16, 16, false, info); // take all
    bs.dealloc_block_range({0, 7});                               // free 0-6
    bs.dealloc_block_range({8, 3});                               // free 8-10
    const auto ff = bs.alloc_block_range(2, 4, false, info);
    bs.dealloc_block_range(ff);
    const auto bf = bs.alloc_block_range(2, 4, true, info);
    check("taking all 16 answers {0,16}; then first-fit vs best-fit on the "
          "same fragmentation ( free runs [0..6] and [8..10] ): a min2/max4 "
          "ask answers first-fit {0,2} ( the FAST MODE stops at exactly min "
          "blocks ) vs best-fit {8,3} ( the SMALLEST whole run , clamped to "
          "max )",
          all16.begin_index == 0 && all16.len == 16 && ff.begin_index == 0 &&
              ff.len == 2 && bf.begin_index == 8 && bf.len == 3);
    // deinit: the leak check is a release-mode no-op
    blk_state_t<V> bs2{};
    bs2.num_blocks = 16;
    bs2.bits_of_block_aliveness_metadata_ptr = meta;
    bs2.init();
    (void)bs2.alloc_block_range(1, 1, false, info);
    check("deinit() answers TRUE even with a block still held -- the "
          "leak check is `if constexpr (!MJZ_IN_DEBUG_MODE) return true` "
          "( block_states.hpp:284 , release-mode no-op , and byte-granular "
          "even in debug )",
          bs2.deinit());
  }

  std::printf("\nRESULT: slotcar %llu/%llu checks passed, %llu failed\n",
              (ull)(g_checks - g_failed), (ull)g_checks, (ull)g_failed);
  return int(g_failed);
}

} // namespace slotcar_demo

using slotcar_demo::run_slotcar;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_usage_slotcar(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_slotcar();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_USAGE_SLOT_CAR_FILE_
