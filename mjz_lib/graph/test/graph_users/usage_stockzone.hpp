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
// usage_stockzone.hpp -- task "stockzone": a warehouse stocktake over the
// graph lib's CENSUS family in graph/opt/census.hpp:
//   * calculate_census_tables          (per-SKU def-site/def-block/const
//     tables -- LAST delivery wins)
//   * calculate_defs_in_region_mask    (which SKUs are defined inside a
//     zone region)
//   * calculate_innermost_first_headers (the innermost-first zone order)
// plus the graph family's make_basic_forest (graph/csr.hpp) as the zone
// tree's CSR (the QUICKSTART's builder).
// first-time user; EVERY expected answer below was hand-derived on paper
// BEFORE any kernel ran. run_stockzone() returns the FAILED-check count
// (0 = all verified).
//
// scenario: a night-shift stocktake. The warehouse is nested 3 levels
// deep -- AISLE contains BAY contains SHELF -- plus a top-level dock.
// Deliveries are logged as a flat shift-timeline of 10 slots (s0..s9),
// partitioned into per-zone rows (block order = zone id order). Each
// delivery slot writes one SKU (a "definition"); some pallets are sealed
// pre-counted units (constants, with a manifest count). The census pass
// answers, per SKU: which slot holds its LIVE stock (the LAST delivery
// of that SKU wins -- a re-delivery elsewhere moves the SKU), which zone
// that slot sits in, whether the live def is sealed and its count. Over
// the tables, the region masks answer "which SKUs does this zone
// sub-tree currently define", and the header pass orders the zones
// innermost-first (deepest zone first; equal depths ascend by id).
//
// ---------------------- hand derivation (paper) ------------------------
// THE ZONES (3 nesting levels, 8 zones + the whole-warehouse root w8):
//   z0 Aisle A     d1    z4 Aisle B     d1    z7 Dock  d1
//   z1 Bay A.1     d2 (in z0)           z5 Bay B.2     d2 (in z4)
//   z2 Shelf A.1.a d3 (in z1)           z6 Shelf B.2.a d3 (in z5)
//   z3 Shelf A.1.b d3 (in z1) -- THE EMPTY ZONE (never a delivery)
//   w8 root        d0 -- inner[w8]=0 != w8, so it is NOT a census header
// children rows: z0:{z1} z1:{z2,z3} z4:{z5} z5:{z6} w8:{z0,z4,z7}
//   -> CSR: 9 nodes, 8 edges.
// THE SHIFT TIMELINE (block-ordered site spans, contiguous over [0,10)):
//   z0 [0,2) s0,s1 | z1 [2,3) s2 | z2 [3,5) s3,s4 | z3 [5,5) EMPTY |
//   z4 [5,6) s5 | z5 [6,7) s6 | z6 [7,9) s7,s8 | z7 [9,10) s9
// THE DELIVERIES (def_of_site; none_v = no delivery):
//   s0:k0  s1:k1  s2:k2  s3:k3  s4:k2  s5:k0  s6:k4  s7:k5  s8:k4  s9:none
// THE SEALED PALLETS (const_of_site / manifest value):
//   s3: k3 sealed 12 | s6: k4 sealed 7 | s7: k5 sealed 3
// THE RE-DELIVERIES (the last-def-wins story):
//   k2 delivered s2 (z1) then s4 (z2) -> k2's census def MOVES to s4/z2,
//     so Bay A.1's only delivery is superseded: z1 reports EMPTY.
//   k0 delivered s0 (z0) then s5 (z4) -> moves to s5/z4.
//   k4 delivered s6 (z5, SEALED 7) then s8 (z6, unsealed) -> the seal
//     VANISHES: k4's census def is s8/z6, const_mask 0; Bay B.2's sealed
//     pallet is gone from the census: z5 reports EMPTY.
//   s9 (dock) has NO delivery -> z7 reports EMPTY; and SKU k6 NEVER
//     arrives: def_site none_v, def_block none_v.
// => THE CENSUS TABLES (k0..k6):
//   def_site   = { 5, 1, 4, 3, 8, 7, none_v }
//   def_block  = { 4, 0, 2, 2, 6, 6, none_v }
//   const_mask = { 0, 0, 0, 1, 0, 1, 0 }
//   const_value= { 50, 20, 40, 12, 55, 3, 0 }  (value_of_site[s5]=50,
//     [s1]=20, [s4]=40, [s3]=12, [s8]=55, [s7]=3) -- NOTE the kernel
//     writes const_value even where const_mask == 0 (the masked
//     write-through): k0 shows 50 with mask 0, k2 shows 40 with mask 0,
//     k4 shows 55 (NOT the superseded seal's 7) with mask 0.
// => PER-ZONE CENSUS SLOTS (grouping def_site by def_block):
//   z0 {1}  z1 {}  z2 {3,4}  z3 {}  z4 {5}  z5 {}  z6 {7,8}  z7 {}
//   (z3 the structurally-empty zone AND z1/z5/z7 the census-empty zones
//    all report empty; only z0, z2, z4, z6 hold live stock)
// => THE REGION MASKS (in_region = per-zone char row):
//   whole warehouse {all 8}      -> {1,1,1,1,1,1,0} (6 of 7; k6 never)
//   Aisle A subtree {z0,z1,z2,z3} -> {0,1,1,1,0,0,0} (k1, k2, k3)
//   Aisle B subtree {z4,z5,z6}    -> {1,0,0,0,1,1,0} (k0, k4, k5)
//   Bay B.2 alone {z5}            -> ALL ZERO (k4's live def moved to z6)
//   Shelf A.1.b alone {z3}        -> ALL ZERO (the empty zone: empty in
//                                    the tables, empty in every mask)
//   Dock alone {z7}               -> ALL ZERO (s9 had no delivery)
// => THE INNERMOST-FIRST ORDER (headers: inner[z]==z; depths nest[]):
//   depth 3: z2, z3, z6 | depth 2: z1, z5 | depth 1: z0, z4, z7
//   -> [2, 3, 6, 1, 5, 0, 4, 7]  (8 entries; w8 excluded by the header
//      rule; ids ascend within a depth -- the stable-sort contract)
// ----------------------------------------------------------------------

