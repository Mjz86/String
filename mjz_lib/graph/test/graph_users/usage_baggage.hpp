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
#ifndef MJZ_GRAPH_USERS_USAGE_BAGGAGE_FILE_
#define MJZ_GRAPH_USERS_USAGE_BAGGAGE_FILE_

/* UX-study file ( task "baggage" , opt family vn.hpp ) : an airport
   carousel dedup , written by a FIRST-TIME user of the library ( no
   session context ; only QUICKSTART.md + ALGO.md + the header itself ) .
   Plain user code on purpose -- no macros , no main() , nothing printed
   by run_baggage() ( the TUI frame below renders the scenario ) .

   SCENARIO . Bags arrive at one desk on one belt . Each bag carries a
   content fingerprint , the 64-bit key
        F = ( weight class << 40 ) | ( route code << 16 ) | tag prefix
   The value-numbering pass keys each bag by its fingerprint and assigns
   it the number of the FIRST bag with an identical fingerprint ; the
   desk then prints one label per distinct fingerprint ( dup arrivals
   rename onto their leader and print nothing new ) . Two follow-up
   counters demonstrate the dominator-SCOPED table : the trolley desk (
   a child of the belt scan ) sees every belt entry , the bay-B counter
   ( a sibling ) sees the belt but NOT the trolley 's own entries .

   THE BELT ( invented FIRST -- every fact below was hand-derived BEFORE
   any kernel call ran ; a /tmp simulation of my own double-checked the
   tables before they were pinned ) :
     bag : 00 01 02 03 04 05 06 07 08 09 10 11
     F   : FA FB FA FC FB FA FD FC FE FD FB FA
     classes : A=FA ( weight 1 , route 0x11 , tag 0x3039 )
               B=FB ( 2 , 0x22 , 0xa1b2 )   C=FC ( 0 , 0x33 , 0x7c7c )
               D=FD ( 3 , 0x44 , 0x0f0f )   E=FE ( 1 , 0x11 , 0x3038 )
     exact 64-bit values ( hand arithmetic , hex ) :
               FA = 0x0000001000113039   FB = 0x0000002000022a1b2
               FC = 0x0000000000337c7c   FD = 0x00000030000440f0f
               FE = 0x0000001000113038 = FA ^ 1  ( the ONE-BIT bag :
                    bag 08 reads the same weight class and the same
                    route as every A-bag , but its tag prefix is
                    0x3038 = 0x3039 with the LOW BIT flipped -- the
                    tag parity bit -- so it is NOT a duplicate . )
     12 bags , 5 distinct fingerprints , dups by design : A x4 , B x3 ,
     C x2 , D x2 , E x1 .
     THE TROLLEY ( block 1 , dominated by the belt ) : 3 re-keys of
     already-labeled bags ( FB , FD , FA -- all must HIT the belt
     entries ) plus ONE torn-tag bag keyed manually as FT = 0x0000002000
     055dead ( 2 , 0x55 , 0xdead ) -- FIRST keying anywhere : a MISS .
     THE BAY-B COUNTER ( block 2 , a SIBLING of the trolley ) : 1 re-key
     ( FC -- must HIT the belt entry ) plus the same torn bag re-keyed
     as FT -- the trolley 's FT entry died when the dominator walk left
     block 1 , so this is a MISS too : the sibling cannot see it , it
     becomes its own label .

   THE BLOCK STRUCTURE ( hand-derived dominator tree of the belt CFG ,
     drawn first : the belt block branches to the trolley and to bay B ) :
     block 0 BELT  ( the scan )  ->  block 1 TROLLEY , block 2 BAY-B
     children rows : 0:{1,2}  1:{}  2:{}  -- preorder : B0 , B1 , B2 .
     vars : b00..b11 = belt vars 0..11 ; t0..t3 = 12..15 ; u0,u1 = 16..17
     sites : s0..s11 belt ( dst = var i , c = F_i ) ; s12..s15 trolley ;
             s16..s17 bay B . every site is a CONST site ( tag
             vn_const_v ) : the const face keys by VALUE , first-match-
             wins -- exactly " number of the first bag with the same
             fingerprint " . n_vars = 18 , n_sites = 18 .

   HAND DERIVATION 1 -- the numbering table ( ren / rep , var -> leader ) :
     ren : 02->00  04->01  05->00  07->03  09->06  10->01  11->00
           ( trolley ) 12->01  13->06  14->00      ( bay B ) 16->03
           everything else stays none_v ( the leader itself , the torn
           pair , ISLAND-free stream ) .
     rep ( the printed number , ren or self ) :
           00 01 00 03 01 00 06 03 08 06 01 00
     keep ( site kept = 1 exactly for the class leaders and the two
     torn first-keyings ) : 1 at sites { 0 , 1 , 3 , 6 , 8 , 15 , 17 } .
     hits : belt 7 ( 12 bags - 5 leaders ) + trolley 3 + bay B 1 = 11 .
     distinct belt fingerprints = 5 = the belt keep-count . label groups
     ( the partition of the 12-bag stream ) :
           A { 00 02 05 11 }  B { 01 04 10 }  C { 03 07 }
           D { 06 09 }       E { 08 }
   HAND DERIVATION 2 -- the scoping rule ( why the torn re-key misses ) :
     the walk is preorder with a table that dies with the subtree . at
     bay B ( block 2 ) the live entries are block 0 's five leaders ONLY
     ( block 1 's FT entry was truncated on leave ) . so u0 's FC re-key
     hits leader b03 , but u1 's FT re-key finds nothing : MISS , keep ,
     its own label . the trolley 's own FT entry ( t3 ) likewise keyed
     first at block 1 : keep .
   HAND DERIVATION 3 -- the mixed key ( mixed_sort_key , the label
     print order ) : absent -> 0 ; known const -> ( 1 << 63 ) ^ value ;
     else the raw var id . the desk knows the 12 belt vars as consts ,
     so
           key ( b03 ) = 0x8000000000337c7c   key ( b08 ) = 0x8000010000113038
           key ( b00 ) = 0x8000010000113039   key ( b01 ) = 0x800002000022a1b2
           key ( b06 ) = 0x8000030000440f0f
     ( all tagged with bit 63 , so they order by value ) ; the trolley
     vars are NOT const-known : key ( t0 ) = 12 ( the raw id ) ; the
     absent operand keys 0 . so absent < plain var < const , and the
     label order is C , E , A , B , D ( note E before A -- the flipped
     low bit makes FE < FA ) : leaders sorted = b03 , b08 , b00 , b01 ,
     b06 .
   HAND DERIVATION 4 -- the fixpoint ( re-running the pass on its own
     output changes nothing ) : the pass 's output stream = the kept
     sites { b00 b01 b03 b06 b08 , t3 , u1 } with their fingerprints --
     7 sites , all distinct , all 5 belt classes distinct . re-running
     the numbering on THAT : 0 hits , every keep = 1 , every ren =
     none_v , and the label table ( leader -> fingerprint ) is IDENTICAL
     to pass 1 's survivors . the dedup is its own fixpoint . the pure
     re-run of the full pass must also answer byte-identically .

   FACTS PINNED BELOW ( every one checked against the kernels at run
   time ; run_baggage returns the FAILED count ) : the block rows ,
   ren for all 18 vars , rep for the 12 bags , keep for all 18 sites ,
   hits = 11 , the distinct count ( twice ) , the 5 label groups as an
   exact partition , the trolley 's 3 hits + torn miss , bay B 's hit
   + torn miss ( the scoping rule ) , mixed_sort_key 's three faces +
   the exact leader keys + the full label order , the one-bit table
   check ( FE == FA ^ 1 ) , the fixpoint pass ( 0 hits , all keep ,
   all none , identical label table ) and the pure double-run .

   First-timer trail notes ( kept where they were hit ) :
     * ALGO.md 's vn.hpp entry is honest but dense : the kernel is
       described as " dominator-scoped value numbering " with const /
       phi / bin keys -- NOTHING says a plain dedup-by-value rides the
       const face . I read the header 's banner twice before trusting
       tag = vn_const_v keyed by c alone . the banner IS the contract .
     * value_number 's signature is 8 positional parameters of which 4
       ( args , preds , const_mask , const_val ) are UNUSED by a
       const-only stream -- I still had to size them correctly ( the
       walk indexes sites_of_block , and any phi/bin site would read
       the rest ) . a const-only face would have been easier to find .
     * the dominator_tree parameter wants the CHILDREN ROWS ( the CSR
       forest , dominator_tree.range() ) , not a parent array -- and
       the shared walk ( for_each_dom_scoped_block ) starts at block 0
       UNCONDITIONALLY : block 0 must be the root of the walk . a
       block not under 0 is never scanned ( nothing in the contract
       says so -- I found it reading opt/base.hpp 's frame push ) .
     * the scope truncation happens on LEAVE , so sibling blocks cannot
       see each other 's entries -- exactly the property I needed , but
       it is stated in prose , not in any requires-clause .
     * none_v = uintlen_t ( -1 ) is the REN of every var the pass did
       not rename ( the leaders ) -- the result table reads " none "
       for a leader , which is easy to misread as " unreachable " . I
       derived rep ( v ) = ren [ v ] == none_v ? v : ren [ v ] as the
       printed number and pinned BOTH readings .
     * mixed_sort_key is a FREE function next to the kernel ( not a
       member ) -- ALGO.md calls it " the canonicalizer key the kernel
       orders commutative operands by " , but a const-only stream never
       exercises it inside value_number ; I pinned it directly instead .
     * uintlen_t is 64-bit ; -Wsign-conversion forced explicit casts on
       every std::to_string and every .size() I touched -- my noise .
*/

