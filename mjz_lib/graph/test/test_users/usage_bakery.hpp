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
// usage_bakery.hpp -- "bakery": a small bakery's label + order-tag printer over
// mjz_lib/byte_str (basic_str_t + the formatting engine). first-time user;
// every expected answer was hand-derived on paper BEFORE the library ran (each
// check carries its derivation in a comment; the few the first draft session
// had to re-derive after its first run say so explicitly -- this continuation
// session re-derived ALL of them from the sources on paper first, and all 57
// held on this session's first run).
//
// DOMAIN STORY. 8 products (4-char codes, names, prices in cents, allergen
// codes); a day of 8 orders; a till roll to print. the library work: product
// labels built from parts (format), prices in cents formatted with BOTH
// spellings of the formatting library ("..."_fmt compile-checked literal AND
// vformat with a runtime view), short in-place strings for the 4-char product
// codes (implace_str_t -- no allocation), hash_bytes to dedup the recurring
// order tags, views/iterator to slice the day's order string, the lazy string
// face (lazy_generator_str_t) for a streamed menu, and print.hpp's output
// iterators (FILE*, std::ostream) for the till roll.
//
// PRE-Include knobs: NONE are set -- the internal defaults are exactly what
// this TU needs (MJZ_WITH_iostream defaults true on g++/clang, MJZ_TEST_MODE_
// defaults 0 without _DEBUG, MJZ_LOG_NEW_ALLOCATIONS_ defaults false,
// MJZ_aggregate_tuple_workaround defaults false -- all_macors.hpp:87-172).
// one consequence CANNOT be pinned in a runnable demo (it must not compile):
// on g++/clang MJZ_VERBOSE_FORMAT_ERROR defaults TRUE (all_macors.hpp:806-808
// -- the "false" default at :381-383 is inside the `#if 1 < _MSC_VER` branch),
// so a bad "..._fmt" string is a COMPILE error. this session verified that
// with two standalone probe TUs (see reports/bakery.md): format("{:02}"_fmt,
// view) fails with static_assert "error masaage-> " + the exact check_specs
// message, and a NAMED field in a "..._fmt" string also fails to compile
// (that one with an ugly constexpr cascade, not the friendly message).
//
// HAND-DERIVATION SUMMARY (paper; all pinned in the checks):
//  * ABI (string_abi.hpp math): sso_cap = 30, sizeof(basic_str_t) = 32, 1
//    control byte, 8-byte length, capacity == 256-bytes-and-under allocations
//    get NO refcount (unsharable); > 256 bytes get one (COW) --
//    cow_threashold_v = MJZ_cow_threashold_CACHE_LINE_N_(4) * cache_line(64).
//  * "Croissant"[0..9): find("ss")=4, find_first_of("ai")=3, rfind('s')=5,
//    [4,8)="ssan", [3,9)="issant".
//  * prices in cents: "{}"->dollars, "{:02}"->cents (5 -> "05", 42 -> "042").
//  * label line CRO1 = "CRO1" + " " + 9sp + "Croissant" + " " + "$3.50" + " "
//    + 3sp + "GL,DA" (widths 18/5/8, right-aligned).
//  * day's orders (302 chars): ORD01@0 ORD02@43 ORD03@79 ORD04@122 ORD05@158
//    ORD06@201 ORD07@235 ORD08@280; 19 'x' quantity markers; 15 '|'.
//  * order sums (cents): ORD01=2220 ORD02=1660 ORD03=1860 ORD04=1190
//    ORD05=3240 ORD06=2640 ORD07=1885 ORD08=590; day total 15285 ($152.85);
//    item counts 7 3 4 4 9 6 5 1.
//  * menu lines (lazy face): lens 27 23 29 23 34 37 31 25 (total 229; my
//    first paper count said 27+23+29+24+36+38+32+25=234 -- re-derived after the
//    run: 'Rye Loaf' is 8 chars, 'Cinnamon Roll' 13, 'GL,DA,EG' 8,
//    'Brownie' 7, 'Cheesecake Slice' 16).
//  * number faces: {:#x}255="0xff" {:x}255="ff" {:#b}5="0b101" {:#o}8="010"
//    {:+}-5="-5" {:+}5="+5" {: }5=" 5" {:c}65="A" {:^7}"abc"="  abc  "
//    {:*^9}"CRO1"="**CRO1***" (the extra fill goes right)
//    {:.2}"Croissant"="Cr".
//  * float faces: "{:.2f}" 3.55 -> "3.55" (== printf), "{:.0f}" 3.5 -> "4"
//    (round-half-even, == printf), but "{:.2f}" 3.5 -> "3.5" (lib strips the
//    trailing zero; printf gives "3.50") -- pinned as the lib's actual
//    behavior, divergence reported in reports/bakery.md.
//  * INDEPENDENT ORACLE everywhere: snprintf/std::string equivalents produce
//    the same bytes and are compared against the library's output.

#ifndef MJZ_USERS_USAGE_BAKERY_FILE_
#define MJZ_USERS_USAGE_BAKERY_FILE_

// ONLY the string family, by true relative path (no graph/, no full lib).
// note: this include alone used NOT to compile -- byte_str/base.hpp was missing
// #include "../../../optional_ref.hpp" (no_type_ns); a one-line minimal fix was
// applied to byte_str/base.hpp (see reports/bakery.md, "lib fixes").
#include "../../../byte_str/alllib.hpp"