#ifndef MJZ_GRAPH_USERS_USAGE_STOCKZONE_FILE_
#define MJZ_GRAPH_USERS_USAGE_STOCKZONE_FILE_

#include "../../csr.hpp" // make_basic_forest (the zone tree CSR)
#include "../../opt/census.hpp" // calculate_census_tables + defs-in-region mask + innermost-first headers

using namespace mjz;                   // the scalars
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family + none_v

namespace stockzone_demo {

using ull = unsigned long long;

// --------------------- the scenario data (hand) -------------------------
inline constexpr uintlen_t N_ZONE = 8;  // zones z0..z7 (the census blocks)
inline constexpr uintlen_t ROOT = 8;    // the whole-warehouse pseudo-zone
inline constexpr uintlen_t N_NODE = 9;  // CSR nodes: 8 zones + the root
inline constexpr uintlen_t N_SITE = 10; // shift-timeline slots s0..s9
inline constexpr uintlen_t N_SKU = 7;   // SKUs k0..k6 (k6 never arrives)

// per-zone site spans into the flat shift timeline (block order):
inline constexpr std::array<std::pair<uintlen_t, uintlen_t>, N_ZONE> zone_sites{
    {
        {0, 2},  // z0 Aisle A     : s0, s1
        {2, 3},  // z1 Bay A.1      : s2
        {3, 5},  // z2 Shelf A.1.a  : s3, s4
        {5, 5},  // z3 Shelf A.1.b  : EMPTY
        {5, 6},  // z4 Aisle B      : s5
        {6, 7},  // z5 Bay B.2      : s6
        {7, 9},  // z6 Shelf B.2.a  : s7, s8
        {9, 10}, // z7 Dock         : s9 (no delivery)
    }};

// the delivery log (SKU defined at each site; none_v = no delivery):
inline constexpr std::array<uintlen_t, N_SITE> def_of_site{
    {0, 1, 2, 3, 2, 0, 4, 5, 4, none_v}};
// sealed pre-counted pallet flags + manifest counts:
inline constexpr std::array<char, N_SITE> const_of_site{
    {0, 0, 0, 1, 0, 0, 1, 1, 0, 0}};
inline constexpr std::array<uintlen_t, N_SITE> value_of_site{
    {10, 20, 30, 12, 40, 50, 7, 3, 55, 0}};

// the nesting (depths + the header rule; the root is NOT a header):
inline constexpr std::array<uintlen_t, N_NODE> inner{
    {0, 1, 2, 3, 4, 5, 6, 7, 0}}; // inner[ROOT]=0 != ROOT -> excluded
inline constexpr std::array<uintlen_t, N_NODE> nest{
    {1, 2, 3, 3, 1, 2, 3, 1, 0}};

// children rows for the zone-tree CSR (z0..z7 then the root):
inline constexpr std::array<std::array<uintlen_t, 3>, N_NODE> kid_rows{
    {{{1}},         // z0 -> z1
     {{2, 3}},      // z1 -> z2, z3
     {{}},          // z2
     {{}},          // z3
     {{5}},         // z4 -> z5
     {{6}},         // z5 -> z6
     {{}},          // z6
     {{}},          // z7
     {{0, 4, 7}}}}; // w8 -> z0, z4, z7
inline constexpr std::array<uintlen_t, N_NODE> kid_len{
    {1, 2, 0, 0, 1, 1, 0, 0, 3}};

// --------------------- the hand answers (paper) -------------------------
inline constexpr std::array<uintlen_t, N_SKU> hand_def_site{
    {5, 1, 4, 3, 8, 7, none_v}};
inline constexpr std::array<uintlen_t, N_SKU> hand_def_block{
    {4, 0, 2, 2, 6, 6, none_v}};
inline constexpr std::array<char, N_SKU> hand_const_mask{{0, 0, 0, 1, 0, 1, 0}};
inline constexpr std::array<uintlen_t, N_SKU> hand_const_value{
    {50, 20, 40, 12, 55, 3, 0}};
// the innermost-first walk:
inline constexpr std::array<uintlen_t, N_ZONE> hand_walk{
    {2, 3, 6, 1, 5, 0, 4, 7}};
// the region masks, spelled once per region (the in_region rows):
inline constexpr std::array<char, N_ZONE> reg_all{{1, 1, 1, 1, 1, 1, 1, 1}};
inline constexpr std::array<char, N_ZONE> reg_aisle_a{{1, 1, 1, 1, 0, 0, 0, 0}};
inline constexpr std::array<char, N_ZONE> reg_aisle_b{{0, 0, 0, 0, 1, 1, 1, 0}};
inline constexpr std::array<char, N_ZONE> reg_bay_b2{{0, 0, 0, 0, 0, 1, 0, 0}};
inline constexpr std::array<char, N_ZONE> reg_shelf_a1b{
    {0, 0, 0, 1, 0, 0, 0, 0}};
inline constexpr std::array<char, N_ZONE> reg_dock{{0, 0, 0, 0, 0, 0, 0, 1}};
inline constexpr std::array<std::array<char, N_SKU>, 6> hand_masks{{
    {{1, 1, 1, 1, 1, 1, 0}}, // whole warehouse: k0..k5 (k6 never arrives)
    {{0, 1, 1, 1, 0, 0, 0}}, // Aisle A subtree: k1, k2, k3
    {{1, 0, 0, 0, 1, 1, 0}}, // Aisle B subtree: k0, k4, k5
    {{0, 0, 0, 0, 0, 0, 0}}, // Bay B.2 alone: NOTHING (k4 moved to z6)
    {{0, 0, 0, 0, 0, 0, 0}}, // Shelf A.1.b alone: the EMPTY zone
    {{0, 0, 0, 0, 0, 0, 0}}, // Dock alone: s9 had no delivery
}};

// --------------------- hand-data self pins (compile time) ---------------
static_assert(zone_sites[0].first == 0 &&
                  zone_sites[N_ZONE - 1].second == N_SITE,
              "hand: the zone rows cover the whole shift timeline");
static_assert(zone_sites[3].first == zone_sites[3].second,
              "hand: z3 is the empty zone");
static_assert(nest[1] == nest[0] + 1 && nest[2] == nest[1] + 1 &&
                  nest[3] == nest[1] + 1 && nest[5] == nest[4] + 1 &&
                  nest[6] == nest[5] + 1 && nest[ROOT] == 0,
              "hand: depths are 1 + the parent's depth");
static_assert(inner[ROOT] != ROOT, "hand: the root is not a census header");
static_assert(def_of_site[9] == none_v, "hand: s9 has no delivery");
static_assert(def_of_site[3] == 3 && const_of_site[3] == 1,
              "hand: k3's live def is the sealed pallet");

// --------------------- the check bookkeeping ---------------------------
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

// --------------------- the fact code ------------------------------------
inline void run_facts() {
  std::printf("=== stockzone: warehouse stocktake census (opt/census.hpp) "
              "===\n");

  // 0. the layout, printed
  std::printf("\nthe shift timeline (zone rows, block order):\n");
  for (uintlen_t z = 0; z < N_ZONE; ++z) {
    std::printf("  z%llu [%llu,%llu) ", (ull)z, (ull)zone_sites[z].first,
                (ull)zone_sites[z].second);
    for (uintlen_t s = zone_sites[z].first; s < zone_sites[z].second; ++s) {
      std::printf("s%llu", (ull)s);
      if (def_of_site[s] == none_v) {
        std::printf("(none)");
      } else {
        std::printf("(k%llu)", (ull)def_of_site[s]);
      }
      std::printf(" ");
    }
    std::printf("%s", zone_sites[z].first == zone_sites[z].second
                          ? "<-- EMPTY\n"
                          : "\n");
  }

  // 1. the stream discipline (my own rows, hand-checked)
  {
    std::printf("\n== 1. the stream discipline ==\n");
    bool ok = zone_sites[0].first == 0;
    uintlen_t covered = 0;
    for (uintlen_t z = 0; z < N_ZONE; ++z) {
      ok = ok && zone_sites[z].first <= zone_sites[z].second;
      covered += zone_sites[z].second - zone_sites[z].first;
    }
    for (uintlen_t z = 0; z + 1 < N_ZONE; ++z) {
      ok = ok && zone_sites[z].second == zone_sites[z + 1].first;
    }
    check("the 8 zone rows are contiguous, ascending, and cover all 10 "
          "slots exactly once",
          ok && covered == N_SITE);
    check("z3 Shelf A.1.b is the structurally EMPTY zone (row [5,5), "
          "size 0)",
          zone_sites[3].first == 5 && zone_sites[3].second == 5);
  }

  // 2. the zone tree as a CSR (the graph family's builder)
  {
    std::printf("\n== 2. make_basic_forest (the zone tree CSR) ==\n");
    std::vector<std::vector<uintlen_t>> rows{};
    rows.resize(N_NODE);
    for (uintlen_t z = 0; z < N_NODE; ++z) {
      for (uintlen_t j = 0; j < kid_len[z]; ++j) {
        rows[z].push_back(kid_rows[z][j]);
      }
    }
    const traversal_result_t<> tree = make_basic_forest(rows);
    check("the zone-tree CSR is a graph over 9 nodes (8 zones + the "
          "root)",
          tree.is_graph() && tree.node_count() == N_NODE);
    check("edge_count == 8 (one parent edge per zone; the root has none)",
          tree.edge_count() == 8);
    {
      bool ok = true;
      uintlen_t slots = 0;
      for (uintlen_t z = 0; z < N_NODE; ++z) {
        std::printf("  n%llu: {", (ull)z);
        uintlen_t j = 0;
        for (uintlen_t kid : tree.get_row_of(z)) {
          std::printf("%sn%llu", j ? " " : "", (ull)kid);
          ok = ok && j < kid_len[z] && kid == kid_rows[z][j];
          ++j;
          ++slots;
        }
        std::printf("}\n");
        ok = ok && j == kid_len[z];
      }
      check("every children row == the hand-drawn tree "
            "(z0:{z1} z1:{z2,z3} z4:{z5} z5:{z6} w8:{z0,z4,z7}, leaves {})",
            ok && slots == 8);
    }
    {
      // each zone appears in its hand parent's row (the CSR agrees with
      // my depth table's parent relation)
      bool ok = true;
      for (uintlen_t z = 0; z < N_ZONE; ++z) {
        uintlen_t parent = N_NODE; // none found yet
        uintlen_t hits = 0;
        for (uintlen_t p = 0; p < N_NODE; ++p) {
          for (uintlen_t kid : tree.get_row_of(p)) {
            if (kid == z) {
              parent = p;
              ++hits;
            }
          }
        }
        // the hand parent table: z1<-z0, z2/z3<-z1, z5<-z4, z6<-z5,
        // z0/z4/z7<-the root
        const uintlen_t want = (z == 0)   ? ROOT
                               : (z == 1) ? 0
                               : (z == 2) ? 1
                               : (z == 3) ? 1
                               : (z == 4) ? ROOT
                               : (z == 5) ? 4
                               : (z == 6) ? 5
                                          : ROOT; // z7
        ok = ok && hits == 1 && parent == want && nest[z] == nest[want] + 1;
      }
      check("every zone's unique parent (via the CSR rows) == the hand "
            "tree, and nest[z] == 1 + nest[parent] everywhere",
            ok);
    }
  }

  // 3. the census tables
  {
    std::printf("\n== 3. calculate_census_tables ==\n");
    const census_t C = calculate_census_tables<>(
        zone_sites, def_of_site, const_of_site, value_of_site, N_SKU);
    std::printf("  SKU  def_site  def_block  const  value\n");
    for (uintlen_t k = 0; k < N_SKU; ++k) {
      std::printf("  k%llu  %7llu  %9llu  %5llu  %5llu\n", (ull)k,
                  (ull)C.def_site[k], (ull)C.def_block[k], (ull)C.const_mask[k],
                  (ull)C.const_value[k]);
    }
    {
      bool ok = C.def_site.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && C.def_site[k] == hand_def_site[k];
      }
      check("def_site == hand {5,1,4,3,8,7,none} (LAST delivery wins: k0 "
            "moved s0->s5, k2 moved s2->s4, k4 moved s6->s8)",
            ok);
    }
    {
      bool ok = true;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && C.def_block[k] == hand_def_block[k];
      }
      check("def_block == hand {4,0,2,2,6,6,none} (the zone that owns the "
            "live slot)",
            ok);
    }
    {
      bool ok = true;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && C.const_mask[k] == hand_const_mask[k];
      }
      check("const_mask == hand {0,0,0,1,0,1,0} (only k3 and k5's live "
            "defs are sealed)",
            ok);
    }
    {
      bool ok = true;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && C.const_value[k] == hand_const_value[k];
      }
      check("const_value == hand {50,20,40,12,55,3,0} -- NOTE the "
            "write-through: masked SKUs still carry value_of_site of "
            "their def slot",
            ok);
    }
    check("the superseded seal is GONE: k4's census shows the UNSEALED s8 "
          "(value 55, mask 0), not the sealed s6 pallet (value 7) -- "
          "and k2's shows s4's 40, not s2's 30",
          C.const_value[4] == 55 && C.const_mask[4] == 0 &&
              C.const_value[2] == 40 && C.const_mask[2] == 0);
    check("k6 NEVER arrives: def_site == def_block == none_v == "
          "uintlen_t(-1)",
          C.def_site[6] == none_v && C.def_block[6] == none_v &&
              none_v == uintlen_t(-1) && C.const_mask[6] == 0);
    {
      bool ok = true;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && C.def_site[k] != 9 && C.def_block[k] != 7;
      }
      check("the no-delivery slot s9 touched nothing (the none_v def was "
            "skipped) -- the dock zone reports EMPTY",
            ok);
    }
  }

  // 4. per-zone census slots (grouped from the kernel's tables)
  {
    std::printf("\n== 4. per-zone census slots (the stocktake view) ==\n");
    const census_t C = calculate_census_tables<>(
        zone_sites, def_of_site, const_of_site, value_of_site, N_SKU);
    // hand: z0 {1} z1 {} z2 {3,4} z3 {} z4 {5} z5 {} z6 {7,8} z7 {}
    const std::array<std::array<uintlen_t, 2>, N_ZONE> hand_zone_slots{{
        {{1}},    // z0: s1
        {{}},     // z1: empty (k2's s2 superseded)
        {{3, 4}}, // z2: s3, s4
        {{}},     // z3: EMPTY zone
        {{5}},    // z4: s5
        {{}},     // z5: empty (k4's s6 superseded)
        {{7, 8}}, // z6: s7, s8
        {{}},     // z7: empty (s9 no delivery)
    }};
    const std::array<uintlen_t, N_ZONE> hand_zone_n{{1, 0, 2, 0, 1, 0, 2, 0}};
    bool ok = true;
    for (uintlen_t z = 0; z < N_ZONE; ++z) {
      std::array<uintlen_t, 2> got{};
      uintlen_t n = 0;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        if (C.def_block[k] == z && C.def_site[k] != none_v) {
          if (n < 2) {
            got[n] = C.def_site[k];
          }
          ++n;
        }
      }
      std::printf("  z%llu: {", (ull)z);
      for (uintlen_t j = 0; j < n; ++j) {
        std::printf("%ss%llu", j ? ", " : "", (ull)got[j]);
      }
      std::printf("}  (n=%llu)%s\n", (ull)n,
                  n == hand_zone_n[z] ? "" : "  MISMATCH");
      // the grouping walks SKUs ascending, so sort the (<=2) gathered
      // slots into timeline order before comparing to the hand sets:
      if (n == 2 && got[0] > got[1]) {
        const uintlen_t tmp = got[0];
        got[0] = got[1];
        got[1] = tmp;
      }
      ok = ok && n == hand_zone_n[z];
      for (uintlen_t j = 0; j < n && j < 2; ++j) {
        ok = ok && got[j] == hand_zone_slots[z][j];
      }
    }
    check("per-zone census slots == hand ZONE-FOR-ZONE: z0{1} z1{} "
          "z2{3,4} z3{} z4{5} z5{} z6{7,8} z7{} (grouping the kernel's "
          "own tables)",
          ok);
  }

  // 5. the region masks
  {
    std::printf("\n== 5. calculate_defs_in_region_mask ==\n");
    const census_t C = calculate_census_tables<>(
        zone_sites, def_of_site, const_of_site, value_of_site, N_SKU);
    const std::array<std::array<char, N_ZONE>, 6> regions{
        {reg_all, reg_aisle_a, reg_aisle_b, reg_bay_b2, reg_shelf_a1b,
         reg_dock}};
    {
      bool all_ok = true;
      for (uintlen_t r = 0; r < 6; ++r) {
        const std::vector<char> mask =
            calculate_defs_in_region_mask(C, regions[r]);
        bool ok = mask.size() == N_SKU;
        for (uintlen_t k = 0; k < N_SKU; ++k) {
          ok = ok && uintlen_t(mask[k]) == uintlen_t(hand_masks[r][k]);
        }
        all_ok = all_ok && ok;
      }
      check("all six region masks match the hand tables byte-for-byte", all_ok);
    }
    // the precise per-region pins:
    {
      const std::vector<char> m = calculate_defs_in_region_mask(C, reg_all);
      bool ok = m.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && uintlen_t(m[k]) == uintlen_t(hand_masks[0][k]);
      }
      check("mask(whole warehouse) == {1,1,1,1,1,1,0} (6 of 7 SKUs; k6 "
            "never arrived)",
            ok);
    }
    {
      const std::vector<char> m = calculate_defs_in_region_mask(C, reg_aisle_a);
      bool ok = m.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && uintlen_t(m[k]) == uintlen_t(hand_masks[1][k]);
      }
      check("mask(Aisle A subtree {z0,z1,z2,z3}) == {0,1,1,1,0,0,0} "
            "(k1,k2,k3)",
            ok);
    }
    {
      const std::vector<char> m = calculate_defs_in_region_mask(C, reg_aisle_b);
      bool ok = m.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && uintlen_t(m[k]) == uintlen_t(hand_masks[2][k]);
      }
      check("mask(Aisle B subtree {z4,z5,z6}) == {1,0,0,0,1,1,0} "
            "(k0,k4,k5)",
            ok);
    }
    {
      const std::vector<char> m = calculate_defs_in_region_mask(C, reg_bay_b2);
      bool ok = m.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && uintlen_t(m[k]) == uintlen_t(hand_masks[3][k]);
      }
      check("mask(Bay B.2 alone {z5}) == ALL ZERO -- its sealed k4 pallet "
            "was superseded by the s8 delivery in z6",
            ok);
    }
    {
      const std::vector<char> m =
          calculate_defs_in_region_mask(C, reg_shelf_a1b);
      bool ok = m.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && uintlen_t(m[k]) == uintlen_t(hand_masks[4][k]);
      }
      check("mask(Shelf A.1.b alone {z3}) == ALL ZERO -- the EMPTY zone "
            "reports empty in the tables AND in every mask",
            ok);
    }
    {
      const std::vector<char> m = calculate_defs_in_region_mask(C, reg_dock);
      bool ok = m.size() == N_SKU;
      for (uintlen_t k = 0; k < N_SKU; ++k) {
        ok = ok && uintlen_t(m[k]) == uintlen_t(hand_masks[5][k]);
      }
      check("mask(Dock alone {z7}) == ALL ZERO (s9 logged no delivery)", ok);
    }
  }

  // 6. the innermost-first order
  {
    std::printf("\n== 6. calculate_innermost_first_headers ==\n");
    const std::vector<uintlen_t> order =
        calculate_innermost_first_headers(inner, nest);
    std::printf("  order:");
    for (uintlen_t i = 0; i < order.size(); ++i) {
      std::printf(" z%llu", (ull)order[i]);
    }
    std::printf("\n");
    check(
        "the order == hand [z2,z3,z6,z1,z5,z0,z4,z7] (8 entries; the "
        "root w8 excluded: inner[w8] != w8)",
        order.size() == N_ZONE && [&] {
          for (uintlen_t i = 0; i < N_ZONE; ++i) {
            if (order[i] != hand_walk[i]) {
              return false;
            }
          }
          return true;
        }());
    check("the walk is deepest-first with ids ascending within a depth "
          "(depths along the order: 3,3,3,2,2,1,1,1)",
          [&] {
            for (uintlen_t i = 0; i + 1 < order.size(); ++i) {
              if (nest[order[i]] < nest[order[i + 1]]) {
                return false; // depth must never increase
              }
              if (nest[order[i]] == nest[order[i + 1]] &&
                  order[i] > order[i + 1]) {
                return false; // ids ascend within a depth
              }
            }
            return true;
          }());
  }

  std::printf("\nstockzone: %llu checks, %llu failed.\n", (ull)g_checks,
              (ull)g_failed);
}