#include "../../opt/vn.hpp" /* value_number , mixed_sort_key , vn_site_t ,
                                 vn_result_t , the vn_*_v tag constants */
#include "../../csr.hpp"    /* make_basic_forest ( the dominator-tree
                                 rows ) -- pulled in transitively too ,
                                 spelled for the readers */

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

namespace baggage_usage {

/* ---- my hand tables ( the only ground truth ) ---- */
inline constexpr int64_t k_bg_FA = 1099512754233LL; // 0x10000113039
inline constexpr int64_t k_bg_FB = 2199025525170LL; // 0x2000022a1b2
inline constexpr int64_t k_bg_FC = 3374204LL;       // 0x337c7c
inline constexpr int64_t k_bg_FD = 3298539343631LL; // 0x30000440f0f
inline constexpr int64_t k_bg_FE = 1099512754232LL; // 0x10000113038 = FA^1
inline constexpr int64_t k_bg_FT = 2199028883117LL; // 0x2000055dead

inline const std::vector<int64_t> k_bg_belt_f = {
    k_bg_FA, k_bg_FB, k_bg_FA, k_bg_FC, k_bg_FB, k_bg_FA,
    k_bg_FD, k_bg_FC, k_bg_FE, k_bg_FD, k_bg_FB, k_bg_FA};
/* the full site plan : ( block , defined var , fingerprint ) */
struct bg_plan_t {
  uintlen_t block;
  uintlen_t dst;
  int64_t c;
};
inline const std::vector<bg_plan_t> k_bg_plan = {
    {0, 0, k_bg_FA},  {0, 1, k_bg_FB},  {0, 2, k_bg_FA},  {0, 3, k_bg_FC},
    {0, 4, k_bg_FB},  {0, 5, k_bg_FA},  {0, 6, k_bg_FD},  {0, 7, k_bg_FC},
    {0, 8, k_bg_FE},  {0, 9, k_bg_FD},  {0, 10, k_bg_FB}, {0, 11, k_bg_FA},
    {1, 12, k_bg_FB}, {1, 13, k_bg_FD}, {1, 14, k_bg_FA}, {1, 15, k_bg_FT},
    {2, 16, k_bg_FC}, {2, 17, k_bg_FT}};
inline constexpr uintlen_t k_bg_n_vars = 18;
inline constexpr uintlen_t k_bg_n_bags = 12;

/* the hand-derived answers */
inline const std::vector<uintlen_t> k_bg_ren = {
    none_v, none_v, 0, none_v, 1, 0, none_v, 3, none_v,
    6,      1,      0, 1,      6, 0, none_v, 3, none_v}; // 18 vars
inline const std::vector<uintlen_t> k_bg_rep = {0, 1, 0, 3, 1, 0,
                                                6, 3, 8, 6, 1, 0};
inline const std::vector<uint8_t> k_bg_keep = {1, 1, 0, 1, 0, 0,
                                               1, 0, 1, 0, 0, 0, // belt
                                               0, 0, 0, 1,       // trolley
                                               0, 1};            // bay B
inline const std::vector<std::vector<uintlen_t>> k_bg_groups = {
    {0, 2, 5, 11}, {1, 4, 10}, {3, 7}, {6, 9}, {8}};
inline const std::vector<uintlen_t> k_bg_label_order = {3, 8, 0, 1, 6};
inline const uint64_t k_bg_key_C = 0x8000000000337c7cULL;
inline const uint64_t k_bg_key_E = 0x8000010000113038ULL;
inline const uint64_t k_bg_key_A = 0x8000010000113039ULL;
inline const uint64_t k_bg_key_B = 0x800002000022a1b2ULL;
inline const uint64_t k_bg_key_D = 0x8000030000440f0fULL;
inline int g_bg_checks = 0;

/* ---- tiny helpers ( mine ) ---- */
inline void bg_check(bool ok, int &fails) noexcept {
  ++g_bg_checks;
  if (!ok)
    ++fails;
}
inline bool bg_eq(const std::vector<uintlen_t> &a,
                  const std::vector<uintlen_t> &b) noexcept {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
}
/* rep ( v ) : the printed number = the leader ( ren or self ) */
inline uintlen_t bg_rep_of(const std::vector<uintlen_t> &ren,
                           uintlen_t v) noexcept {
  const uintlen_t r = ren[v];
  return r == none_v ? v : r;
}
/* build the kernel inputs from my plan ( fixed data only ) */
struct bg_inputs_t {
  traversal_result_t<> dom_tree{};
  std::vector<std::vector<uintlen_t>> sites_of_block{};
  std::vector<vn_site_t<>> site_info{};
  std::vector<std::vector<uintlen_t>> args_of_site{};
  std::vector<std::vector<uintlen_t>> preds_of_site{};
  std::vector<uint8_t> const_mask{};
  std::vector<int64_t> const_val{};
};
inline bg_inputs_t bg_build(const std::vector<bg_plan_t> &plan,
                            const std::vector<int64_t> &belt_f) {
  bg_inputs_t in{};
  in.dom_tree =
      make_basic_forest(std::vector<std::vector<uintlen_t>>{{1, 2}, {}, {}});
  in.sites_of_block.assign(3, {});
  in.site_info.assign(plan.size(), vn_site_t<>{});
  in.args_of_site.assign(plan.size(), {});
  in.preds_of_site.assign(plan.size(), {});
  in.const_mask.assign(k_bg_n_vars, 0);
  in.const_val.assign(k_bg_n_vars, 0);
  for (uintlen_t s = 0; s < plan.size(); ++s) {
    const bg_plan_t &p = plan[s];
    in.sites_of_block[p.block].push_back(s);
    in.site_info[s].tag = vn_const_v;
    in.site_info[s].dst = p.dst;
    in.site_info[s].c = p.c;
    if (p.dst < k_bg_n_bags) { // the desk 's const table : belt vars only
      in.const_mask[p.dst] = 1;
      in.const_val[p.dst] = belt_f[p.dst];
    }
  }
  return in;
}
/* the label table of a finished pass : ( var , fingerprint ) per kept
   site , in site order -- the pass 's printable output */
inline std::vector<std::pair<uintlen_t, int64_t>>
bg_labels_of(const std::vector<bg_plan_t> &plan,
             const std::vector<char> &keep) {
  std::vector<std::pair<uintlen_t, int64_t>> labels{};
  for (uintlen_t s = 0; s < plan.size(); ++s)
    if (keep[s] != 0)
      labels.emplace_back(plan[s].dst, plan[s].c);
  return labels;
}

/* ---- the TUI face : 11 frames , 24 lines x 80 cols each ---- */
inline constexpr const char *bg_c_reset = "\x1b[0m";
inline constexpr const char *bg_c_A = "\x1b[94m";   // bright blue
inline constexpr const char *bg_c_B = "\x1b[92m";   // bright green
inline constexpr const char *bg_c_C = "\x1b[93m";   // bright yellow
inline constexpr const char *bg_c_D = "\x1b[95m";   // bright magenta
inline constexpr const char *bg_c_E = "\x1b[96m";   // bright cyan
inline constexpr const char *bg_c_T = "\x1b[91m";   // bright red ( torn )
inline constexpr const char *bg_c_dim = "\x1b[90m"; // gray ( unscanned )
inline constexpr const char *bg_c_title = "\x1b[97m";
inline constexpr const char *bg_c_note = "\x1b[33m";
inline constexpr const char *bg_c_ok = "\x1b[92m";

/* pad to EXACTLY 80 visible columns ( ANSI SGR runs do not count ) */
inline void bg_put(std::string &out, const std::string &content) {
  std::string line;
  uintlen_t visible = 0;
  bool in_esc = false, esc_used = false, truncated = false;
  for (char ch : content) {
    if (in_esc) {
      line += ch;
      if (ch == 'm')
        in_esc = false;
      continue;
    }
    if (ch == '\x1b') {
      line += ch;
      in_esc = true;
      esc_used = true;
      continue;
    }
    if (visible >= uintlen_t(80)) {
      truncated = true;
      break;
    }
    line += ch;
    ++visible;
  }
  if (truncated && esc_used)
    line += bg_c_reset;
  out += line;
  for (; visible < uintlen_t(80); ++visible)
    out += ' ';
  out += '\n';
}
inline const char *bg_class_color(int64_t fp) noexcept {
  if (fp == k_bg_FA)
    return bg_c_A;
  if (fp == k_bg_FB)
    return bg_c_B;
  if (fp == k_bg_FC)
    return bg_c_C;
  if (fp == k_bg_FD)
    return bg_c_D;
  if (fp == k_bg_FE)
    return bg_c_E;
  return bg_c_T; // FT ( torn )
}
inline char bg_class_letter(int64_t fp) noexcept {
  if (fp == k_bg_FA)
    return 'A';
  if (fp == k_bg_FB)
    return 'B';
  if (fp == k_bg_FC)
    return 'C';
  if (fp == k_bg_FD)
    return 'D';
  if (fp == k_bg_FE)
    return 'E';
  return 'T';
}
} // namespace baggage_usage
/* forward decl : the TUI 's PASS frame calls the live audit */
inline int run_baggage();

