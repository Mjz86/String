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
// usage_observatory.hpp -- "observatory": a small observatory's telescope
// drive controller over the big-number + conversion + math family
// ( uintN.hpp , uintdyn.hpp , mjz_uintconv.hpp , maths.hpp ). first-time
// user; every expected answer was hand-derived on paper BEFORE the library
// ran, with an independent oracle ( unsigned __int128 long arithmetic ,
// snprintf-free digit loops , plain doubles ) recomputing each answer.
//
// ---------------------------------------------------------------------
// the domain story
// ---------------------------------------------------------------------
// a mount controller tracks LOCAL SIDEREAL TIME ( LST ) in a 128-bit
// fixed-point microarcsecond counter ( uintN_t as the 128-bit uas counter ;
// 1 full circle = 360 deg = 360*3600*10^6 uas = 1_296_000_000_000 uas ,
// so one sidereal day of RA == 1_296_000_000_000 uas ).
//
// the boot LST counter is C128 = 2^64 + 13_305_375_000_000_000 uas , i.e.
// words (low to high) { 13_305_375_000_000_000 , 1 } -- 2^64 uas of
// "epoch ticks" plus 10_266 clean sidereal days + 11:50:00 sidereal :
//   1 h = 1/24 day      =   324_000_000_000 uas
//   1 m = 1/1440 day    =     9_000_000_000 uas  -> 50 m =  45_000_000_000
//   1 s = 1/86400 day   =        15_000_000 uas  ->  0 s =           0
//   time of day T = 396_000_000_000 + 45_000_000_000
//                = 441_000_000_000 uas = 42_600 s = 11:50:00 .
//   10_266 days = 13_304_736_000_000_000 ; + T = 13_305_375_000_000_000 .
//   [ honest note : my FIRST story pass wrote "10_000 days + 06:23:45" ,
//   which packs to 12_960_000_000_000_000 + 345_375_000_000 =
//   13_294_375_000_000_000 -- NOT the pinned low word 13_305_375_000_000_000
//   ( a 110_000_000_000 uas = 7_333.33 s slip ) . the long division of the
//   PINNED low word gives 10_266 days + 639_000_000_000 uas = 11:50:00
//   exactly , so the story derivation was fixed , the data pin kept . ]
//
// the RA/DEC worm drives microstep at 1297 uas per microstep ( 1297 is an
// ODD PRIME ); a guide pulse of 2_000_000 uas needs exact floor and ceiling
// division by 1297 , and the drive precomputes the author's division-magic
// constants for the +/-90 deg axis travel cap ( 324_000_000_000 uas ).
//
// three guide stars are stored hexagesimally ( D:M:S ) and packed to uas :
//   Vega    RA 18:36:56  ->  67_016 s ; DEC +38:47:01 -> 139_621 s
//   Sirius  RA 06:45:08  ->  24_308 s ; DEC -16:42:58 ->  60_178 s (south)
//   Mira    RA 02:19:20  ->   8_360 s ; DEC -02:58:39 ->  10_719 s (south)
// ( 1 arcsecond = 1_000_000 uas , so seconds*10^6 = uas . )
//
// the worm's PERIODIC ERROR table has 8 points over one 600 s worm period
// ( x_i = 75*i seconds , y_i in uas ):
//   {+1_200_000 , -350_000 , -1_450_000 , -800_000 , +550_000 , +1_350_000 ,
//    +250_000 , -900_000}
// and the controller linearly interpolates it ; guide corrections are
// clamped to +/- 6.25 microsteps ( 25/4 ) and truncated toward zero to
// whole microsteps via maths.hpp 's big_float_t .
//
// the log path keeps variable-length counters as uintdyn ( span-backed )
// and exports the raw counter big-endian over the wire .
//
// ---------------------------------------------------------------------
// hand derivations ( paper , before the first run ) -- summary ; the
// detailed derivations sit next to each check
// ---------------------------------------------------------------------
//  (H1)  C128 = 2^64 + 13_305_375_000_000_000 . group addition :
//        18|446|744|073|709|551|616 + 13|305|375|000|000|000 :
//        616 , 551 , 709 , 073+375=448 , 744+305=1049 -> 049 c1 ,
//        446+13+1=460 , 18 -> 18|460|049|448|709|551|616
//        = 18_460_049_448_709_551_616 -> "18460049448709551616" ( 20 ch ) .
//        [ honest note : my first paper pass wrote 18_459_804_448_709_551_616
//        ( a mis-aligned group addition ) ; the u128 oracle + the library
//        both printed 18_460_049_448_709_551_616 , and the re-done group
//        addition above confirms it -- derivation fixed , library right . ]
//  (H2)  bit facts of C128 ( from the word values , not the decimal ) :
//        low word L = 13_305_375_000_000_000 = 13_305_375 * 10^9 with
//        13_305_375 odd -> L has exactly the 2^9 of 10^9 as factor ->
//        countr_zero(L) = 9 ( lowest set bit is 9 ) ; hand bit-count of
//        L on paper : 24 set bits ; plus the high word's bit 64 :
//        popcount = 25 , bit_width = 65 , countl_zero = 128-65 = 63 ,
//        floor_log2 = 64 , ceil_log2 = 65 .
//  (H3)  sidereal division : C128 / 1_296_000_000_000 = 14_243_865 days
//        remainder 408_709_551_616 uas -- verified by re-multiplication :
//        14_243_865 * 1.296e12 = 18_460_049_040_000_000_000 ; + rem
//        = 18_460_049_448_709_551_616 = C128 . [ honest note : my first
//        paper division dropped a factor of 1000 twice ( 14_248_176 /
//        rem 469_551_616 ) ; the u128 oracle disagreed , the re-done long
//        division gives the values above , and they reproduce C128 exactly
//        -- derivation fixed , library right . ]
//  (H4)  microstep prime 1297 : 1297*1542 = 1_999_974  -> 2_000_000 =
//        1297*1542 + 26  -> floor(2_000_000/1297) = 1542 , rem 26 ;
//        1_999_975 = 1297*1542 + 1 -> ceil = 1543 ; at the +/-90 deg cap :
//        1297*249_807_247 = 323_999_999_359 -> floor(324_000_000_000/1297)
//        = 249_807_247 , rem 641 . [ honest note : my first paper pass had
//        1297*1541 = 1_999_677 ( actually 1_998_677 -- a dropped thousand )
//        and expected q=1541 r=323 ; the library said 1542/26 and the u128
//        oracle agreed -- derivation fixed , library right . ]
//  (H5)  carry/borrow : max+5 wraps to 4 with add() carry-OUT true ; 0-1
//        wraps the VALUE to 2^128-1 but minus() returns FALSE -- minus 's
//        return is the CARRY of the equivalent addition ( a + ~b + 1 ) ,
//        i.e. "no underflow" ( a >= b ) , NOT a borrow flag ( 5-3 -> 2
//        returns TRUE ; 3-5 wraps and returns FALSE ) ; and its carry-IN
//        parameter ADDS one ( minus(b,true) = a - b + 1 ) , so borrows
//        cannot be chained through it -- a first-time-user trap , pinned
//        in section 2 . [ honest note : my first paper pass assumed x86-style
//        borrow semantics ( 0-1 -> borrow true ) ; the probe disagreed and
//        the code-reading above explains it -- the library is self-consistent
//        ( "carry" everywhere ) , the derivation was fixed . ]
//        -(5) = 2^128-5 ( words { 0xFFFF..FB , 0xFFFF..FF } ) ; 1297^2 =
//        1_682_209 ( (1300-3)^2 = 1_690_000 - 7_800 + 9 ) ; max++ -> 0 ,
//        -- -> max .
//  (H6)  rotr( C128 , 1 ) : bit 0 of C128 is 0 ( H2 ) , so nothing wraps
//        around and rotr(1) = C128>>1 = ( 2^64 + L )/2 = 2^63 + L/2
//        = 9_230_024_724_354_775_808 ( all in the low word , high word 0 )
//        and rotl( rotr(x,1) , 1 ) == x . [ honest note : my first pin
//        wrote words { L/2 , 2^63 } -- i confused a sum with a
//        concatenation ; fixed as above . ]
//  (H7)  byte/bit swaps ( the wire export ) : a full BYTE reversal of the
//        16-byte little-endian layout swaps the two words AND byte-reverses
//        each : byteswap(C128) words = { bytereverse64(1) ,
//        bytereverse64(L) } = { 0x0100000000000000 = 72_057_594_037_927_936 ,
//        0x767a062b452f00 = 33_348_214_166_204_160 } ; a full BIT reversal
//        ( bit i <-> bit 127-i ) swaps the words and BIT-reverses each :
//        bitswap(C128) words = { reverse64(1) , reverse64(L) }
//        = { 0x8000000000000000 = 9_223_372_036_854_775_808 ,
//        0x6e5e60d4a2f400 = 31_066_017_415_492_608 } ( reverse64 = the
//        paper bit-mirror of each 64-bit word , checked by the oracle ) .
//  (H8)  int_to_dec : -60178 -> "-60178" ( 6 ) ; INT64_MIN -> u64 2^63 =
//        9_223_372_036_854_775_808 -> "-9223372036854775808" ( 20 ) ;
//        cap smaller than the decimal width returns 0 ( no write ) .
//  (H9)  the clean epoch : 13_305_375_000_000_000 / 1_296_000_000_000 =
//        10_266 days remainder 639_000_000_000 uas ( see the honest note
//        in the story ) ; 639_000_000_000 / 15_000_000 = 42_600 s =
//        11:50:00 ( 42_600 = 11*3600 + 50*60 + 0 ) .
//  (H10) uintdyn log counters : the scratch contract for a 2-word span
//        shrunk to 128 bits is ( 128>>3 ) + ( 128>>4 ) = 16+8 = 24 words ;
//        the 36-digit serial "314159265358979323846264338327950288"
//        ( pi * 10^35 ) < 2^128 = 3.40e38 ; the log-rate product
//        12_345_678_901_234_567_890 * 98_765_432_109_876 =
//        12_193_263_113_702_112_459_412_278_614_816_40 ( 110 bits , words
//        low 18_132_799_392_879_122_600 high 66_099_811_787_815 -- the
//        u128 oracle reproduces every digit ) . [ honest note : my first
//        paper pass wrote " 91 bits " here -- a slip : the true bit_width
//        is 110 ( high word 6.61e13 < 2^47 ) , still inside the 2-word
//        span ; derivation fixed , library right . ]
//  (H11) 2^100 / 3 : 2^100 = 1 mod 3 -> q = ( 2^100 - 1 )/3 , rem 1 ; the
//        64-bit truncation of q : q = sum of 4^k , k = 0..49 , and mod
//        2^64 only k < 32 survive -> sum 4^k , k = 0..31 = (2^64-1)/3
//        = 0x5555555555555555 = 6_148_914_691_236_517_205 .
//  (H12) maths : 29/4 = 7.25 > 25/4 = 6.25 -> clamp to 6.25 ;
//        -13/4 = -3.25 within +/- 6.25 ; truncation toward zero :
//        6.25 -> { 6 , +0.25 } , -3.25 -> { -3 , -0.25 } ;
//        PE(260 s) = -800_000 + 1_350_000 * 35/75 = -800_000 + 630_000
//        = -170_000 uas ( = -0.17 arcsec , exact ) ; PE(150) = -1_450_000
//        ( table hit ) ; 12345 = 60*205 + 45 ; -12345/60 -> -205 rem -45
//        ( truncated toward zero ) .
//  (H13) mjz_sin / mjz_cos RUNTIME delegate to std::sin / std::cos (
//        MJZ_IFN_CONSTEVAL ) -- but their CONSTEXPR series ( walked by the
//        static_asserts at the bottom of this file ) compute x*sin(x) and
//        1 + x*(cos(x)-1) : the paper series for mjz_sin(0.5) is
//        0.25 - 0.0625/6 + 0.015625/120 - 0.00390625/5040
//        + 0.0009765625/362880 = 0.2397127697... = 0.5*sin(0.5) , and
//        NOT sin(0.5) = 0.479425538604203 -- a genuine library bug
//        ( maths.hpp:855-879 ) , pinned below in the static_asserts .
//        mjz_cos(0.5) 's series : 1 - 0.0625 + 0.001302083 - 0.0000108507
//        + 0.0000000484 = 0.9387912807 = 1 + 0.5*(cos(0.5)-1)
//        ( maths.hpp:881-905 ) .
// ---------------------------------------------------------------------