namespace bakery_demo {
// the namespace layout a first-timer must discover (mirrors the author's own
// tests/main.hpp): bstr_ns holds litteral_ns; bstr_ns::format_ns holds
// fmt_litteral_ns and print_ns -- all nested, none of them top-level.
using namespace mjz;
using namespace bstr_ns;
using namespace litteral_ns;
using namespace format_ns;
using namespace fmt_litteral_ns;
using namespace print_ns;
using ull = unsigned long long;

MJZ_FCONSTANT(version_t) version_v{};
using str_t = basic_str_t<version_v>;
using view_t = basic_string_view_t<version_v>;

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

// oracle-facing helper: any lib string face -> std::string_view (bytes).
inline std::string_view bytes_of(const char *p, uintlen_t n) noexcept {
  return {p, size_t(n)};
}
inline std::string_view bytes_of(const str_t &s) noexcept {
  return {s.data(), size_t(s.length())};
}
inline std::string_view bytes_of(view_t v) noexcept {
  return {v.data(), size_t(v.length())};
}

// --------------------- the bakery data (hand) ---------------------------
struct product_t {
  const char *code; // 4 chars
  const char *name;
  int cents;          // unit price in cents
  const char *allerg; // comma list of allergen codes
};
inline constexpr std::array<product_t, 8> menu{{
    {"CRO1", "Croissant", 350, "GL,DA"},
    {"BAG1", "Baguette", 280, "GL"},
    {"SDL1", "Sourdough Loaf", 625, "GL"},
    {"RYE1", "Rye Loaf", 590, "GL"},
    {"CIN2", "Cinnamon Roll", 420, "GL,DA,EG"},
    {"CHK3", "Cheesecake Slice", 480, "GL,DA,EG"},
    {"BRW7", "Brownie", 395, "GL,DA,EG,NU"},
    {"MAC9", "Macaron", 310, "NU,EG"},
}};
// one order = tag + item list (index into menu, quantity). sums on paper:
inline constexpr std::array<std::pair<const char *, int>, 8> order_sums{{
    {"ORD01", 2220}, // CRO1 x2 + BAG1 x1 + MAC9 x4   = 700+280+1240
    {"ORD02", 1660}, // CHK3 x1 + RYE1 x2            = 480+1180
    {"ORD03", 1860}, // SDL1 x1 + CIN2 x2 + BRW7 x1  = 625+840+395
    {"ORD04", 1190}, // BAG1 x3 + CRO1 x1            = 840+350
    {"ORD05", 3240}, // MAC9 x6 + RYE1 x1 + BRW7 x2  = 1860+590+790
    {"ORD06", 2640}, // CIN2 x4 + CHK3 x2            = 1680+960
    {"ORD07", 1885}, // CRO1 x2 + SDL1 x1 + BAG1 x2  = 700+625+560
    {"ORD08", 590},  // RYE1 x1
}};
inline constexpr std::array<int, 8> order_items{{7, 3, 4, 4, 9, 6, 5, 1}};
inline constexpr int day_total_cents =
    15285; // 2220+1660+1860+1190+3240+2640+1885+590

// the day's order string (302 bytes on paper; tags at
// 0,43,79,122,158,201,235,280)
inline const char *orders_text = "ORD01:pickup | CRO1 x2, BAG1 x1, MAC9 x4 | "
                                 "ORD02:delivery | CHK3 x1, RYE1 x2 | "
                                 "ORD03:pickup | SDL1 x1, CIN2 x2, BRW7 x1 | "
                                 "ORD04:delivery | BAG1 x3, CRO1 x1 | "
                                 "ORD05:pickup | MAC9 x6, RYE1 x1, BRW7 x2 | "
                                 "ORD06:pickup | CIN2 x4, CHK3 x2 | "
                                 "ORD07:delivery | CRO1 x2, SDL1 x1, BAG1 x2 | "
                                 "ORD08:pickup | RYE1 x1";

// the recurring order tags of the day: 8 print jobs, 5 unique tags
inline constexpr std::array<const char *, 8> day_tags{{
    "ORD01:pickup",
    "ORD02:delivery",
    "ORD01:pickup",
    "ORD03:pickup",
    "ORD02:delivery",
    "ORD05:delivery",
    "ORD01:pickup",
    "ORD08:pickup",
}};

// the menu as served by the lazy generator -- hand-pinned literals
// (line lengths re-derived on paper after the run: 27 23 29 23 34 37 31 25
//  -> 229 total)
inline constexpr std::array<std::string_view, 8> lazy_menu_lines{
    {"CRO1 Croissant $3.50 GL,DA\n",           // 27
     "BAG1 Baguette $2.80 GL\n",               // 23
     "SDL1 Sourdough Loaf $6.25 GL\n",         // 29
     "RYE1 Rye Loaf $5.90 GL\n",               // 23
     "CIN2 Cinnamon Roll $4.20 GL,DA,EG\n",    // 34
     "CHK3 Cheesecake Slice $4.80 GL,DA,EG\n", // 37
     "BRW7 Brownie $3.95 GL,DA,EG,NU\n",       // 31
     "MAC9 Macaron $3.10 NU,EG\n"}};           // 25

inline int run_bakery() noexcept {
  std::printf("== bakery: string-family usage demo (byte_str + formatting) "
              "==\n\n");

  // ================= section 1: product labels (str + views + literals) ===
  std::printf("== 1. labels: basic_str_t, views, the literal faces ==\n");
  {
    // paper: min_sso_sicap = 4*8-2 = 30; cap byte = uint8_t; buffer_size =
    // 8*ceil((30+1+1)/8)-1 = 31; sso_cap = 31-1 = 30; raw_data_t = 32 bytes;
    // has_alloc=false so no allocator word -> sizeof(basic_str_t) == 32.
    check("ABI on paper: sso_cap == 30, sizeof(basic_str_t) == 32, "
          "max_size() == npos-1",
          str_t::sso_cap == 30 && sizeof(str_t) == 32 &&
              str_t::max_size() == str_t::npos - 1);
    // "Croissant" is 9 <= 30 -> copied into SSO (stable, bytes in-object).
    str_t name = "Croissant"_str;
    const char *obj_beg = reinterpret_cast<const char *>(&name);
    check("\"Croissant\"_str: len 9, bytes 'Croissant', is_stable() "
          "(SSO), data() inside the object (no heap)",
          name.length() == 9 &&
              bytes_of(name) == std::string_view("Croissant") &&
              name.is_stable() && obj_beg <= name.data() &&
              name.data() < obj_beg + sizeof(name));
    // the view face: len 9, rides the literal's nul, is a null-terminated c
    // string.
    view_t v = "Croissant";
    check("view of literal: len 9, has_null(), as_c_str()==data(), "
          "data()[9]=='\\0'",
          v.length() == 9 && v.has_null() && v.as_c_str() == v.data() &&
              v.data()[9] == '\0');
    // paper: [0,3)="Cro", [3,9)="issant", [4,8)="ssan".
    check("view slicing operator()(b,e): (0,3)=='Cro', (3,9)=='issant', "
          "(4,8)=='ssan'",
          bytes_of(v(0, 3)) == "Cro" && bytes_of(v(3, 9)) == "issant" &&
              bytes_of(v(4, 8)) == "ssan");
    // paper: find("ss")=4, find_first_of("ai")=3 (the 'i' at 3), rfind('s')=5.
    // NOTE: the VIEW's find takes a view_t (no str_t/const char* overload);
    // the STRING's find takes a str_t. neither accepts a bare const char*.
    check("view search: find(\"ss\")==4, find_first_of(\"ai\")==3, "
          "rfind('s')==5 (find takes view_t/str_t only -- NO const char* "
          "overload)",
          v.find(view_t{"ss"}) == 4 && v.find_first_of(view_t{"ai"}) == 3 &&
              v.rfind('s') == 5);
    check("view predicates: starts_with('Cro'), ends_with('nt'), "
          "contains('iss'), == with a second view of the same bytes",
          v.starts_with("Cro") && v.ends_with("nt") && v.contains("iss") &&
              v == view_t{"Croissant"});
  }
  {
    // price in cents with the FIRST spelling: the compile-checked literal.
    // paper: 350 -> 3 and 50; "{:02}" pads to width 2 with '0'.
    str_t a = format("{}.{:02}"_fmt, 3, 50);
    check("price spelling #1 (_fmt literal): format(\"{}.{:02}\", 3, 50) "
          "== \"3.50\"",
          bytes_of(a) == "3.50");
    // the SECOND spelling: a runtime basic_string_view_t + vformat. NOTE
    // (re-derived after the run): the cents may NOT be passed as a VIEW here
    // -- "{:02}" sets leading_zero, which check_specs() rejects for string
    // arguments (like std::format), so the run came back as the error text
    // "[Error]...type must be an integral, floating point or pointer". with
    // integer arguments the view-formatted call gives the same bytes.
    str_t b = vformat<version_v>(view_t{"{}.{:02}", 8}, 3, 50);
    check("price spelling #2 (runtime view + vformat): same bytes \"3.50\"; "
          "the two spellings agree byte-for-byte",
          bytes_of(b) == "3.50" && bytes_of(b) == bytes_of(a));
    // and the error face that produced that discovery, pinned:
    str_t verr = vformat<version_v>(view_t{"{}.{:02}", 8}, view_t{"3", 1},
                                    view_t{"50", 2});
    check("PINNED: '{:02}' on a VIEW argument is a checked error -- vformat "
          "returns the message text as the content (starts with \"[Error]\")",
          bytes_of(verr).substr(0, 7) == "[Error]");
    // independent oracle: snprintf.
    char orc[32]{};
    std::snprintf(orc, sizeof(orc), "%d.%02d", 3, 50);
    check("independent oracle: snprintf(\"%d.%02d\", 3, 50) == the library "
          "bytes",
          std::string_view(orc) == bytes_of(a));
    // zero padding beyond one digit, and the no-pad case.
    check("'{:02}' zero-pads 5 -> \"05\"; '{:03}' 42 -> \"042\"; '{:4}' 42 -> "
          "\"  42\" (space fill, right align)",
          bytes_of(format("{:02}"_fmt, 5)) == "05" &&
              bytes_of(format("{:03}"_fmt, 42)) == "042" &&
              bytes_of(format("{:4}"_fmt, 42)) == "  42");
  }
  {
    // the CRO1 label line, hand-derived exactly:
    // "CRO1" + " " + 9 spaces + "Croissant" + " " + "$3.50" + " " + 3 spaces
    // + "GL,DA"  (widths 18 / 5 / 8, right aligned)
    str_t line = format("{} {:>18} {:>5} {:>8}"_fmt, "CRO1", "Croissant",
                        "$3.50", "GL,DA");
    check("CRO1 label line == hand-derived exact string",
          bytes_of(line) ==
              std::string_view("CRO1          Croissant $3.50    GL,DA"));
    // oracle over all 8 products.
    bool all_ok = true;
    for (const product_t &p : menu) {
      char price[16]{};
      std::snprintf(price, sizeof(price), "$%d.%02d", p.cents / 100,
                    p.cents % 100);
      char want[256]{};
      std::snprintf(want, sizeof(want), "%s %18s %5s %8s", p.code, p.name,
                    price, p.allerg);
      str_t got = format("{} {:>18} {:>5} {:>8}"_fmt, p.code, p.name,
                         view_t{price, std::strlen(price)}, p.allerg);
      all_ok = all_ok && bytes_of(got) == std::string_view(want);
    }
    check("all 8 product labels == snprintf oracle (%s %18s %5s %8s)", all_ok);
  }

  // ============ section 2: order codes in place (implace_string) ===========
  std::printf("\n== 2. order codes: implace_str_t, no allocation ==\n");
  {
    implace_str_t<version_v> code{"CRO1"_str};
    const char *obj_beg = reinterpret_cast<const char *>(&code);
    check("implace_str_t{\"CRO1\"}: len 4, bytes 'CRO1', !is_error(), data "
          "inside the object (SSO)",
          code.length() == 4 &&
              bytes_of(code.data(), code.length()) == "CRO1" &&
              !code.is_error() && obj_beg <= code.data() &&
              code.data() < obj_beg + sizeof(code));
    // a 43-char banner does NOT fit SSO(30) -> it must live on the embedded
    // stack buffer of an implace_str_t<version_v, 64>: still inside the object.
    // (43 re-derived after the run: 11 + " allergen notice for order " + 5.)
    implace_str_t<version_v, 64> tiny{};
    format_to(tiny, "{}"_fmt, "GL,DA,EG,NU allergen notice for order ORD01");
    const char *t_beg = reinterpret_cast<const char *>(&tiny);
    check("implace_str_t<version_v,64>: 43-char banner (> sso 30) formats "
          "into the EMBEDDED stack buffer: len 43, capacity in [43,64], "
          "data() inside the object (no heap)",
          tiny.length() == 43 &&
              bytes_of(tiny.data(), tiny.length()) ==
                  std::string_view("GL,DA,EG,NU allergen notice for order "
                                   "ORD01") &&
              tiny.capacity() >= 43 && tiny.capacity() <= 64 &&
              t_beg <= tiny.data() && tiny.data() < t_beg + sizeof(tiny));
    // default stack_cap is 256-4*sizeof(uintlen_t) = 224: an 87-char order
    // note fits the stack budget. (87 re-derived after the run: 19+14+13+11
    // +30.)
    implace_str_t<version_v> note{};
    format_to(note, "{}"_fmt,
              "ORD01 pickup note: 2x Croissant, 1x Baguette, 4x Macaron -- "
              "handle with care, extra bag");
    const char *n_beg = reinterpret_cast<const char *>(&note);
    check("default implace_str_t (stack budget 224): 87-char note formats "
          "in place: len 87, capacity <= 224, data() inside the object",
          note.length() == 87 && note.capacity() <= 224 &&
              n_beg <= note.data() && note.data() < n_beg + sizeof(note));
    // the implace substring face: operator()(b,e). BUG PINNED (found by this
    // demo): make_implace_substring (implace_string.hpp:257-267) copies the
    // substring into m_str() and then calls ret.init_stack(str) (line 264),
    // which zeroes the buffer's first byte (my_stack_buffer, :105) and
    // re-constructs the string as an EMPTY view of the stack buffer --
    // the copied bytes are wiped, so the slice always comes back EMPTY. the
    // underlying basic_str_t::operator()(b,e) slice works fine.
    implace_str_t<version_v> roster{"CRO1,BAG1,SDL1"_str};
    implace_str_t<version_v> code2 = roster(5, 9); // would be "BAG1"
    str_t code3 = roster.get()(5, 9);
    check("BUG PINNED (implace_string.hpp:257-267, wipe at :264): roster(5,9) "
          "returns an EMPTY implace string (init_stack wipes the copied "
          "substring), while basic_str_t::operator()(5,9) == \"BAG1\" works",
          code2.length() == 0 && !code2.is_error() &&
              bytes_of(code3) == "BAG1");
  }

  // ============ section 3: order-tag dedup (hash_bytes) ====================
  std::printf("\n== 3. order tags: hash_bytes dedup ==\n");
  {
    hash_bytes_t<version_v> h1{"ORD01:pickup"};
    hash_bytes_t<version_v> h2{"ORD01:pickup"};
    hash_bytes_t<version_v> h3{"ORD02:pickup"};
    check("hash_bytes_t: equal bytes -> equal hash; different tag -> "
          "different hash (murmur64 of the bytes only)",
          h1 == h2 && !(h1 == h3));
    // the hash of a str_t (SSO/heap bytes) equals the literal's hash: bytes
    // are all that matters.
    str_t t = "ORD01:pickup"_str;
    check("str_t::hash() == hash_bytes_t of the same bytes (hash follows the "
          "bytes, not the storage)",
          t.hash() == h1);
    // manual dedup by hash (then byte equality to be collision-honest):
    // 8 print jobs, 5 unique tags.
    std::vector<str_t> uniques;
    for (const char *tag : day_tags) {
      str_t s{unsafe_ns::unsafe_v,
              dynamic_string_view_t<version_v>{tag, std::strlen(tag)}};
      bool seen = false;
      for (const str_t &u : uniques) {
        if (u.hash() == s.hash() && u == s) {
          seen = true;
          break;
        }
      }
      if (!seen)
        uniques.push_back(s);
    }
    check("hash-based dedup of the day's 8 order tags -> 5 unique "
          "(ORD01:pickup x3, ORD02:delivery x2 collapse)",
          uniques.size() == 5);
    // the library ships std::hash<basic_str_t> (string.hpp bottom) -- the
    // standard unordered_set works out of the box.
    std::unordered_set<str_t> set;
    for (const char *tag : day_tags) {
      set.insert(str_t{unsafe_ns::unsafe_v, dynamic_string_view_t<version_v>{
                                                tag, std::strlen(tag)}});
    }
    check("std::unordered_set<basic_str_t> (library-provided std::hash "
          "specialization) dedups to 5",
          set.size() == 5);
    // the concatenable hash: hash(a||b) == hash(a) + hash(b).
    check("concatable_hash: 'Cro'+'issant' == hash of 'Croissant' "
          "(concatenation algebra holds)",
          ("Cro"_view).concatable_hash() + ("issant"_view).concatable_hash() ==
              ("Croissant"_view).concatable_hash());
    // the hash64xN engine (typo'd claculate_hash64xN_of is the real name):
    // deterministic, and distinguishes inputs.
    std::span<const char> a6{"abcdef", 6};
    std::span<const char> b7{"abcdefg", 7};
    auto ha = claculate_hash64xN_of<version_v, 2>(a6, 7);
    auto ha2 = claculate_hash64xN_of<version_v, 2>(a6, 7);
    auto hb = claculate_hash64xN_of<version_v, 2>(b7, 7);
    check("claculate_hash64xN_of<,2>: deterministic (two calls equal) and "
          "distinguishes 'abcdef' from 'abcdefg'",
          ha == ha2 && !(ha == hb));
  }

  // ============ section 4: slicing the day (views + iterator) ==============
  std::printf("\n== 4. the day's orders: slicing with views/iterator ==\n");
  {
    str_t orders = format("{}"_fmt, orders_text);
    // paper: tag offsets 0,43,79,122,158,201,235,280; len 302.
    check("orders string: len 302; find(\"ORD03\")==79; "
          "rfind(\"ORD08\")==280 (find needs a str_t, not const char*)",
          orders.length() == 302 && orders.find("ORD03"_str) == 79 &&
              orders.rfind("ORD08"_str) == 280);
    view_t ov{orders.data(), orders.length()};
    check("view of the day: ov(79, 91) == \"ORD03:pickup\" (12 bytes) and "
          "str_t::operator()(79,91) gives the same bytes",
          bytes_of(ov(79, 91)) == "ORD03:pickup" &&
              bytes_of(orders(79, 91)) == "ORD03:pickup");
    check("starts_with(\"ORD01:pickup\") && ends_with(\"RYE1 x1\")",
          orders.starts_with("ORD01:pickup"_str) &&
              orders.ends_with("RYE1 x1"_str));
    // iterator walk: paper counts 19 'x' and 15 '|'.
    uintlen_t nx = 0, nb = 0, walked = 0;
    for (char c : orders) {
      ++walked;
      if (c == 'x')
        ++nx;
      if (c == '|')
        ++nb;
    }
    const auto cnt = std::ranges::count(orders, 'x');
    check("iterator walk: 302 chars, 19 'x' quantity markers, 15 '|'; "
          "std::ranges::count agrees (view is a borrowed range)",
          walked == 302 && nx == 19 && nb == 15 && cnt == 19);
    check("make_subview (str -> view slice): [122, 131) == \"ORD04:del\"",
          bytes_of(orders.make_subview(unsafe_ns::unsafe_v, 122, 9)) ==
              "ORD04:del");
    // to_integral on a sliced quantity: paper -- "MAC9 x4" puts 'x' at
    // find+5 and the digit at find+6, so [find+5, find+7) == "x4" and
    // (1,2) of that == "4".
    uintlen_t x4_at = orders.find("MAC9 x4"_str);
    view_t q = ov(x4_at + 5, x4_at + 7);
    std::optional<uint64_t> parsed = q(1, 2).to_integral<uint64_t>();
    check("to_integral on a view slice: 'MAC9 x4' quantity parses to 4",
          parsed && *parsed == 4);
  }

  // ============ section 5: the streamed menu (lazy face) ==================
  std::printf("\n== 5. streamed menu: lazy_generator_str_t ==\n");
  {
    const std::array<std::string_view, 8> &lines = lazy_menu_lines;
    // oracle: plain std::string concatenation of the 8 menu lines.
    std::string oracle;
    uintlen_t menu_len = 0;
    for (std::string_view l : lines) {
      oracle.append(l);
      menu_len += l.length();
    }
    check("menu oracle: 8 lines, total 229 bytes (re-derived on paper: "
          "27+23+29+23+34+37+31+25)",
          menu_len == 229 && oracle.size() == 229);
    // the lazy face: a generator lambda serving byte windows of the virtual
    // menu string; materialized by feeding each slice to a reader.
    lazy_generator_str_t<version_v> menu_stream{
        [&](uintlen_t off, uintlen_t len, auto &&reader) noexcept -> success_t {
          for (std::string_view l : lines) {
            if (len == 0)
              break;
            if (off < l.size()) {
              uintlen_t take = std::min(len, l.size() - off);
              if (!reader(view_t{l.data() + off, take}))
                return false;
              len -= take;
              off = 0;
            } else {
              off -= l.size();
            }
          }
          return true;
        },
        menu_len};
    std::string materialized;
    materialized.reserve(menu_len);
    uintlen_t reader_calls = 0;
    std::ignore = menu_stream.iterate([&](view_t slice) noexcept {
      ++reader_calls;
      materialized.append(slice.data(), size_t(slice.length()));
      return true;
    });
    check("lazy menu materialized (iterate, full window) == the std::string "
          "oracle, byte for byte",
          materialized == oracle);
    check("the generator served one reader call per menu line (8 calls), "
          "i.e. the menu is STREAMED line by line, not buffered",
          reader_calls == 8);
    // a windowed read of the VIRTUAL string: lazy_generator_str_t's public
    // iterate() has no (offset,length) form -- the window is ctor state
    // (generator, length, offset) -- so a second lazy over the same
    // generator serves the window [27, 27+23) = menu line 2.
    auto make_lazy = [](uintlen_t length, uintlen_t offset) {
      return lazy_generator_str_t<version_v>{
          [&](uintlen_t off, uintlen_t len,
              auto &&reader) noexcept -> success_t {
            for (std::string_view l : lines) {
              if (len == 0)
                break;
              if (off < l.size()) {
                uintlen_t take = std::min(len, l.size() - off);
                if (!reader(view_t{l.data() + off, take}))
                  return false;
                len -= take;
                off = 0;
              } else {
                off -= l.size();
              }
            }
            return true;
          },
          length, offset};
    };
    std::string window;
    std::ignore = make_lazy(23, 27).iterate([&](view_t s) noexcept {
      window.append(s.data(), size_t(s.length()));
      return true;
    });
    check("lazy window [27, 50) == menu line 2 (\"BAG1 Baguette $2.80 GL\\n\")",
          window == std::string(lines[1]));
    // lazy -> library string via the family's own output iterator:
    // base_out_it_t wraps a str_t and the lazy reader appends through it.
    str_t via_it{};
    base_out_it_t<version_v> out_it{via_it};
    bool append_ok = true;
    std::ignore = menu_stream.iterate([&](view_t s) noexcept {
      append_ok = append_ok && out_it.append(s.unsafe_handle());
      return append_ok;
    });
    check("lazy menu -> basic_str_t through base_out_it_t::append == the same "
          "229 bytes",
          append_ok && bytes_of(via_it) == std::string_view(oracle));
  }

  // ============ section 6: the till roll (print.hpp) ======================
  std::printf("\n== 6. the till roll: print.hpp output iterators ==\n");
  {
    // hand-derived ORD01 line: "ORDER " + {:<6}"ORD01 " + " items=" +
    // {:>2}" 7" + " total=$" + "22" + "." + "20"
    str_t ord01 = format("ORDER {:<6} items={:>2} total=${}.{:02}"_fmt, "ORD01",
                         7, 22, 20);
    check("till line ORD01 == hand-derived \"ORDER ORD01  items= 7 "
          "total=$22.20\" (paper: 7 items, 2220 cents)",
          bytes_of(ord01) ==
              std::string_view("ORDER ORD01  items= 7 total=$22.20"));
    // the whole roll through a std::ostream (the printer's stream face):
    // stream_output_it_t + print_t::format_to.
    std::ostringstream oss;
    {
      stream_output_it_t<version_v> sit{oss};
      std::ignore = print_t<version_v>::format_to(
          sit, "== SWEET SERVING CO. till roll ==\n"_fmt);
      for (size_t i = 0; i < order_sums.size(); ++i) {
        std::ignore = print_t<version_v>::format_to(
            sit, "ORDER {:<6} items={:>2} total=${}.{:02}\n"_fmt,
            order_sums[i].first, order_items[i], order_sums[i].second / 100,
            order_sums[i].second % 100);
      }
      std::ignore = print_t<version_v>::format_to(
          sit, "DAY TOTAL ${}.{:02}\n"_fmt, day_total_cents / 100,
          day_total_cents % 100);
    }
    // oracle roll with snprintf.
    std::string want = "== SWEET SERVING CO. till roll ==\n";
    for (size_t i = 0; i < order_sums.size(); ++i) {
      char buf[96]{};
      std::snprintf(buf, sizeof(buf), "ORDER %-6s items=%2d total=$%d.%02d\n",
                    order_sums[i].first, order_items[i],
                    order_sums[i].second / 100, order_sums[i].second % 100);
      want += buf;
    }
    want += "DAY TOTAL $152.85\n";
    check("full till roll via stream_output_it_t == snprintf oracle "
          "(8 lines + header + day total $152.85)",
          oss.str() == want);
    // the FILE* face: print_t::format_to into a tmpfile, read back.
    std::string file_bytes;
    {
      FILE *f = std::tmpfile();
      bool good = bool(f);
      if (good) {
        file_output_it_t<version_v> fit{f};
        std::ignore = print_t<version_v>::format_to(
            fit, "ORDER {:<6} items={:>2} total=${}.{:02}\n"_fmt, "ORD01", 7,
            22, 20);
        std::ignore = std::fflush(f);
        std::rewind(f);
        char buf[128]{};
        size_t rd = std::fread(buf, 1, sizeof(buf) - 1, f);
        file_bytes.assign(buf, rd);
        std::fclose(f);
      }
      check("file_output_it_t + tmpfile round trip == the same 35 bytes as "
            "the ostream face",
            good && file_bytes == "ORDER ORD01  items= 7 total=$22.20\n");
    }
    // print.hpp's free faces: the vformatln_to / vformatlna_to newline bug
    // is PAID ( they now forward to the ln members -- print.hpp:391-396 /
    // :417-423 , the fix of the 12-18 finding ) . these checks PIN the
    // corrected behavior : every ln face appends the newline .
    {
      str_t o1{}, o2{};
      std::ignore = formatln_to(o1, "x{}"_fmt, 1);
      std::ignore = vformatln_to<version_v>(o2, view_t{"x{}", 3}, 1);
      check("FIXED (print.hpp:394): formatln_to and vformatln_to both -> "
            "\"x1\\n\" ( the ln contract holds on the free v face )",
            bytes_of(o1) == "x1\n" && bytes_of(o2) == "x1\n");
    }
    // the alloc-flavored twin of the same family -- fixed the same way
    // ( vformatlna_to now forwards to the ln member ) . pinned the same
    // way : both faces keep the newline .
    {
      str_t q1{}, q2{};
      std::ignore = formatlna_to<version_v>(
          allocs_ns::alloc_base_ref_t<version_v>{}, q1, "x{}"_fmt, 1);
      std::ignore = vformatlna_to<version_v>(
          allocs_ns::alloc_base_ref_t<version_v>{}, q2, view_t{"x{}", 3}, 1);
      check("FIXED (print.hpp:420, same family): formatlna_to and "
            "vformatlna_to both -> \"x1\\n\"",
            bytes_of(q1) == "x1\n" && bytes_of(q2) == "x1\n");
    }
    // the error face of vformat: a field with no argument materializes the
    // error text as the result (encoding stays ascii, is_error()==false).
    {
      str_t e = vformat<version_v>(view_t{"x{}", 3});
      std::string_view eb = bytes_of(e);
      check("vformat error path: field with no args -> result starts with "
            "\"[Error]\" and is_error() is false (error text becomes the "
            "content)",
            eb.substr(0, 7) == "[Error]" && !e.is_error());
    }
    // println goes to stdout behind a spinlock (single-threaded: must
    // succeed). this is the visible till roll of the demo.
    {
      auto st1 = println("== SWEET SERVING CO. -- {:>8} ==\n"_fmt, "BAKERY");
      auto st2 = println("day total: ${}.{:02} over {} orders\n"_fmt,
                         day_total_cents / 100, day_total_cents % 100,
                         order_sums.size());
      check("println to stdout returns success twice (the till roll above)",
            bool(st1) && bool(st2));
    }
  }

  // ============ section 7: the formatting faces in detail =================
  std::printf("\n== 7. formatting faces: numbers, ranges, named args ==\n");
  {
    char o1[16]{}, o2[16]{}, o3[16]{}, o4[16]{}, o5[16]{};
    std::snprintf(o1, sizeof(o1), "%#x", 255u);
    std::snprintf(o2, sizeof(o2), "%x", 255u);
    std::snprintf(o3, sizeof(o3), "%+.0d", -5);
    std::snprintf(o4, sizeof(o4), "%+.0d", 5);
    std::snprintf(o5, sizeof(o5), "% .0d", 5);
    check("integer faces: {:#x}255==\"0xff\" {:x}255==\"ff\" {:+}-5==\"-5\" "
          "{:+}5==\"+5\" {: }5==\" 5\" (all vs snprintf oracle)",
          bytes_of(format("{:#x}"_fmt, 255)) == o1 &&
              bytes_of(format("{:x}"_fmt, 255)) == o2 &&
              bytes_of(format("{:+}"_fmt, -5)) == o3 &&
              bytes_of(format("{:+}"_fmt, 5)) == o4 &&
              bytes_of(format("{: }"_fmt, 5)) == o5);
    check("base prefixes: {:#b}5 == \"0b101\"; {:#o}8 == \"010\" (printf has "
          "no 0b; hand-derived)",
          bytes_of(format("{:#b}"_fmt, 5)) == "0b101" &&
              bytes_of(format("{:#o}"_fmt, 8)) == "010");
    check("char face: {:c}65 == \"A\"; bool face: {} true == \"true\"",
          bytes_of(format("{:c}"_fmt, 65)) == "A" &&
              bytes_of(format("{}"_fmt, true)) == "true");
    check("alignment faces: {:^7}\"abc\" == \"  abc  \"; {:*^9}\"CRO1\" == "
          "\"**CRO1***\" (the ODD fill goes right: 2 left, 3 right); "
          "{:.2}\"Croissant\" == \"Cr\" (precision truncates a string)",
          bytes_of(format("[{:^7}]"_fmt, "abc")) == "[  abc  ]" &&
              bytes_of(format("[{:*^9}]"_fmt, "CRO1")) == "[**CRO1***]" &&
              bytes_of(format("{:.2}"_fmt, "Croissant")) == "Cr");
    check("escape faces: \"{} {{}} {{\" with true -> \"true {} {\"",
          bytes_of(format("{} {{}} {{"_fmt, true)) == "true {} {");
    check("dynamic width from an argument (unsigned only!): "
          "\"{:{}}!\" with (42, 6u) -> \"    42!\"",
          bytes_of(format("{:{}}!"_fmt, 42, 6u)) == "    42!");
    check("range faces: {} iota(1,4) == \"[1, 2, 3]\"; {}{:s} with "
          "\"x\"+iota(0,4) == \"x0123\"; {:n} iota(1,4) == \"1, 2, 3\"",
          bytes_of(format("{}"_fmt, std::views::iota(1, 4))) == "[1, 2, 3]" &&
              bytes_of(format("{}{:s}"_fmt, "x", std::views::iota(0, 4))) ==
                  "x0123" &&
              bytes_of(format("{:n}"_fmt, std::views::iota(1, 4))) ==
                  "1, 2, 3");
    // named args: ONLY the runtime spelling (vformat); with \"_fmt\" the
    // compile-time format checker fails to compile (documented in the
    // report). also: an automatic field may NOT be mixed with a named one.
    str_t who = vformat<version_v>(view_t{"{0} {who}!", 10}, "Hi"_str,
                                   "who"_arg = "baker"_str);
    check("named args via vformat: \"{0} {who}!\" with (\"Hi\", "
          "\"who\"_arg=\"baker\") -> \"Hi baker!\"",
          bytes_of(who) == "Hi baker!");
    // floats -- the custom engine (to_chars disabled by default):
    char f1[16]{}, f2[16]{};
    std::snprintf(f1, sizeof(f1), "%.2f", 3.55);
    std::snprintf(f2, sizeof(f2), "%.0f", 3.5);
    check("float faces agreeing with printf: {:.2f} 3.55 == \"3.55\"; "
          "{:.0f} 3.5 == \"4\" (round-half-even, like glibc)",
          bytes_of(format("{:.2f}"_fmt, 3.55)) == f1 &&
              bytes_of(format("{:.0f}"_fmt, 3.5)) == f2);
    check("PINNED divergence: lib says format(\"{:.2f}\", 3.5) == \"3.5\" "
          "(trailing zero stripped even in fixed format; printf says "
          "\"3.50\") -- traits.hpp:3688-3697 strips in the no-rounding path",
          bytes_of(format("{:.2f}"_fmt, 3.5)) == "3.5");
  }

  // ============ section 8: the heap/COW story =============================
  std::printf("\n== 8. the heap story: long literals, COW thresholds ==\n");
  {
    // a >30-char literal via _str does NOT copy: it becomes a static VIEW
    // (init_view_ falls back to view mode when the copy would allocate).
    str_t longlit = "0123456789abcdefghijklmnopqrstuvwxyz0123456789"_str;
    check("the long-literal trap: a 46-char \"...\"_str is a NON-OWNING "
          "static view (capacity()==0 because it is not an owner) but still "
          "is_stable() (static storage)",
          longlit.length() == 46 && longlit.capacity() == 0 &&
              longlit.is_stable());
    // the day's orders string is 302 bytes of runtime data: heap, cap > 256
    // -> refcounted -> copies SHARE (COW).
    str_t orders = format("{}"_fmt, orders_text);
    check("runtime orders string owns a >256-byte heap buffer "
          "(capacity()>256)",
          orders.capacity() > 256);
    str_t shared = orders;
    // NOTE (re-derived after the run): capacity() does NOT report ownership --
    // capacity(must_owner=true) means "always give me the buffer capacity", so
    // the shared copy also answers 504; ownership is observed via data().
    check("COW: copying it shares the buffer (data() pointers equal; the copy "
          "still answers capacity()==504 because capacity()'s default means "
          "'raw buffer capacity', not 'mine')",
          shared.data() == orders.data() && shared.capacity() == 504);
    std::ignore = shared.as_ownerized();
    const bool unshared = shared.data() != orders.data();
    check("COW: as_ownerized() on the copy unshares it (fresh buffer) and "
          "the original's bytes are intact ('O')",
          unshared && orders.data()[0] == 'O' && orders.length() == 302);
    std::ignore = shared.push_back('!');
    check("COW: appending to the owned copy leaves the original at 302 "
          "bytes (copy 303)",
          orders.length() == 302 && shared.length() == 303);
    // the small-heap side of the threshold: cap <= 256 -> NO refcount ->
    // copies are deep.
    str_t small =
        format("{}"_fmt, "0123456789abcdef0123456789abcdef0123456789abcdef0123"
                         "456789abcdef");
    str_t small2 = small;
    check("the other side of the threshold: a 64-byte heap string (cap <= "
          "256) has NO refcount, so its copy is a deep copy (data() differs)",
          small.length() == 64 && small.capacity() <= 256 &&
              small2.data() != small.data() && small2 == small);
  }

  std::printf("\nRESULT: bakery %llu/%llu checks passed, %llu failed\n",
              (ull)(g_checks - g_failed), (ull)g_checks, (ull)g_failed);
  return int(g_failed);
}

} // namespace bakery_demo

using bakery_demo::run_bakery;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_usage_bakery(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_bakery();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_USAGE_BAKERY_FILE_