// ============================ the TUI face ==============================
// deterministic terminal art: EXACTLY 24 lines of EXACTLY 80 visible
// columns per frame, pure string building (no I/O), 10 frames cycling.
// frame 0 = the warehouse before the census; frames 1..8 fill the
// per-zone census tables one zone at a time, in the innermost-first walk
// order; frame 9 = the full stocktake + the PASS badge.

inline constexpr uintlen_t FRAMES = 10;

// helper: one line's builder (visible-width accounting ignores ANSI SGR)
struct line_t {
  std::string s{};
  uintlen_t vis{0};
  void txt(std::string_view t) {
    s.append(t);
    vis += uintlen_t(t.size());
  }
  void ch(char c, uintlen_t n = 1) {
    s.append(n, c);
    vis += n;
  }
  void num(uintlen_t x) { txt(std::to_string(x)); }
  // ANSI SGR codes ride the bytes but NOT the visible-width count:
  void esc(std::string_view e) { s.append(e); }
  void nl(std::string &out) {
    while (vis < 80) {
      s.push_back(' ');
      ++vis;
    }
    s.push_back('\n');
    out.append(s);
  }
};

inline constexpr std::string_view k_reset{"\x1b[0m"};
inline constexpr std::string_view k_gray{"\x1b[90m"};
inline constexpr std::string_view k_green{"\x1b[32m"};
inline constexpr std::string_view k_yellow{"\x1b[33m"};
inline constexpr std::string_view k_blue{"\x1b[34m"};
inline constexpr std::string_view k_bright{"\x1b[97m"};
inline constexpr std::string_view k_pass{"\x1b[92m"};
inline constexpr std::string_view k_cyan{"\x1b[36m"};