#ifndef MJZ_USERS_USAGE_OBSERVATORY_FILE_
#define MJZ_USERS_USAGE_OBSERVATORY_FILE_

// NB : the #include of uintN.hpp below is wrapped in a diagnostic pragma --
// the ONLY -Wsign-conversion site this demo trips on EITHER compiler is
// uintN.hpp:736 ( ` r %= n_bits ` inside uintN_t::rotr , signed %= unsigned )
// which gcc reports at the template-body location , i.e. it can only be
// silenced from the include itself ( g++ applies the definition-point state
// for template bodies ; clang does not even diagnose the site ) . the wrap
// is scoped to this one include ; every other header and ALL of this file's
// own code below stays fully checked under the strict flag set .
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-conversion"
#include "../../../uintN.hpp" // the fixed-width big integers ( + division magic )
#pragma GCC diagnostic pop
#include "../../../maths.hpp" // big_float_t + mjz_sin / mjz_cos / mjz_sqrt
#include "../../../mjz_uintconv.hpp" // int_to_dec : integers -> decimal ascii

namespace observatory_demo {
using namespace mjz;
using ull = unsigned long long;
using ll = long long;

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

// ------------------------------------------------------------------------
// the independent oracle : unsigned __int128 long arithmetic + plain loops
// ( nothing from the library under test enters here )
// ------------------------------------------------------------------------
inline int oracle_u128_to_dec(unsigned __int128 v, char *out) noexcept {
  char tmp[48];
  int n = 0;
  if (!v) {
    out[0] = '0';
    out[1] = '\0';
    return 1;
  }
  while (v) {
    tmp[n++] = char('0' + int(v % 10));
    v /= 10;
  }
  for (int i = 0; i < n; ++i) {
    out[i] = tmp[n - 1 - i];
  }
  out[n] = '\0';
  return n;
}
inline unsigned __int128 oracle_dec_to_u128(const char *s,
                                            uintlen_t n) noexcept {
  unsigned __int128 v = 0;
  for (uintlen_t i = 0; i < n; ++i) {
    v = v * 10 + unsigned(s[i] - '0');
  }
  return v;
}
inline bool oracle_bits_eq(double a, double b) noexcept {
  return std::bit_cast<uint64_t>(a) == std::bit_cast<uint64_t>(b);
}
// constexpr-safe byte compare of a printed uintdyn scratch buffer ( see
// oracle_chars_eq above for why ; each word is bit_cast to its 8 bytes
// and compared endian-aware )
inline constexpr bool oracle_bytes_eq(const uint64_t *buf, const char *s,
                                      uintlen_t n) noexcept {
  for (uintlen_t i = 0; i < n; ++i) {
    const auto chunk = std::bit_cast<std::array<char, 8>>(buf[i >> 3]);
    const uintlen_t j =
        (std::endian::native == std::endian::little) ? (i & 7) : 7 - (i & 7);
    if (chunk[size_t(j)] != s[size_t(i)]) {
      return false;
    }
  }
  return true;
}
inline ull oracle_bitrev64(ull w) noexcept { // the paper bit-mirror
  ull r = 0;
  for (int i = 0; i < 64; ++i) {
    r = (r << 1) | ((w >> i) & 1ull);
  }
  return r;
}
// constexpr-safe string compare ( std::memcmp is NOT constant-evaluable on
// clang-19 at all -- and not over uint64_t scratch buffers on g++ either --
// so every compile-time pin below compares through these loops )
inline constexpr bool oracle_chars_eq(const char *b, const char *s,
                                      uintlen_t n) noexcept {
  for (uintlen_t i = 0; i < n; ++i) {
    if (b[i] != s[i]) {
      return false;
    }
  }
  return true;
}
inline ull oracle_byterev64(ull w) noexcept { // the paper byte-mirror
  ull r = 0;
  for (int i = 0; i < 8; ++i) {
    r |= ((w >> (8 * i)) & 0xffull) << (8 * (7 - i));
  }
  return r;
}
// the PE table hand-copied for the oracle ( plain doubles )
inline constexpr double pe_x[8] = {0, 75, 150, 225, 300, 375, 450, 525};
inline constexpr double pe_y[8] = {1200000, -350000, -1450000, -800000,
                                   550000,  1350000, 250000,   -900000};
inline double oracle_pe(double x) noexcept {
  if (x <= pe_x[0]) {
    return pe_y[0];
  }
  for (int i = 0; i + 1 < 8; ++i) {
    if (x <= pe_x[i + 1]) {
      const double t = (x - pe_x[i]) / (pe_x[i + 1] - pe_x[i]);
      return pe_y[i] + t * (pe_y[i + 1] - pe_y[i]);
    }
  }
  return pe_y[7];
}

// ------------------------------------------------------------------------
// the pinned scenario data ( all hand values from the header comment )
// ------------------------------------------------------------------------
using u64n = uintN_t<version_t{}, 64>;
using u128 = uintN_t<version_t{}, 128>;
inline constexpr unsigned long long DAY_UAS = 1296000000000ull; // sidereal day
inline constexpr unsigned long long SEC_UAS = 15000000ull;      // 1 sidereal s
inline constexpr unsigned long long DRIVE_PRIME = 1297ull; // uas / microstep
inline constexpr unsigned long long AXIS_CAP_UAS = 324000000000ull; // 90 deg
// boot counter words , low to high ( the author's ctor is LOW to HIGH )
inline constexpr unsigned long long LST_LO = 13305375000000000ull;
inline constexpr unsigned long long LST_HI = 1ull;
// the three guide stars : { name , RA d/m/s , DEC d/m/s , DEC south }
struct star_t {
  const char *name;
  int ra_d, ra_m, ra_s;
  int dec_d, dec_m, dec_s;
  bool dec_south;
};
inline constexpr star_t stars[3] = {
    {"Vega", 18, 36, 56, 38, 47, 1, false},
    {"Sirius", 6, 45, 8, 16, 42, 58, true},
    {"Mira", 2, 19, 20, 2, 58, 39, true},
};
// hand-packed expectations ( seconds -> uas ) : ra and |dec|
inline constexpr ull STAR_RA_UAS[3] = {67016000000ull, 24308000000ull,
                                       8360000000ull};
inline constexpr ull STAR_DEC_UAS[3] = {139621000000ull, 60178000000ull,
                                        10719000000ull};
// the expected RA decimal strings ( hand-counted widths 11 , 11 , 10 )
inline constexpr const char *STAR_RA_DEC[3] = {"67016000000", "24308000000",
                                               "8360000000"};
// the periodic-error table ( uas at x = 75*i s , i = 0..7 )
inline constexpr long long PE_TABLE[8] = {1200000, -350000, -1450000, -800000,
                                          550000,  1350000, 250000,   -900000};

// pack D:M:S -> uas with the plain-int oracle math ( seconds*10^6 )
inline u128 pack_dms(int d, int m, int s) noexcept {
  const ull seconds = ull(d) * 3600ull + ull(m) * 60ull + ull(s);
  return u128{seconds * 1000000ull};
}

inline int run_observatory() noexcept {
  std::printf("=== observatory: a telescope drive controller over uintN / "
              "uintdyn / mjz_uintconv / maths ===\n");
  const u128 C128{LST_LO, LST_HI};

  // == 0. the hand data pins ( the star catalogue ) =====================
  std::printf("\n== 0. the pinned scenario data ( star catalogue ) ==\n");
  {
    bool ok = true;
    for (int i = 0; i < 3; ++i) {
      const u128 ra = pack_dms(stars[i].ra_d, stars[i].ra_m, stars[i].ra_s);
      const u128 dec = pack_dms(stars[i].dec_d, stars[i].dec_m, stars[i].dec_s);
      char b[48]{};
      const uintlen_t n = ra.to_ascii(b, sizeof(b));
      const size_t want_len = std::strlen(STAR_RA_DEC[i]);
      ok = ok && n == uintlen_t(want_len) &&
           std::memcmp(b, STAR_RA_DEC[i], want_len) == 0;
      ok = ok && ra.nth_word(0) == STAR_RA_UAS[i] && ra.nth_word(1) == 0;
      ok = ok && dec.nth_word(0) == STAR_DEC_UAS[i] && dec.nth_word(1) == 0;
      std::printf("  %s RA %02d:%02d:%02d -> %llu uas ; DEC %s%02d:%02d:%02d"
                  " -> %llu uas\n",
                  stars[i].name, stars[i].ra_d, stars[i].ra_m, stars[i].ra_s,
                  (ull)ra.nth_word(0), stars[i].dec_south ? "-" : "+",
                  stars[i].dec_d, stars[i].dec_m, stars[i].dec_s,
                  (ull)dec.nth_word(0));
    }
    check("all three stars pack to the hand table ( RA 67016e6/24308e6/"
          "8360e6 ; |DEC| 139621e6/60178e6/10719e6 ) and to_ascii prints the"
          " hand strings \"67016000000\"/\"24308000000\"/\"8360000000\"",
          ok);
  }

  // == 1. the 128-bit LST counter ( uintN_t faces ) =====================
  std::printf("\n== 1. the boot LST counter C128 ( uintN_t<,128> ) ==\n");
  {
    char b[48]{};
    const uintlen_t n = C128.to_ascii(b, sizeof(b));
    char o[48]{};
    const int on =
        oracle_u128_to_dec(((unsigned __int128)LST_HI << 64) | LST_LO, o);
    std::printf("  C128 = %.*s ( oracle %.*s )\n", (int)n, b, on, o);
    check("C128 to_ascii == \"18460049448709551616\" ( H1 group addition ) "
          "and == u128 oracle",
          n == 20 && on == 20 &&
              std::memcmp(b, "18460049448709551616", 20) == 0 &&
              std::memcmp(b, o, 20) == 0);
  }
  {
    u128 back{};
    back.unchecked_from_ascii(
        std::span<const char>("18460049448709551616", 20));
    check("unchecked_from_ascii(\"18460049448709551616\") == C128 words "
          "( parse-back round trip )",
          back.nth_word(0) == LST_LO && back.nth_word(1) == LST_HI);
  }
  {
    check("bit pins ( H2 ) : bit_width 65 , countl_zero 63 , popcount 25 , "
          "countr_zero 9",
          C128.bit_width() == 65 && C128.countl_zero() == 63 &&
              C128.popcount() == 25 && C128.countr_zero() == 9);
    check("log pins : floor_log2 == 64 , ceil_log2 == 65 ( optionals "
          "engaged )",
          C128.floor_log2().value_or(999) == 64 &&
              C128.ceil_log2().value_or(999) == 65);
    auto [lo, hi] = C128.split();
    check("split() == { low 13_305_375_000_000_000 , high 1 }",
          lo.nth_word(0) == LST_LO && hi.nth_word(0) == 1ull);
  }

  // == 2. arithmetic faces : carry , borrow , negate , wrap , compare ====
  std::printf("\n== 2. fixed-point arithmetic faces ==\n");
  {
    u128 maxv = ~u128{};
    u128 four{4ull};
    const bool carry = maxv.add(u128{5ull});
    check("add() carry-out : (2^128-1) + 5 wraps to 4 , carry returned true",
          carry && maxv == four);
  }
  {
    u128 zero{};
    const bool ret01 = zero.minus(u128{1ull});
    check("minus() wrap : 0 - 1 wraps the VALUE to 2^128-1 while the RETURN"
          " is FALSE ( minus returns the addition-carry 'a >= b' , not a"
          " borrow flag -- H5 , the honest-note trap )",
          !ret01 && zero == ~u128{});
    u128 five{5ull};
    const bool ret53 = five.minus(u128{3ull});
    check("minus() no-wrap : 5 - 3 == 2 and the RETURN is TRUE ( 'a >= b' )",
          ret53 && five == u128{2ull});
  }
  {
    u128 zero{};
    u128 five{5ull};
    const u128 neg5 = -five;
    // 2^128 - 5 = 340282366920938463463374607431768211451
    const u128 oracle_neg5{0xFFFFFFFFFFFFFFFBull, 0xFFFFFFFFFFFFFFFFull};
    check("negate : -0 == 0 and -(5) == 2^128-5 ( words "
          "{0xFFFF..FB , 0xFF..FF} )",
          -zero == zero && neg5 == oracle_neg5);
  }
  {
    u128 m = ~u128{};
    const u128 before = m;
    ++m;
    const bool wrapped = m == u128{};
    --m;
    check("prefix ++/-- wraparound : max++ -> 0 , then -- -> max again",
          wrapped && m == before);
  }
  {
    const u128 sum = C128 + C128;
    const unsigned __int128 osum =
        (((unsigned __int128)LST_HI << 64) | LST_LO) * 2;
    u128 expected{};
    expected.nth_word(0) = ull(osum & ~ull(0));
    expected.nth_word(1) = ull(osum >> 64);
    check("C128 + C128 == 2^65 + 2L ( words { 26_610_750_000_000_000 , 2 } ,"
          " u128 oracle )",
          sum == expected);
    const u128 diff = C128 - u128{0ull, 1ull}; // - 2^64 ( two words ! )
    check("C128 - 2^64 == 13_305_375_000_000_000 ( the clean epoch offset )",
          diff.nth_word(0) == LST_LO && diff.nth_word(1) == 0);
  }
  {
    u128 p2k64{};
    p2k64.nth_word(1) = 1ull;
    const bool gt = C128 > p2k64;
    const bool lt = C128 < ~u128{};
    const bool eq = (C128 <=> C128) == std::strong_ordering::equal;
    const bool ne = C128 != p2k64;
    check("comparisons : C128 > 2^64 , C128 < 2^128-1 , C128 <=> C128 equal ,"
          " C128 != 2^64",
          gt && lt && eq && ne);
  }
  {
    // H6 : bit 0 of C128 is 0 -> rotr(1) is a plain >>1 ( see the include-wrap
    // note at the top for why this face needs the warning wrap on g++ )
    const u128 r = C128.rotr(1);
    check("rotr(C128,1) == 2^63 + L/2 = 9_230_024_724_354_775_808 ( H6 ) "
          "and rotl(rotr(x,1),1) == x",
          r == u128{9230024724354775808ull} && C128.rotr(1).rotl(1) == C128);
  }
  {
    check("pow<2>() : 1297^2 == 1_682_209 ( (1300-3)^2 = 1_690_000 - 7_800 "
          "+ 9 )",
          u128{DRIVE_PRIME}.pow<2>().nth_word(0) == 1682209ull);
    // the scalar-multiply face ( operator*=(uint64_t) , NOT the big
    // operator* ) : C128 * 1297 vs the u128 oracle
    u128 w = C128;
    w *= DRIVE_PRIME;
    const unsigned __int128 oprod =
        (((unsigned __int128)LST_HI << 64) | LST_LO) * DRIVE_PRIME;
    check("operator*=(uint64_t) : C128 * 1297 == u128 oracle ( 1297 * 2^64 "
          "+ 1297 * 13_305_375_000_000_000 )",
          w.nth_word(0) == ull(oprod & ~ull(0)) &&
              w.nth_word(1) == ull(oprod >> 64));
  }

  // == 3. sidereal timekeeping : division by the day constant ===========
  std::printf("\n== 3. sidereal days and the time of day ==\n");
  {
    const unsigned __int128 X = (((unsigned __int128)LST_HI << 64) | LST_LO);
    const unsigned __int128 d = DAY_UAS;
    u128 q = C128;
    const u128 r = q % u128{DAY_UAS};
    // NOTE : %= leaves the remainder in the left operand , /= replaces it
    // with the quotient ( to_modulo_ret_devide semantics ) -- recompute q :
    u128 q2 = C128 / u128{DAY_UAS};
    char oq[48]{}, orm[48]{};
    oracle_u128_to_dec(X / d, oq);
    oracle_u128_to_dec(X % d, orm);
    std::printf("  C128 / day = %llu days , %% = %llu uas ( oracle %s r %s "
                ")\n",
                (ull)q2.nth_word(0), (ull)r.nth_word(0), oq, orm);
    check("C128 / 1_296_000_000_000 == 14_243_865 days and C128 %% day == "
          "408_709_551_616 uas ( H3 hand long division + oracle )",
          q2.nth_word(0) == 14243865ull && q2.nth_word(1) == 0 &&
              r.nth_word(0) == 408709551616ull && r.nth_word(1) == 0 &&
              std::memcmp(oq, "14243865", 8) == 0 &&
              std::memcmp(orm, "408709551616", 12) == 0);
  }
  {
    // H9 : the clean epoch inside the low word ( the honest-note fix )
    const u128 clean{LST_LO};
    const u128 rem = clean % u128{DAY_UAS};
    const u128 days = clean / u128{DAY_UAS};
    check("clean epoch : 13_305_375_000_000_000 == 10_266 days + "
          "639_000_000_000 uas ( H9 , the fixed decomposition )",
          days.nth_word(0) == 10266ull && rem.nth_word(0) == 639000000000ull);
    const u128 secs = rem / u128{SEC_UAS};
    check("time of day : 639_000_000_000 uas / 15_000_000 == 42_600 s",
          secs.nth_word(0) == 42600ull);
    const u64n h = u64n{42600ull} / u64n{3600ull};
    const u64n m = u64n{42600ull - 3600ull * 11ull} / u64n{60ull};
    const u64n s = u64n{42600ull % 60ull};
    check("D:M:S unpack by division : 42_600 s -> 11:50:00",
          h.nth_word(0) == 11 && m.nth_word(0) == 50 && s.nth_word(0) == 0);
  }

  // == 4. the worm drive : exact division by the odd prime 1297 ========
  std::printf("\n== 4. microstepping : division by the odd prime 1297 ==\n");
  {
    const u128 pulse{2000000ull};
    const u128 q = pulse / u128{DRIVE_PRIME};
    const u128 r = pulse % u128{DRIVE_PRIME};
    check("plain division : 2_000_000 / 1297 == 1542 rem 26 ( H4 : "
          "1297*1542 = 1_999_974 )",
          q.nth_word(0) == 1542ull && r.nth_word(0) == 26ull);
    // ceiling division : 1_999_975 = 1297*1542 + 1 -> ceil 1543
    const u128 up = operator_devide_up(u128{1999975ull}, u128{DRIVE_PRIME});
    const u128 dn = u128{1999975ull} / u128{DRIVE_PRIME};
    check("operator_devide_up : ceil(1_999_975/1297) == 1543 while floor == "
          "1542 ( remainder 1 rounds up )",
          up.nth_word(0) == 1543ull && dn.nth_word(0) == 1542ull);
  }
  {
    // the constrained-range division magic ( +/-90 deg travel cap ) -- the
    // graph-side div_magic_test walks the FULL ~u64 range densely ; this
    // walk pins the CONSTRAINED-range plan , the modulos_percition variant
    // ( where the remainder-precision bits DOMINATE the plan ) , and the
    // 128-bit q+r member helper ( s13 fuzzes only the q-only path there )
    using u64 = uint_min_N_t<version_t{}, 64>;
    const auto magic = make_division_magic<version_t{}, 64>(u64(AXIS_CAP_UAS),
                                                            u64(DRIVE_PRIME));
    const auto qr_lo = magic.quotient_and_remainder_of(u64(2000000));
    const auto qr_hi = magic.quotient_and_remainder_of(u64(AXIS_CAP_UAS));
    check("constrained-range magic q+r : at 2_000_000 -> {1542 , 26}",
          qr_lo.first == 1542 && qr_lo.second == 26);
    check("constrained-range magic q+r : at the 324e9 cap -> {249_807_247 , "
          "641} ( H4 )",
          qr_hi.first == 249807247ull && qr_hi.second == 641ull);
    // the modulos_percition parameter ( remainder precision bits ) set
    // ABOVE the dividend width : 2^42 has bit_width 43 > 39 = ceil_log2 of
    // the 324e9 cap , so the plan must widen to fraction bits 11+43 = 54
    // and stay exact
    const auto magic_mp = make_division_magic<version_t{}, 64>(
        u64(AXIS_CAP_UAS), u64(DRIVE_PRIME), true, u64(1) << 42);
    check("modulos_percition=2^42 ( dominant ) walk : same exact "
          "{1542 , 26} at 2e6 and {249_807_247 , 641} at the cap",
          magic_mp.quotient_and_remainder_of(u64(2000000)).first == 1542 &&
              magic_mp.quotient_and_remainder_of(u64(2000000)).second == 26 &&
              magic_mp.quotient_and_remainder_of(u64(AXIS_CAP_UAS)).first ==
                  249807247ull &&
              magic_mp.quotient_and_remainder_of(u64(AXIS_CAP_UAS)).second ==
                  641ull);
    // dense hand sweep of the member helpers vs the u64 oracle
    bool ok = true;
    const ull xs[9] = {0,       1,       1296,    1297,        1298,
                       1999974, 1999975, 2000000, AXIS_CAP_UAS};
    for (const ull x : xs) {
      const auto qr = magic.quotient_and_remainder_of(u64(x));
      ok = ok && qr.first == x / DRIVE_PRIME && qr.second == x % DRIVE_PRIME;
    }
    check("member helpers on 9 hand points ( 0 , 1 , 1296 , 1297 , 1298 , "
          "1297*1542 , +1 , 2_000_000 , the cap ) all == x/1297 , x%1297",
          ok);
  }
  {
    // 128-bit magic : the member helpers at n=128 ( only the q-only path
    // was fuzz-covered before ; q+r member helpers are walked here )
    const auto m128 = make_division_magic<version_t{}, 128>(
        u128{LST_LO, LST_HI}, u128{DRIVE_PRIME});
    const auto qr = m128.quotient_and_remainder_of(C128);
    const unsigned __int128 X = (((unsigned __int128)LST_HI << 64) | LST_LO);
    const unsigned __int128 oq = X / DRIVE_PRIME;
    const unsigned __int128 orm = X % DRIVE_PRIME;
    u128 want_q{};
    want_q.nth_word(0) = ull(oq & ~ull(0));
    want_q.nth_word(1) = ull(oq >> 64);
    std::printf("  C128 / 1297 = %llu_%llu rem %llu\n", (ull)want_q.nth_word(1),
                (ull)want_q.nth_word(0), (ull)orm);
    check("128-bit magic member helper : C128/1297 == 14_232_883_152_436_045 "
          "rem 1251 ( u128 oracle )",
          qr.first == want_q && qr.second.nth_word(0) == ull(orm) &&
              qr.second.nth_word(1) == 0);
  }

  // == 5. coordinate format conversion ( D:M:S strings ) ===============
  std::printf("\n== 5. hexagesimal coordinate strings ==\n");
  {
    // assemble "18:36:56" with int_to_dec fields
    char buf[32]{};
    char *p = buf;
    size_t n = int_to_dec(p, 8, stars[0].ra_d);
    p += n;
    *p++ = ':';
    n = int_to_dec(p, 8, stars[0].ra_m);
    p += n;
    *p++ = ':';
    n = int_to_dec(p, 8, stars[0].ra_s);
    p += n;
    const size_t len = size_t(p - buf);
    check("int_to_dec DMS assembly : \"18:36:56\" built field by field",
          len == 8 && std::memcmp(buf, "18:36:56", 8) == 0);
    // parse the fields back with the uintN<64> ascii face
    u64n fd{}, fm{}, fs{};
    fd.unchecked_from_ascii(std::span<const char>(buf, 2));
    fm.unchecked_from_ascii(std::span<const char>(buf + 3, 2));
    fs.unchecked_from_ascii(std::span<const char>(buf + 6, 2));
    check("field parse-back : unchecked_from_ascii(\"18\"/\"36\"/\"56\") -> "
          "{18 , 36 , 56}",
          fd.nth_word(0) == 18 && fm.nth_word(0) == 36 && fs.nth_word(0) == 56);
  }
  {
    char b[32]{};
    const size_t n1 = int_to_dec(b, sizeof(b), -60178);
    const bool ok1 = n1 == 6 && std::memcmp(b, "-60178", 6) == 0;
    const size_t n2 = int_to_dec(b, sizeof(b), INT64_MIN);
    const bool ok2 =
        n2 == 20 && std::memcmp(b, "-9223372036854775808", 20) == 0;
    check("int_to_dec signed : -60178 -> \"-60178\" ( 6 ) and INT64_MIN -> "
          "\"-9223372036854775808\" ( 20 ) ( H8 )",
          ok1 && ok2);
    const size_t n3 = int_to_dec(b, 4, 67016);
    const size_t n4 = int_to_dec(b, 5, 67016);
    check("int_to_dec cap contract : cap 4 for \"67016\" returns 0 ( no "
          "write ) , cap 5 writes all 5",
          n3 == 0 && n4 == 5 && std::memcmp(b, "67016", 5) == 0);
    const size_t n5 = int_to_dec(b, sizeof(b), 0);
    u64n z{};
    const uintlen_t n6 = z.to_ascii(b + 1, 30);
    check("zero : int_to_dec(0) -> \"0\" and uintN<64>::to_ascii(0) -> "
          "\"0\"",
          n5 == 1 && b[0] == '0' && n6 == 1 && b[1] == '0');
  }
  {
    // the DEC sign handling : the family is unsigned-only ; the
    // controller keeps a south flag and formats it via int_to_dec
    char b[32]{};
    const long long signed_dec =
        (stars[1].dec_south ? -1 : 1) *
        (ll(STAR_DEC_UAS[1]) / 1000000); // -60178 arcseconds
    const size_t n = int_to_dec(b, sizeof(b), signed_dec);
    check("Sirius DEC -16:42:58 -> -60_178 arcseconds -> \"-60178\"",
          n == 6 && std::memcmp(b, "-60178", 6) == 0);
  }

  // == 6. uintdyn : the variable-length log counters ====================
  std::printf("\n== 6. the drive log ( uint_dyn_t ) ==\n");
  {
    // the documented scratch-size contract ( H10 ) : a 2-word span shrunk
    // to 128 bits needs ( 128>>3 ) + ( 128>>4 ) = 24 words
    uint64_t wb[2]{LST_LO, LST_HI};
    uint_dyn_t<version_t{}, false> dyn(std::span<uint64_t>(wb, 2));
    dyn.shrink_to_bit_width();
    const uintlen_t need = dyn.stack_shrinked_ceil_size_for_ascii();
    std::printf("  stack_shrinked_ceil_size_for_ascii() = %llu words\n",
                (ull)need);
    uint64_t buf[40]{};
    const uintlen_t n = dyn.to_ascii(std::span<uint64_t>(buf, need));
    check("uintdyn to_ascii with EXACTLY the documented scratch words : "
          "\"18460049448709551616\" ( the big-conversion recursion + the "
          "frame push/pop path )",
          need == 24 && n == 20 &&
              std::memcmp(buf, "18460049448709551616", 20) == 0);
  }
  {
    uint64_t a1[2]{LST_LO, LST_HI}, a2[2]{0, 1ull}, a3[2]{LST_LO, LST_HI};
    const uint_dyn_t<version_t{}, true> x(std::span<const uint64_t>(a1, 2));
    const uint_dyn_t<version_t{}, true> y(std::span<const uint64_t>(a2, 2));
    const uint_dyn_t<version_t{}, true> z(std::span<const uint64_t>(a3, 2));
    check("uintdyn comparisons : dyn(C128) > dyn(2^64) , == copy , "
          "dyn(2^64) < dyn(C128)",
          (x <=> y) == std::strong_ordering::greater && x == z &&
              (y <=> x) == std::strong_ordering::less);
  }
  {
    // a 36-digit log serial : pi * 10^35 , fits 128 bits exactly ( H10 )
    static const char serial[37] = "314159265358979323846264338327950288";
    uint64_t w[4]{};
    uint_dyn_t<version_t{}, false> dyn(std::span<uint64_t>(w, 4));
    dyn.unchecked_from_ascii(std::span<const char>(serial, 36));
    const unsigned __int128 oracle = oracle_dec_to_u128(serial, 36);
    const unsigned __int128 got =
        ((unsigned __int128)dyn.nth_word(1) << 64) | dyn.nth_word(0);
    char o[48]{};
    oracle_u128_to_dec(oracle, o);
    std::printf("  serial parsed = %s\n", o);
    check("uintdyn unchecked_from_ascii : 36-digit serial -> exact 128-bit "
          "value ( u128 oracle ; words 2 and 3 stay zero )",
          got == oracle && dyn.nth_word(2) == 0 && dyn.nth_word(3) == 0);
  }
  {
    // big multiply of two log counters ( the span-backed muleq face ) --
    // lhs lives in its OWN buffer ( the restrict contract : *this must not
    // overlap the operands )
    uint64_t aw[2]{12345678901234567890ull, 0}, bw[1]{98765432109876ull};
    uint64_t lw[2]{12345678901234567890ull, 0};
    uint_dyn_t<version_t{}, false> a(std::span<uint64_t>(aw, 2));
    const uint_dyn_t<version_t{}, true> lhs(std::span<const uint64_t>(lw, 2));
    const uint_dyn_t<version_t{}, true> b(std::span<const uint64_t>(bw, 1));
    a.operator_muleq(lhs, b);
    const unsigned __int128 oracle =
        (unsigned __int128)12345678901234567890ull * 98765432109876ull;
    const unsigned __int128 got = ((unsigned __int128)aw[1] << 64) | aw[0];
    char o[48]{};
    oracle_u128_to_dec(oracle, o);
    std::printf("  log*rate = %s\n", o);
    check("uintdyn operator_muleq : 12345678901234567890 * 98765432109876 "
          "== u128 oracle product ( 91-bit result in the 2-word span )",
          got == oracle);
  }
  {
    // division with a quotient buffer TOO SMALL : the cut_off flag
    // X = 2^100 , d = 3 -> quotient needs 99 bits , buffer is 64 bits
    uint64_t qw[1]{}, mw[2]{}, dw[2]{3ull, 0ull};
    mw[1] = 1ull << 36; // 2^100
    uint_dyn_t<version_t{}, false> q(std::span<uint64_t>(qw, 1));
    uint_dyn_t<version_t{}, false> m(std::span<uint64_t>(mw, 2));
    uint_dyn_t<version_t{}, false> d(std::span<uint64_t>(dw, 2));
    const auto pr =
        uint_dyn_t<version_t{}, false>::operator_modulo_and_devide(q, m, d);
    // H11 : 2^100 = 1 mod 3 ; (2^100-1)/3 mod 2^64 = 0x5555555555555555
    const bool ok = pr.first && pr.second && qw[0] == 6148914691236517205ull &&
                    mw[0] == 1ull && mw[1] == 0ull;
    std::printf("  cut_off=true : q_low = 0x%016llx ( 0x5555..5555 ) , rem = "
                "%llu\n",
                (ull)qw[0], (ull)mw[0]);
    check("operator_modulo_and_devide cut_off : 2^100/3 reports cut_off , "
          "q low 64 bits == 0x5555555555555555 , full remainder == 1 ( H11 )",
          ok);
  }
  {
    // the wire export : big-endian bytes of the counter ( H7 ) -- the
    // uintN_t bitcasts and the uintdyn byte/bit swaps
    const auto be = C128.big_endian_bitcast();
    unsigned char native[16], reverse[16];
    std::memcpy(native, &C128, 16);
    for (int i = 0; i < 16; ++i) {
      reverse[i] = native[15 - i];
    }
    check("big_endian_bitcast(C128) == full byte reversal of the native "
          "layout ( wire format )",
          std::memcmp(be.data(), reverse, 16) == 0);
    // the two uintN_t swap faces , against the paper mirrors ( H7 ) :
    // byteswap = words swapped + each word byte-reversed ;
    // bitswap = words swapped + each word bit-reversed
    const u128 bs = C128.byteswap();
    const u128 bsw = C128.bitswap();
    check("uintN_t::byteswap(C128) words == { bytereverse64(1) , "
          "bytereverse64(L) } = { 72_057_594_037_927_936 , "
          "33_348_214_166_204_160 }",
          bs.nth_word(0) == oracle_byterev64(LST_HI) &&
              bs.nth_word(1) == oracle_byterev64(LST_LO));
    check("uintN_t::bitswap(C128) words == { reverse64(1) , reverse64(L) } "
          "= { 2^63 , 31_066_017_415_492_608 } ( the full 128-bit mirror )",
          bsw.nth_word(0) == oracle_bitrev64(LST_HI) &&
              bsw.nth_word(1) == oracle_bitrev64(LST_LO));
    // uintdyn : to_byteswap / to_bitswap on the span { 1 , 2 }
    uint64_t w[2]{1ull, 2ull};
    uint_dyn_t<version_t{}, false> dyn(std::span<uint64_t>(w, 2));
    dyn.to_byteswap();
    check("uintdyn to_byteswap : {1 , 2} -> { 2^57 , 2^56 } ( byte-reversed "
          "words , span reversed )",
          w[0] == 144115188075855872ull && w[1] == 72057594037927936ull);
    uint64_t w2[2]{1ull, 2ull};
    uint_dyn_t<version_t{}, false> dyn2(std::span<uint64_t>(w2, 2));
    dyn2.to_bitswap();
    // full bit mirror of the 128-bit value {1 , 2} :
    // low word reverse64(2) = 2^62 , high word reverse64(1) = 2^63
    check("uintdyn to_bitswap : {1 , 2} -> { 2^62 , 2^63 } ( the full "
          "bit-mirror of the span )",
          w2[0] == 4611686018427387904ull && w2[1] == 9223372036854775808ull);
  }

  // == 7. maths.hpp : guide clamps and the periodic-error table =========
  std::printf("\n== 7. guide corrections + periodic error ( maths.hpp ) "
              "==\n");
  {
    // corrections measured in microsteps as exact rationals a/b
    const auto guide = big_float_t<>::float_from_i(int64_t(29)) /
                       big_float_t<>::float_from_i(int64_t(4)); // +7.25
    const auto cap = big_float_t<>::float_from_i(int64_t(25)) /
                     big_float_t<>::float_from_i(int64_t(4)); // 6.25
    const auto clamped = cap < guide ? cap : guide;
    const auto f = clamped.to_float<double>();
    check("guide +29/4 = +7.25 microsteps clamps to the +25/4 = 6.25 cap "
          "( exact bits )",
          f && oracle_bits_eq(*f, 6.25));
    const auto neg = big_float_t<>::float_from_i(int64_t(-13)) /
                     big_float_t<>::float_from_i(int64_t(4)); // -3.25
    const auto negc = neg < -cap ? -cap : neg;
    const auto f2 = negc.to_float<double>();
    check("guide -13/4 = -3.25 stays inside the +/-6.25 band ( no clamp )",
          f2 && oracle_bits_eq(*f2, -3.25));
  }
  {
    // truncation toward zero to whole microsteps
    const auto v = big_float_t<>::float_from_i(int64_t(25)) /
                   big_float_t<>::float_from_i(int64_t(4)); // 6.25
    const auto ifr = v.to_integral_and_fraction();
    const bool ok_pos = ifr && ifr->first == 6 &&
                        ifr->second.to_float<double>() &&
                        oracle_bits_eq(*ifr->second.to_float<double>(), 0.25);
    const auto n = big_float_t<>::float_from_i(int64_t(-13)) /
                   big_float_t<>::float_from_i(int64_t(4)); // -3.25
    const auto ifn = n.to_integral_and_fraction();
    const bool ok_neg = ifn && ifn->first == -3 &&
                        ifn->second.to_float<double>() &&
                        oracle_bits_eq(*ifn->second.to_float<double>(), -0.25);
    check("to_integral_and_fraction truncates toward zero : 6.25 -> {6 , "
          "+0.25} , -3.25 -> {-3 , -0.25}",
          ok_pos && ok_neg);
  }
  {
    // the deadband : |c| <= 1/4 microstep -> the applied correction is 0
    const auto c = big_float_t<>::float_from_i(int64_t(-1)) /
                   big_float_t<>::float_from_i(int64_t(4)); // -0.25
    const auto deadband = big_float_t<>::float_from_i(int64_t(1)) /
                          big_float_t<>::float_from_i(int64_t(4)); // 0.25
    const auto mag = -c;                                           // +0.25
    const bool inside = !(deadband < mag);
    const big_float_t zero{};
    const big_float_t applied = inside ? zero : c;
    check("deadband : -1/4 has magnitude == the 1/4 deadband -> the APPLIED"
          " correction is exactly 0",
          inside && applied == zero &&
              (applied <=> zero) == std::strong_ordering::equal);
  }
  {
    // the periodic-error table : 8 pinned points
    std::printf("  PE table ( x s : y uas ) :");
    for (int i = 0; i < 8; ++i) {
      std::printf(" %lld@%d", PE_TABLE[i], 75 * i);
    }
    std::printf("\n");
    bool ok = true;
    for (int i = 0; i < 8; ++i) {
      ok = ok && PE_TABLE[i] == ll(pe_y[i]);
    }
    check("the PE table self-pin : 8 hand points match the oracle copy", ok);
  }
  {
    // linear interpolation at x = 260 s ( inside [225 , 300] )
    // exact rationals : y = -800_000 + 1_350_000 * 35/75 = -170_000 uas
    const auto y0 = big_float_t<>::float_from_i(int64_t(-800000));
    const auto dy = big_float_t<>::float_from_i(int64_t(1350000));
    const auto dx = big_float_t<>::float_from_i(int64_t(75));
    const auto x0 = big_float_t<>::float_from_i(int64_t(225));
    const auto xq = big_float_t<>::float_from_i(int64_t(260));
    const auto term = (dy * (xq - x0)) / dx; // 630_000 exactly
    const auto y = y0 + term;
    const auto fy = y.to_float<double>();
    const double oracle = oracle_pe(260.0);
    const auto ft = term.to_float<double>();
    check("PE interpolation at x=260 : the exact term 1_350_000*35/75 == "
          "630_000",
          ft && oracle_bits_eq(*ft, 630000.0));
    check("PE(260) == -170_000 uas == -0.17 arcsec , exact == the double "
          "oracle",
          fy && oracle_bits_eq(*fy, -170000.0) &&
              oracle_bits_eq(oracle, -170000.0));
  }
  {
    // a knot hit : no interpolation error at x = 150
    const auto y = big_float_t<>::float_from_i(int64_t(PE_TABLE[2]));
    const auto fy = y.to_float<double>();
    check("PE knot hit at x=150 : exactly -1_450_000 uas",
          fy && oracle_bits_eq(*fy, -1450000.0));
  }
  {
    // the seconds<->minutes split via the exclusive math helper
    const auto dm = big_float_t<>::divide_modulo(12345, 60);
    const auto sdm = big_float_t<>::signed_divide_modulo(-12345, 60);
    check("divide_modulo : 12345 = 60*205 + 45",
          dm.first == 205ull && dm.second == 45ull);
    check("signed_divide_modulo : -12345/60 -> -205 rem -45 ( truncated "
          "toward zero )",
          sdm.first == -205 && sdm.second == -45);
  }
  {
    // runtime transcendentals : the PE model amplitude + housekeeping
    const double s = mjz_sin(PI_num_ / 2);
    const double s05 = mjz_sin(0.5);
    const double sq = mjz_sqrt(2.0);
    const double lg = log_base_e(10.0);
    check("runtime mjz_sin(pi/2) == 1.0 exactly and runtime mjz_sin(0.5) == "
          "std::sin(0.5) ( the delegated runtime path )",
          oracle_bits_eq(s, 1.0) && oracle_bits_eq(s05, std::sin(0.5)));
    check("runtime mjz_sqrt(2) == std::sqrt(2) and log_base_e(10) == "
          "std::log(10)",
          oracle_bits_eq(sq, std::sqrt(2.0)) &&
              oracle_bits_eq(lg, std::log(10.0)));
  }
  {
    // the float round trip face
    const auto bf = big_float_t<>::float_from(0.1);
    const auto back = bf ? bf->to_float<double>() : std::nullopt;
    check("big_float round trip : float_from(0.1)->to_float == the same "
          "double bits",
          back && oracle_bits_eq(*back, 0.1));
  }

  std::printf("\nRESULT: observatory %llu/%llu checks passed, %llu failed\n",
              (ull)(g_checks - g_failed), (ull)g_checks, (ull)g_failed);
  return int(g_failed);
}

// ------------------------------------------------------------------------
// compile-time pins ( the constexpr paths actually fire ) :
// ------------------------------------------------------------------------
// C128 decimal string at compile time ( the 128-bit fixed-width to_ascii )
static_assert(
    [] {
      char b[48]{};
      u128 c{LST_LO, LST_HI};
      const auto n = c.to_ascii(b, sizeof(b));
      return n == 20 && oracle_chars_eq(b, "18460049448709551616", 20);
    }(),
    "H1 : C128 -> \"18460049448709551616\" at compile time");
// 128-bit division at compile time
static_assert(
    [] {
      u128 c{LST_LO, LST_HI}, d{DRIVE_PRIME};
      u128 q = c / d;
      return q.nth_word(1) == 0 && q.nth_word(0) == 14232883152436045ull &&
             (c % d).nth_word(0) == 1251ull;
    }(),
    "C128/1297 == 14_232_883_152_436_045 rem 1251 at compile time");
// the bit pins ( H2 )
static_assert(
    [] {
      u128 c{LST_LO, LST_HI};
      return c.bit_width() == 65 && c.popcount() == 25 &&
             c.countr_zero() == 9 && c.countl_zero() == 63 &&
             c.floor_log2().value_or(0) == 64 &&
             c.ceil_log2().value_or(0) == 65;
    }(),
    "H2 : the bit/log pins of C128");
// split at compile time
static_assert(
    [] {
      u128 c{LST_LO, LST_HI};
      auto [lo, hi] = c.split();
      return lo.nth_word(0) == LST_LO && hi.nth_word(0) == 1ull;
    }(),
    "split() == { 13_305_375_000_000_000 , 1 }");
// the ceiling-division face
static_assert(operator_devide_up(u128{1999975ull}, u128{DRIVE_PRIME}) ==
                  u128{1543ull},
              "ceil(1_999_975/1297) == 1543");
static_assert((u128{1999975ull} / u128{DRIVE_PRIME}) == u128{1542ull},
              "floor(1_999_975/1297) == 1542");
// pow<2>
static_assert(u128{DRIVE_PRIME}.pow<2>().nth_word(0) == 1682209ull,
              "1297^2 == 1_682_209");
// the swap faces at compile time ( H7 )
static_assert(
    [] {
      u128 c{LST_LO, LST_HI};
      const u128 bs = c.byteswap();
      u128 bsw = c.bitswap();
      // paper mirrors : byteswap = { bytereverse64(hi) , bytereverse64(lo) }
      return bs.nth_word(0) == 72057594037927936ull &&
             bs.nth_word(1) == 33348214166204160ull &&
             bsw.nth_word(0) == 9223372036854775808ull &&
             bsw.nth_word(1) == 31066017415492608ull;
    }(),
    "H7 : byteswap/bitswap of C128 at compile time");
// the DMS pack at compile time
static_assert(u128{(18ull * 3600 + 36ull * 60 + 56ull) * 1000000ull} ==
                  u128{67016000000ull},
              "Vega RA 18:36:56 packs to 67_016_000_000 uas");
// the signed conversion face at compile time
static_assert(
    [] {
      char b[32]{};
      const auto n = int_to_dec(b, sizeof(b), -60178);
      return n == 6 && oracle_chars_eq(b, "-60178", 6);
    }(),
    "int_to_dec(-60178) == \"-60178\"");
static_assert(
    [] {
      char b[32]{};
      const auto n = int_to_dec(b, sizeof(b), INT64_MIN);
      return n == 20 && oracle_chars_eq(b, "-9223372036854775808", 20);
    }(),
    "int_to_dec(INT64_MIN) == \"-9223372036854775808\"");
// the unchecked conversion face at compile time
static_assert(
    [] {
      char b[32]{};
      const auto n = int_to_dec_unchecked<32>(b, -60178);
      return n == 6 && oracle_chars_eq(b, "-60178", 6);
    }(),
    "int_to_dec_unchecked<32>(-60178) == \"-60178\"");
// the uintdyn to_ascii scratch contract at compile time ( the compare goes
// through oracle_bytes_eq -- see the note at oracle_chars_eq )
static_assert(
    [] {
      uint64_t wb[2]{LST_LO, LST_HI}, buf[40]{};
      uint_dyn_t<version_t{}, false> dyn(std::span<uint64_t>(wb, 2));
      dyn.shrink_to_bit_width();
      const uintlen_t need = dyn.stack_shrinked_ceil_size_for_ascii();
      const uintlen_t n = dyn.to_ascii(std::span<uint64_t>(buf, need));
      return need == 24 && n == 20 &&
             oracle_bytes_eq(buf, "18460049448709551616", 20);
    }(),
    "uintdyn to_ascii of C128 at compile time ( 24-word scratch )");
// the big_float exact rational face at compile time
static_assert(
    [] {
      const auto q = big_float_t<>::float_from_i(int64_t(29)) /
                     big_float_t<>::float_from_i(int64_t(4));
      const auto f = q.to_float<double>();
      return f && std::bit_cast<uint64_t>(*f) == std::bit_cast<uint64_t>(7.25);
    }(),
    "big_float 29/4 -> 7.25 exactly at compile time");
// the cut_off division at compile time
static_assert(
    [] {
      uint64_t qw[1]{}, mw[2]{}, dw[2]{3ull, 0ull};
      mw[1] = 1ull << 36; // 2^100
      uint_dyn_t<version_t{}, false> q(std::span<uint64_t>(qw, 1));
      uint_dyn_t<version_t{}, false> m(std::span<uint64_t>(mw, 2));
      uint_dyn_t<version_t{}, false> d(std::span<uint64_t>(dw, 2));
      const auto pr =
          uint_dyn_t<version_t{}, false>::operator_modulo_and_devide(q, m, d);
      return pr.first && pr.second && qw[0] == 6148914691236517205ull &&
             mw[0] == 1ull && mw[1] == 0ull;
    }(),
    "H11 : the cut_off division 2^100/3 at compile time");
// rotr at compile time ( H6 ) -- the include-wrap covers the same g++
// warning site as above
static_assert(
    [] {
      u128 c{LST_LO, LST_HI};
      const u128 r = c.rotr(1);
      return r.nth_word(0) == 9230024724354775808ull && r.nth_word(1) == 0;
    }(),
    "rotr(C128,1) == 2^63 + L/2");
// THE BUG PIN ( H13 ) : the constexpr series of mjz_sin computes
// x*sin(x) , not sin(x) -- the runtime path delegates to std::sin and so
// the two evaluation contexts DISAGREE . paper series :
// 0.25 - 0.0625/6 + 0.015625/120 - 0.00390625/5040 + 0.0009765625/362880
//   = 0.2397127697...  = 0.5 * sin(0.5)  ( != sin(0.5) = 0.479425... )
static_assert(0.2397127 < mjz_sin(0.5) && mjz_sin(0.5) < 0.2397128,
              "BUG PIN : constexpr mjz_sin(0.5) == 0.5*sin(0.5) ( the "
              "series is off by a factor of x )");
// ... and mjz_cos computes 1 + x*(cos(x)-1) : paper series gives
// 1 - 0.0625 + 0.001302083 - 0.000010850694 + 0.0000000484 = 0.93879128
static_assert(0.9387912 < mjz_cos(0.5) && mjz_cos(0.5) < 0.9387913,
              "BUG PIN : constexpr mjz_cos(0.5) == 1 + 0.5*(cos(0.5)-1)");

} // namespace observatory_demo

using observatory_demo::run_observatory;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_usage_observatory(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_observatory();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_USAGE_OBSERVATORY_FILE_