/* ---- the 11-frame TUI walk of the same scenario ---- */
inline void tui_baggage_frame(uintlen_t frame, std::string &out) {
  using namespace baggage_usage;
  const uintlen_t f = frame % uintlen_t(11);
  /* the PASS frame re-runs the live audit ONCE for its badge */
  const int live_fails = (f == 10) ? run_baggage() : -1;

  /* how many belt bags the desk has scanned by this frame */
  uintlen_t scanned = 0;
  if (f >= 1 && f <= 6)
    scanned = uintlen_t(2) * f;
  else if (f >= 7)
    scanned = k_bg_n_bags;

  /* line 0 : title bar */
  bg_put(out, std::string(bg_c_title) +
                  "=== BAGGAGE : carousel value-numbering dedup ==== frame " +
                  std::to_string(f) + "/11 ===" + bg_c_reset);
  /* line 1 : the fingerprint formula */
  bg_put(out, std::string(" F = ( weight << 40 ) | ( route << 16 ) | tag "
                          "prefix  ( the bag fingerprint )"));
  /* line 2 : the class legend , each in its frame color */
  {
    std::string leg = " classes : ";
    leg += std::string(bg_c_A) + "A b00" + bg_c_reset + " | ";
    leg += std::string(bg_c_B) + "B b01" + bg_c_reset + " | ";
    leg += std::string(bg_c_C) + "C b03" + bg_c_reset + " | ";
    leg += std::string(bg_c_D) + "D b06" + bg_c_reset + " | ";
    leg += std::string(bg_c_E) + "E b08 ( FA^1 )" + bg_c_reset + " | ";
    leg += std::string(bg_c_T) + "T torn" + bg_c_reset;
    bg_put(out, leg);
  }
  /* lines 3-4 : the carousel , two rows of six bag cells */
  for (uintlen_t row = 0; row < 2; ++row) {
    std::string cells;
    for (uintlen_t k = 0; k < 6; ++k) {
      const uintlen_t bag = row * uintlen_t(6) + k;
      const int64_t fp = k_bg_belt_f[bag];
      const uintlen_t num = k_bg_rep[bag];
      std::string id = "b" + (bag < 10 ? std::string("0") : std::string()) +
                       std::to_string(bag);
      std::string cell = id + "  " + bg_class_letter(fp) + "  ";
      if (bag < scanned) {
        const char *col = bg_class_color(fp);
        cell += "#" + (num < 10 ? std::string("0") : std::string()) +
                std::to_string(num) + (num == bag ? "*" : "=");
        cells += std::string(col) + cell + bg_c_reset + " ";
      } else {
        cell += "... ";
        cells += std::string(bg_c_dim) + cell + bg_c_reset + " ";
      }
    }
    bg_put(out, cells);
  }
  /* line 5 : blank */
  bg_put(out, "");
  /* lines 6-9 : the scoped-table state */
  bg_put(out, std::string(" scoped VN table ( dominator preorder : B0 BELT "
                          ", then children B1 , B2 ) :"));
  {
    /* B0 entries : the distinct classes seen among the scanned bags */
    std::string b0 = " B0 BELT  :";
    std::string seen;
    for (uintlen_t bag = 0; bag < scanned; ++bag) {
      bool first = true;
      const int64_t fp = k_bg_belt_f[bag];
      for (uintlen_t p = 0; p < bag; ++p)
        if (k_bg_belt_f[p] == fp)
          first = false;
      if (first) {
        std::string e = std::string(" [") + bg_class_letter(fp) + "->b" +
                        (bag < 10 ? "0" : "") + std::to_string(bag) + "]";
        if (seen.size() + e.size() > 52)
          break;
        seen += e;
      }
    }
    b0 += seen.empty() ? " ( empty )" : seen;
    bg_put(out, b0);
    bg_put(out, f < 7 ? std::string(" B1 TROLLEY rescan : ( pending )")
                      : std::string(" B1 TROLLEY : 3 re-keys HIT the belt ; FT"
                                    " torn keyed HERE first ( keep )"));
    bg_put(out, f < 8 ? std::string(" B2 BAY-B counter : ( pending )")
                      : std::string(" B2 BAY-B counter : [C->b03 hit] [FT->b17"
                                    " MISS : B1 out of scope ]"));
  }
  /* lines 10-21 : the scan log ( 12 slots , guarded -- a first-timer
     bug caught here : the label-table frame overflowed the array and
     segfaulted before I added the guard and dropped the belt rows ) */
  std::string log[12];
  for (uintlen_t p = 0; p < 12; ++p)
    log[p] = "";
  uintlen_t li = 0;
  auto push_log = [&](const std::string &s) noexcept {
    if (li < uintlen_t(12))
      log[li++] = s;
  };
  for (uintlen_t pair = 0;
       f < uintlen_t(9) && pair * uintlen_t(2) < scanned && pair < 6; ++pair) {
    std::string line = " ";
    for (uintlen_t j = 0; j < 2; ++j) {
      const uintlen_t bag = pair * uintlen_t(2) + j;
      const int64_t fp = k_bg_belt_f[bag];
      const uintlen_t num = k_bg_rep[bag];
      const bool lead = (num == bag);
      std::string part =
          std::string(bg_class_color(fp)) + "b" + (bag < 10 ? "0" : "") +
          std::to_string(bag) + " " + bg_class_letter(fp) + bg_c_reset +
          " -> " +
          (lead ? std::string("new label #") + (num < 10 ? "0" : "") +
                      std::to_string(num) + "*"
                : std::string("dup of #") + (num < 10 ? "0" : "") +
                      std::to_string(num) + " ( no label )");
      line += part + "   ";
    }
    if (li < uintlen_t(12))
      log[li++] = line;
  }
  if (f == 7) {
    push_log(" trolley B1 ( child of B0 : every belt entry in scope ) :");
    push_log("  b12 B -> #01    b13 D -> #06    b14 A -> #00  ( hits )");
    push_log("  b15 T torn tag : FIRST keying anywhere -> NEW label .");
  }
  if (f == 8) {
    push_log(" trolley B1 ( child of B0 : every belt entry in scope ) :");
    push_log("  b12 B -> #01    b13 D -> #06    b14 A -> #00  ( hits )");
    push_log("  b15 T torn tag : FIRST keying anywhere -> NEW label .");
    push_log(" bay B B2 ( SIBLING of B1 : B1 's entries are DEAD ) :");
    push_log("  b16 C -> #03 ( hit )   b17 T re-key : MISS -> own label");
    push_log("  ( the scoping rule : the table dies with the subtree )");
  }
  if (f == 9) {
    push_log(" the label table , sorted by mixed_sort_key : ( consts");
    push_log("  sort after every var , by value ; absent keys 0 ) :");
    push_log("  " + std::string(bg_c_C) + "#03 C  x2 bags { 03 07 }" +
             bg_c_reset + "  key 0x...337c7c");
    push_log("  " + std::string(bg_c_E) + "#08 E  x1 bag  { 08 }" + bg_c_reset +
             "  key 0x...113038 = FA ^ 1");
    push_log("  " + std::string(bg_c_A) + "#00 A  x4 bags { 00 02 05 11 }" +
             bg_c_reset);
    push_log("  " + std::string(bg_c_B) + "#01 B  x3 bags { 01 04 10 }" +
             bg_c_reset + "  + " + std::string(bg_c_D) + "#06 D x2 { 06 09 }" +
             bg_c_reset);
    push_log("  torn labels : #15 ( trolley ) , #17 ( bay B ) .");
    push_log(" ( the belt log scrolled away -- the table is the point )");
  }
  if (f == 10) {
    push_log(" fixpoint : re-run the pass on its own output ( the 7");
    push_log("  kept sites ) -> 0 hits , every keep = 1 , every ren =");
    push_log("  none , label table IDENTICAL . the dedup is its own");
    push_log("  fixpoint . pure double-run : byte-identical answers .");
    push_log(" totals : 12 bags , 5 distinct fingerprints , 7 dups");
    push_log("  suppressed on the belt , trolley 3 hits + torn keep ,");
    push_log("  bay B 1 hit + torn miss ( the scoping rule ) , 11 hits");
    push_log("  in all . every hand-derived fact matched the kernels .");
  }
  for (uintlen_t p = 0; p < 12; ++p)
    bg_put(out, log[p]);
  /* line 22 : the per-frame note */
  std::string note = " ( the desk scans the stream , frame by frame )";
  if (f == 0)
    note = " frame 0 : 12 bags on the belt , nothing scanned yet .";
  else if (f == 6)
    note = " belt done : 12 bags -> 5 distinct fingerprints , 7 dups .";
  else if (f == 9)
    note = " the labels print ONE per distinct fingerprint , key-sorted .";
  else if (f == 10)
    note = live_fails == 0
               ? std::string(bg_c_ok) +
                     " [ PASS ] all facts verified , 0 failures" + bg_c_reset
               : std::string("\x1b[91m[ FAIL ] mismatch count : ") +
                     std::to_string(live_fails) + bg_c_reset;
  bg_put(out, note);
  /* line 23 : footer */
  bg_put(out,
         std::string(
             " vn.hpp : value_number + mixed_sort_key | the baggage dedup"));
}