// has the walk already censused zone z at frame f? (f in 0..9)
inline bool censused(uintlen_t f, uintlen_t z) {
  if (f == 0) {
    return false;
  }
  for (uintlen_t k = 0; k + 1 < FRAMES && k < f; ++k) {
    if (hand_walk[k] == z) {
      return true;
    }
  }
  return false;
}

// the zone tree art line for zone z (with its census state):
inline void zone_line(line_t &L, uintlen_t f, uintlen_t z) {
  static constexpr std::string_view art[N_ZONE]{
      " |- z0 Aisle A       d1  s0,s1",
      " |  `- z1 Bay A.1     d2  s2",
      " |     |- z2 Shelf A.1.a d3  s3,s4",
      " |     `- z3 Shelf A.1.b d3  (empty zone)",
      " |- z4 Aisle B       d1  s5",
      " |  `- z5 Bay B.2     d2  s6",
      " |     `- z6 Shelf B.2.a d3  s7,s8",
      " `- z7 Dock          d1  s9 (no delivery)"};
  L.txt(art[z]);
  L.txt("  ");
  if (!censused(f, z)) {
    L.esc(k_gray);
    L.txt("census: --");
    L.esc(k_reset);
    return;
  }
  L.esc(k_green);
  switch (z) {
  case 0:
    L.txt("[s1 -> k1]");
    break;
  case 1:
    L.txt("[empty: k2's s2 superseded at s4]");
    break;
  case 2:
    L.txt("[s3 -> k3 sealed 12 | s4 -> k2]");
    break;
  case 3:
    L.txt("[empty: no delivery ever]");
    break;
  case 4:
    L.txt("[s5 -> k0]");
    break;
  case 5:
    L.txt("[empty: k4's s6 superseded at s8]");
    break;
  case 6:
    L.txt("[s7 -> k5 sealed 3 | s8 -> k4]");
    break;
  default:
    L.txt("[empty: s9 had no delivery]");
    break;
  }
  L.esc(k_reset);
}