/* the dedup audit itself : every hand fact vs the kernels ; returns
   the FAILED count ( 0 = all verified ) */
inline int run_baggage() {
  using namespace baggage_usage;
  int fails = 0;
  g_bg_checks = 0;

  /* 0. my own tables agree with themselves ( the one-bit story ) */
  bg_check((uint64_t(k_bg_FA) ^ uint64_t(1)) == uint64_t(k_bg_FE), fails);

  /* 1. build the fixed inputs and pin the block rows */
  const bg_inputs_t in = bg_build(k_bg_plan, k_bg_belt_f);
  bg_check(bg_eq(
               std::vector<uintlen_t>{
                   std::ranges::begin(in.dom_tree.get_row_of(uintlen_t(0))),
                   std::ranges::end(in.dom_tree.get_row_of(uintlen_t(0)))},
               std::vector<uintlen_t>{1, 2}),
           fails);
  bg_check(in.sites_of_block[0].size() == k_bg_n_bags, fails);
  bg_check(in.sites_of_block[1].size() == uintlen_t(4), fails);
  bg_check(in.sites_of_block[2].size() == uintlen_t(2), fails);

  /* 2. the pass ( pure , fixed data -- run it and pin the answers ) */
  const vn_result_t<> r1 = value_number(
      k_bg_n_vars, in.dom_tree, in.sites_of_block, in.site_info,
      in.args_of_site, in.preds_of_site, in.const_mask, in.const_val);
  for (uintlen_t v = 0; v < k_bg_n_vars; ++v)
    bg_check(r1.ren[v] == k_bg_ren[v], fails);
  for (uintlen_t v = 0; v < k_bg_n_bags; ++v)
    bg_check(bg_rep_of(r1.ren, v) == k_bg_rep[v], fails);
  for (uintlen_t s = 0; s < k_bg_plan.size(); ++s)
    bg_check(r1.keep[s] != 0 ? k_bg_keep[s] == 1 : k_bg_keep[s] == 0, fails);
  bg_check(r1.hits == uintlen_t(11), fails);

  /* 3. the distinct-fingerprint count , two ways */
  uintlen_t belt_leaders = 0;
  for (uintlen_t s = 0; s < k_bg_n_bags; ++s)
    if (r1.keep[s] != 0)
      ++belt_leaders;
  bg_check(belt_leaders == uintlen_t(5), fails);
  std::vector<uintlen_t> reps{};
  for (uintlen_t v = 0; v < k_bg_n_bags; ++v)
    reps.push_back(bg_rep_of(r1.ren, v));
  std::sort(reps.begin(), reps.end());
  reps.erase(std::unique(reps.begin(), reps.end()), reps.end());
  bg_check(uintlen_t(reps.size()) == uintlen_t(5), fails);

  /* 4. the label groups partition the stream exactly as derived */
  for (uintlen_t g = 0; g < k_bg_groups.size(); ++g) {
    std::vector<uintlen_t> members{};
    for (uintlen_t v = 0; v < k_bg_n_bags; ++v)
      if (bg_rep_of(r1.ren, v) == k_bg_groups[g][0])
        members.push_back(v);
    std::sort(members.begin(), members.end());
    bg_check(bg_eq(members, k_bg_groups[g]), fails);
  }
  { /* every bag lands in exactly one group ( the partition check ) */
    std::vector<uintlen_t> all{};
    for (const auto &grp : k_bg_groups)
      for (uintlen_t v : grp)
        all.push_back(v);
    std::sort(all.begin(), all.end());
    bool exact = all.size() == k_bg_n_bags;
    for (uintlen_t v = 0; exact && v < k_bg_n_bags; ++v)
      exact = all[v] == v;
    bg_check(exact, fails);
  }

  /* 5. the scoping rule : the trolley ( child ) hits 3 + keys the torn
     bag first ; bay B ( sibling ) hits 1 and the torn re-key MISSES */
  bg_check(r1.ren[12] == uintlen_t(1) && r1.keep[12] == 0, fails);
  bg_check(r1.ren[13] == uintlen_t(6) && r1.keep[13] == 0, fails);
  bg_check(r1.ren[14] == uintlen_t(0) && r1.keep[14] == 0, fails);
  bg_check(r1.ren[15] == none_v && r1.keep[15] != 0, fails);
  bg_check(r1.ren[16] == uintlen_t(3) && r1.keep[16] == 0, fails);
  bg_check(r1.ren[17] == none_v && r1.keep[17] != 0, fails);

  /* 6. mixed_sort_key : the three faces + the exact leader keys +
     the full label print order */
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val, none_v) ==
               uint64_t(0),
           fails);
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val,
                          uintlen_t(12)) == uint64_t(12),
           fails);
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val,
                          uintlen_t(3)) == k_bg_key_C,
           fails);
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val,
                          uintlen_t(8)) == k_bg_key_E,
           fails);
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val,
                          uintlen_t(0)) == k_bg_key_A,
           fails);
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val,
                          uintlen_t(1)) == k_bg_key_B,
           fails);
  bg_check(mixed_sort_key(k_bg_n_vars, in.const_mask, in.const_val,
                          uintlen_t(6)) == k_bg_key_D,
           fails);
  bg_check(uint64_t(0) < uint64_t(12) && uint64_t(12) < k_bg_key_C, fails);
  bg_check(k_bg_key_E < k_bg_key_A, fails); // the one-bit flip orders E first
  {
    std::vector<uintlen_t> leaders{};
    for (uintlen_t v = 0; v < k_bg_n_bags; ++v)
      if (bg_rep_of(r1.ren, v) == v)
        leaders.push_back(v);
    const std::vector<uint8_t> &mask = in.const_mask;
    const std::vector<int64_t> &val = in.const_val;
    std::sort(leaders.begin(), leaders.end(),
              [&](uintlen_t x, uintlen_t y) noexcept {
                return mixed_sort_key(k_bg_n_vars, mask, val, x) <
                       mixed_sort_key(k_bg_n_vars, mask, val, y);
              });
    bg_check(bg_eq(leaders, k_bg_label_order), fails);
  }

  /* 7. the fixpoint : re-run the pass on its own output ( the kept
     sites ) -- nothing changes */
  std::vector<bg_plan_t> survivor_plan{};
  for (uintlen_t s = 0; s < k_bg_plan.size(); ++s)
    if (r1.keep[s] != 0)
      survivor_plan.push_back(k_bg_plan[s]);
  const bg_inputs_t in2 = bg_build(survivor_plan, k_bg_belt_f);
  const vn_result_t<> r2 = value_number(
      k_bg_n_vars, in2.dom_tree, in2.sites_of_block, in2.site_info,
      in2.args_of_site, in2.preds_of_site, in2.const_mask, in2.const_val);
  bg_check(r2.hits == uintlen_t(0), fails);
  bool all_kept = true;
  for (uintlen_t s = 0; s < survivor_plan.size(); ++s)
    all_kept = all_kept && r2.keep[s] != 0;
  bg_check(all_kept, fails);
  bool all_none = true;
  for (uintlen_t v = 0; v < k_bg_n_vars; ++v)
    all_none = all_none && r2.ren[v] == none_v;
  bg_check(all_none, fails);
  bg_check(bg_labels_of(survivor_plan, r2.keep) ==
               bg_labels_of(k_bg_plan, r1.keep),
           fails);

  /* 8. the pure double-run : same inputs , same bytes out */
  const vn_result_t<> r1b = value_number(
      k_bg_n_vars, in.dom_tree, in.sites_of_block, in.site_info,
      in.args_of_site, in.preds_of_site, in.const_mask, in.const_val);
  bg_check(r1b.ren == r1.ren, fails);
  bg_check(r1b.keep == r1.keep, fails);
  bg_check(r1b.hits == r1.hits, fails);

  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_baggage(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_baggage();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_BAGGAGE_FILE_