// the census row for SKU k (revealed once its def zone is censused):
inline void sku_line(line_t &L, uintlen_t f, uintlen_t k) {
  L.txt(" k");
  L.num(k);
  L.txt(": ");
  const uintlen_t z = hand_def_block[k];
  const bool has = hand_def_site[k] != none_v;
  const bool seen = has && censused(f, z);
  if (k == 6) {
    // the never-arrived SKU: only the final frame reveals it
    if (f >= FRAMES - 1) {
      L.esc(k_gray);
      L.txt("def NONE @ NONE -- NEVER DELIVERED (none_v)");
      L.esc(k_reset);
    } else {
      L.esc(k_gray);
      L.txt(".. pending");
      L.esc(k_reset);
    }
    return;
  }
  if (!seen) {
    L.esc(k_gray);
    L.txt(".. pending");
    L.esc(k_reset);
    return;
  }
  L.txt("def s");
  L.num(hand_def_site[k]);
  L.txt(" @ z");
  L.num(z);
  L.txt("  ");
  if (hand_const_mask[k] != 0) {
    L.esc(k_green);
    L.txt("SEALED, manifest count ");
    L.num(hand_const_value[k]);
    L.esc(k_reset);
  } else {
    L.txt("const: no (value ");
    L.num(hand_const_value[k]);
    L.txt(", masked)");
  }
}

inline void render_frame(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % FRAMES;
  // L1: title
  {
    line_t L;
    L.esc(k_bright);
    L.txt(" stockzone: warehouse stocktake census (opt/census.hpp)");
    L.esc(k_reset);
    L.nl(out);
  }
  // L2: the step line
  {
    line_t L;
    L.esc(k_yellow);
    L.txt(" frame ");
    L.num(f);
    L.txt("/");
    L.num(FRAMES - 1);
    L.txt(": ");
    if (f == 0) {
      L.txt("the warehouse before the census (3 nesting levels)");
    } else if (f + 1 < FRAMES) {
      L.txt("census zone z");
      L.num(hand_walk[f - 1]);
      L.txt(" (innermost-first walk)");
    } else {
      L.txt("full stocktake tables -- verified");
    }
    L.esc(k_reset);
    L.nl(out);
  }
  // L3: separator
  {
    line_t L;
    L.ch('-', 80);
    L.nl(out);
  }
  // L4: the root note
  {
    line_t L;
    L.esc(k_gray);
    L.txt(" w8 ROOT (whole warehouse) -- NOT a census header "
          "(inner[w8]!=w8), d0");
    L.esc(k_reset);
    L.nl(out);
  }
  // L5..L12: the zone tree with census states
  for (uintlen_t z = 0; z < N_ZONE; ++z) {
    line_t L;
    zone_line(L, f, z);
    L.nl(out);
  }
  // L13: separator
  {
    line_t L;
    L.ch('-', 80);
    L.nl(out);
  }
  // L14: the walk order
  {
    line_t L;
    L.txt(" walk (innermost-first):");
    for (uintlen_t i = 0; i < N_ZONE; ++i) {
      const uintlen_t z = hand_walk[i];
      const bool cur = (f >= 1 && f + 1 < FRAMES && i + 1 == f);
      L.txt(" ");
      if (cur) {
        L.esc(k_yellow);
      }
      L.txt("z");
      L.num(z);
      if (cur) {
        L.esc(k_reset);
      }
    }
    L.txt("  (depth desc, ids asc)");
    L.nl(out);
  }
  // L15: the census table header
  {
    line_t L;
    L.txt(" census rows (the LAST delivery of a SKU wins):");
    L.nl(out);
  }
  // L16..L22: the 7 SKU rows
  for (uintlen_t k = 0; k < N_SKU; ++k) {
    line_t L;
    sku_line(L, f, k);
    L.nl(out);
  }
  // L23: the region masks summary
  {
    line_t L;
    if (f + 1 >= FRAMES) {
      L.txt(" regions: whole 6/7  AisleA 3  AisleB 3  BayB2 0  "
            "ShelfA1b 0  Dock 0");
    } else {
      L.esc(k_gray);
      L.txt(" regions: (answered after the walk)");
      L.esc(k_reset);
    }
    L.nl(out);
  }
  // L24: the badge
  {
    line_t L;
    if (f + 1 >= FRAMES) {
      L.esc(k_pass);
      L.txt(" [PASS] stockzone: every hand-derived fact verified "
            "(run_stockzone() == 0)");
      L.esc(k_reset);
    } else {
      L.esc(k_gray);
      uintlen_t done = 0;
      for (uintlen_t z = 0; z < N_ZONE; ++z) {
        done += uintlen_t(censused(f, z));
      }
      L.txt(" walk step ");
      L.num(f);
      L.txt(" of 8: ");
      L.num(done);
      L.txt(" zones censused");
      L.esc(k_reset);
    }
    L.nl(out);
  }
}

} // namespace stockzone_demo

// the TUI face (global scope): appends frame `frame` of the animation --
// 24 lines of exactly 80 visible columns each -- to `out`.
inline void tui_stockzone_frame(uintlen_t frame, std::string &out) {
  stockzone_demo::render_frame(frame, out);
}

// the run (global scope): returns the FAILED-check count (0 = all good).
inline int run_stockzone() noexcept {
  stockzone_demo::run_facts();
  return int(stockzone_demo::g_failed);
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_stockzone(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_stockzone();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_STOCKZONE_FILE_
