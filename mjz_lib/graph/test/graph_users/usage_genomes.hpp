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
#ifndef MJZ_GRAPH_USERS_USAGE_GENOMES_FILE_
#define MJZ_GRAPH_USERS_USAGE_GENOMES_FILE_

// TASK "genomes" -- the bijective.hpp family, told as a genomics lab story.
//
// SCENARIO: two genome assemblies of the same species order the same 9
// contigs differently. The lab needs (a) the reorder map "assembly A index
// -> assembly B index", (b) its inverse, (c) the round-trip proof, and
// (d) the fixed points. Every expected fact below was derived BY HAND from
// the two raw contig lists BEFORE any kernel call; the code then checks the
// library's answers against this derivation, position for position, and
// run_genomes() returns the number of FAILED checks (0 = all verified).
//
// THE RAW DATA (fixed, no randomness anywhere):
//   reference catalog (alphabetical):  chr1 chr2 chr3 chr4 chr6 chr9 chrM chrX
//   chrY catalog rank:                       0    1    2    3    4    5    6 7
//   8 assembly A (A position -> contig): chr4 chr1 chrM chr9 chr2 chrX chr3
//   chrY chr6
//     a_rank[i] (catalog rank):          3    0    6    5    1    7    2    8 4
//   assembly B is A after exactly three moves (documented precisely):
//     move 1 (block swap): the 2-contig run at A positions [1,2] (chr1,chrM)
//                          trades places with the 2-contig run at positions
//                          [5,6] (chrX,chr3)
//                          -> chr4 chrX chr3 chr9 chr2 chr1 chrM chrY chr6
//     move 2 (block swap): the 1-contig run at position [0] (chr4) trades with
//                          the 1-contig run at position [7] (chrY)
//                          -> chrY chrX chr3 chr9 chr2 chr1 chrM chr4 chr6
//     move 3 (reversal):   the 3-contig run at positions [3,4,5]
//                          (chr9,chr2,chr1) is reversed to (chr1,chr2,chr9)
//                          -> B = chrY chrX chr3 chr1 chr2 chr9 chrM chr4 chr6
//   assembly B (B position -> contig): chrY chrX chr3 chr1 chr2 chr9 chrM chr4
//   chr6
//     b_rank[j] (catalog rank):          8    7    2    0    1    5    6    3 4
//
// HAND DERIVATIONS (paper first, kernels second):
// D1. pos_in_b[r] := the B position holding catalog rank r (an argsort of
//     b_rank over positions). Reading b_rank position by position:
//     rank 0 sits at B[3], 1 at B[4], 2 at B[2], 3 at B[7], 4 at B[8],
//     5 at B[5], 6 at B[6], 7 at B[1], 8 at B[0]
//         pos_in_b = [3,4,2,7,8,5,6,1,0]
//     (so b_rank[pos_in_b[r]] == r for every r -- checked on paper).
// D2. THE REORDER MAP perm[i] := the B position of A's i-th contig, i.e.
//     pos_in_b[a_rank[i]]:
//       chr4 (rank 3) -> 7, chr1 (0) -> 3, chrM (6) -> 6, chr9 (5) -> 5,
//       chr2 (1) -> 4, chrX (7) -> 1, chr3 (2) -> 2, chrY (8) -> 0,
//       chr6 (4) -> 8
//         perm = [7,3,6,5,4,1,2,0,8]
// D3. THE INVERSE inv[j] := the A index of the contig at B position j:
//     B[0]=chrY=A[7], B[1]=chrX=A[5], B[2]=chr3=A[6], B[3]=chr1=A[1],
//     B[4]=chr2=A[4], B[5]=chr9=A[3], B[6]=chrM=A[2], B[7]=chr4=A[0],
//     B[8]=chr6=A[8]
//         inv = [7,5,6,1,4,3,2,0,8]
// D4. ROUND TRIP (every position, checked by hand):
//     inv[perm[i]] == i for i = 0..8  (7->0? inv[7]=0 yes; 3->inv[3]=1 yes;
//     6->inv[6]=2; 5->inv[5]=3; 4->inv[4]=4; 1->inv[1]=5; 2->inv[2]=6;
//     0->inv[0]=7; 8->inv[8]=8)  and  perm[inv[j]] == j for j = 0..8
//     (perm[7]=0, perm[5]=1, perm[6]=2, perm[1]=3, perm[4]=4, perm[3]=5,
//     perm[2]=6, perm[0]=7, perm[8]=8).  Both compositions are the identity.
// D5. FIXED POINTS: perm[i]==i exactly at i=4 (chr2) and i=8 (chr6) -- two
//     contigs that never moved. A permutation and its inverse share the
//     fixed-point set, so inv must have the same two.
// D6. NAME LEVEL: gathering A through inv rebuilds B (A[inv[j]] == B[j]);
//     the inverse-twin face must do the same through perm; and gathering B
//     through perm rebuilds A (B[perm[i]] == A[i]) -- the round-trip proof
//     at the contig-name level.
// D7. The argsort of perm itself (all 9 keys distinct, no ties) equals inv.
// D8. The in-place cycle-chase twin applied to (a COPY of) perm and (a COPY
//     of) the B list turns the copy of B back into A and REWRITES the map
//     copy to the identity. ALGO.md documents this map-destroying contract;
//     the shipped header's requires/comments do NOT (a real trap -- the
//     demo copies the map first and pins the destruction afterwards).
// D9. SANITY: bijective.hpp exposes no bijection predicate at all (honest
//     gap, recorded in the report). The nearest sanity face the family
//     reaches is the CSR's is_graph() on the permutation viewed as a
//     functional graph (row i = {perm[i]}): 9 nodes, 9 edges, every target
//     in range -> is_graph() must answer true. The bijection itself is
//     verified by hand below (every value 0..8 seen exactly once in perm).
//
// THE TUI FACE: tui_genomes_frame() appends 24 lines x 80 visible columns:
// two horizontal contig tracks (A on top, B below); frame 0 is the starting
// picture, frames 1..9 draw the crossing line of one more contig (in A
// order, colored per contig), frame 10 shows all crossings drawn plus the
// PASS badge. 11 frames total, cycling via frame % 11; a pure function of
// `frame` (fixed data, no I/O inside).
//
// Include paths from THIS seat are true relative paths (no -I flags needed):
#include "../../bijective.hpp" // the bijection belt (argsort/gather/cycle-chase)
#include "../../csr.hpp"       // make_basic_forest + is_graph: the sanity face
#include "../../opt/base.hpp"  // FIRST WALL (recorded honestly): the
                               // QUICKSTART preamble's third line
                               // (`using namespace mjz::graph_ns::opt_ns;`)
                               // fails to compile until SOME opt header has
                               // declared opt_ns: "error: 'opt_ns' is not a
                               // namespace-name". The smallest fix is this
                               // lightweight substrate header.

using namespace mjz;                   // the scalars (uintlen_t ...)
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (the full preamble)

namespace genomes_lab {

// ---------------------------------------------------------------------------
// the fixed scenario data (everything hand-derived in the banner above)
// ---------------------------------------------------------------------------
inline constexpr uintlen_t k_n = 9;

inline constexpr const char *k_catalog[k_n] = {
    "chr1", "chr2", "chr3", "chr4", "chr6", "chr9", "chrM", "chrX", "chrY"};
inline constexpr const char *k_a_names[k_n] = {
    "chr4", "chr1", "chrM", "chr9", "chr2", "chrX", "chr3", "chrY", "chr6"};
inline constexpr const char *k_b_names[k_n] = {
    "chrY", "chrX", "chr3", "chr1", "chr2", "chr9", "chrM", "chr4", "chr6"};
inline constexpr uintlen_t k_a_rank[k_n] = {3, 0, 6, 5, 1, 7, 2, 8, 4};
inline constexpr uintlen_t k_b_rank[k_n] = {8, 7, 2, 0, 1, 5, 6, 3, 4};
inline constexpr uintlen_t k_pos_in_b[k_n] = {3, 4, 2, 7, 8, 5, 6, 1, 0};
inline constexpr uintlen_t k_perm[k_n] = {7, 3, 6, 5, 4, 1, 2, 0, 8};
inline constexpr uintlen_t k_inv[k_n] = {7, 5, 6, 1, 4, 3, 2, 0, 8};

// the lab's own name -> catalog-rank lookup (a plain scan, user code -- the
// reorder kernels take index maps, not name maps, so the lab keys the raw
// name lists by catalog rank first).
inline uintlen_t k_catalog_rank_of(const char *name) noexcept {
  for (uintlen_t r = 0; r < k_n; ++r) {
    uintlen_t i = 0;
    while (name[i] != '\0' && k_catalog[r][i] == name[i])
      ++i;
    if (name[i] == '\0' && k_catalog[r][i] == '\0')
      return r;
  }
  return uintlen_t(-1);
}

// ---------------------------------------------------------------------------
// tiny deterministic string helpers for the TUI (no printf-family, no locale)
// ---------------------------------------------------------------------------
inline void append_uint(std::string &s, uintlen_t v) noexcept {
  if (v == 0) {
    s += '0';
    return;
  }
  char buf[24];
  int n = 0;
  while (v > 0 && n < 24) {
    buf[unsigned(n)] = char('0' + int(v % uintlen_t(10)));
    v /= uintlen_t(10);
    ++n;
  }
  while (n > 0)
    s += buf[unsigned(--n)];
}

// ---------------------------------------------------------------------------
// the TUI face: a 24x80 character canvas with per-cell colors
// ---------------------------------------------------------------------------
inline constexpr int k_rows = 24;
inline constexpr int k_cols = 80;
inline constexpr int k_frames = 11; // 0 start, 1..9 crossings, 10 final+PASS
inline constexpr int k_track_row_a = 4;
inline constexpr int k_track_row_b = 16;
inline constexpr int k_cross_top = 5;
inline constexpr int k_cross_bot = 15;
inline constexpr const char *k_palette[k_n] = {
    "\x1b[91m", "\x1b[92m", "\x1b[93m", "\x1b[94m", "\x1b[95m",
    "\x1b[96m", "\x1b[31m", "\x1b[32m", "\x1b[33m"};

struct canvas_t {
  char ch[k_rows][k_cols];
  int ink[k_rows][k_cols]; // -1 default color, else a palette index

  canvas_t() noexcept { clear(); }
  void clear() noexcept {
    for (int r = 0; r < k_rows; ++r)
      for (int c = 0; c < k_cols; ++c) {
        ch[r][c] = ' ';
        ink[r][c] = -1;
      }
  }
  void plot(int r, int c, char glyph, int color_id) noexcept {
    if (r < 0 || r >= k_rows || c < 0 || c >= k_cols)
      return;
    ch[r][c] = glyph;
    ink[r][c] = color_id;
  }
  void put(int r, int c, const char *s, int color_id) noexcept {
    for (int i = 0; s[i] != '\0'; ++i)
      plot(r, c + i, s[i], color_id);
  }
  void put(int r, int c, const std::string &s, int color_id) noexcept {
    for (std::size_t i = 0; i < s.size(); ++i)
      plot(r, c + int(i), s[i], color_id);
  }
};

// the per-contig crossing line, from A cell i (top track) to its B home
// (bottom track). Column-stepped so shallow diagonals look like diagonals.
inline void draw_crossing(canvas_t &cv, int i) noexcept {
  const int ca = 4 + 8 * i + 2;                         // center of A cell i
  const int cb = 4 + 8 * int(k_perm[uintlen_t(i)]) + 2; // its B home cell
  const int dr = k_cross_bot - k_cross_top;             // 10 rows of travel
  const int dc = cb - ca;
  if (dc == 0) { // a fixed point rides a straight vertical line
    for (int r = k_cross_top; r <= k_cross_bot; ++r)
      cv.plot(r, ca, '|', i);
    return;
  }
  const int steps = dc > 0 ? dc : -dc;
  const char glyph = dc > 0 ? '\\' : '/';
  for (int k = 0; k <= steps; ++k) {
    const int c = ca + (dc > 0 ? k : -k);
    const int r = k_cross_top + (2 * k * dr + steps) / (2 * steps);
    cv.plot(r, c, glyph, i);
  }
}

inline void tui_genomes_frame_impl(uintlen_t frame, std::string &out) {
  const int f = int(frame % uintlen_t(k_frames));
  canvas_t cv;
  cv.put(0, 1,
         "TASK genomes: the contig reorder map between two assemblies"
         " (bijective.hpp)",
         -1);
  cv.put(1, 1,
         "9 contigs; assembly A on top, B below; one crossing line per"
         " contig",
         -1);
  {
    std::string s = "frame ";
    append_uint(s, uintlen_t(f));
    s += "/";
    append_uint(s, uintlen_t(k_frames));
    cv.put(1, 69, s, -1);
  }
  cv.put(2, 1,
         "moves A->B: swap [1,2]<->[5,6]; swap [0]<->[7]; reverse"
         " run [3,4,5]",
         -1);
  // the two contig tracks: cell i at column 4+8i ("[chrX]" = 6 chars)
  cv.put(k_track_row_a, 0, "A:", -1);
  cv.put(k_track_row_b, 0, "B:", -1);
  for (uintlen_t i = 0; i < k_n; ++i) {
    std::string cell = "[";
    cell += k_a_names[i];
    cell += "]";
    cv.put(k_track_row_a, 4 + 8 * int(i), cell,
           int(i)); // A cell i is contig i's color
    std::string cellb = "[";
    cellb += k_b_names[i];
    cellb += "]";
    cv.put(k_track_row_b, 4 + 8 * int(i), cellb,
           int(k_inv[i])); // B cell j wears the color of the contig living
  } // there (A index k_inv[j])
  // the crossings: frame k has drawn contigs 0..k-1 (frames 1..9), frame 10
  // shows all nine.
  const int drawn = f < 9 ? f : 9;
  for (int i = 0; i < drawn; ++i)
    draw_crossing(cv, i);
  // status rows
  if (f == 0) {
    cv.put(18, 1,
           "START: two assemblies of the same species; the reorder map"
           " is unknown.",
           -1);
    cv.put(19, 1,
           "the walk: one crossing line per contig, in A order, nine"
           " steps.",
           -1);
  } else if (f < 10) {
    const int i = f - 1;
    std::string s = "step ";
    append_uint(s, uintlen_t(f));
    s += "/9: contig ";
    s += k_a_names[uintlen_t(i)];
    s += " rides A#";
    append_uint(s, uintlen_t(i));
    s += " -> B#";
    append_uint(s, k_perm[uintlen_t(i)]);
    if (k_perm[uintlen_t(i)] == uintlen_t(i))
      s += "  (fixed point: it never moved)";
    cv.put(18, 1, s, int(i));
    cv.put(19, 1, "crossings drawn: ", -1);
    std::string s2;
    append_uint(s2, uintlen_t(f));
    s2 += "/9 | fixed points drawn so far: ";
    append_uint(s2, uintlen_t((i >= 4 ? 1 : 0) + (i >= 8 ? 1 : 0)));
    cv.put(19, 18, s2, -1);
  } else {
    cv.put(18, 1,
           "ALL 9 CROSSINGS DRAWN; the reorder map == the hand"
           " derivation everywhere.",
           -1);
    cv.put(19, 1,
           "round-trip: perm o inverse == identity at all 9"
           " positions.",
           -1);
  }
  std::string perm_line = "perm A->B : ";
  std::string inv_line = "inverse   : ";
  for (uintlen_t i = 0; i < k_n; ++i) {
    append_uint(perm_line, k_perm[i]);
    append_uint(inv_line, k_inv[i]);
    if (i + 1 < k_n) {
      perm_line += ' ';
      inv_line += ' ';
    }
  }
  cv.put(20, 1, perm_line, -1);
  cv.put(21, 1, inv_line, -1);
  cv.put(21, 46, "(apply both: identity)", -1);
  if (f == 10) {
    cv.put(22, 1, "VERIFIED: map + inverse + round-trip + fixed points {4,8}",
           -1);
    cv.put(22, 69, "[ PASS ]", 1); // palette 1 = bright green
  } else {
    std::string s = "verification pending -- frame ";
    append_uint(s, uintlen_t(f));
    s += "/";
    append_uint(s, uintlen_t(k_frames));
    cv.put(22, 1, s, -1);
  }
  cv.put(23, 1, "mjz_lib graph/bijective.hpp | 11 frames x 24x80 | fixed data",
         -1);
  // emit: exactly 24 lines of exactly 80 visible chars, colors by SGR runs
  for (int r = 0; r < k_rows; ++r) {
    int cur = -2;
    for (int c = 0; c < k_cols; ++c) {
      const int col = cv.ink[r][c];
      if (col != cur) {
        out += (col < 0) ? std::string("\x1b[0m") : std::string(k_palette[col]);
        cur = col;
      }
      out += cv.ch[r][c];
    }
    if (cur >= 0)
      out += "\x1b[0m";
    out += '\n';
  }
}

} // namespace genomes_lab

// APPENDS to `out` frame `frame` of the genomes animation (pure function of
// the frame; cycles every 11 frames).
inline void tui_genomes_frame(uintlen_t frame, std::string &out) {
  genomes_lab::tui_genomes_frame_impl(frame, out);
}

// ---------------------------------------------------------------------------
// THE FACT CODE. Returns the number of FAILED checks (0 = all verified).
// ---------------------------------------------------------------------------
inline int run_genomes() {
  int facts = 0, fails = 0;
  auto ck = [&](bool cond, const char *what) noexcept {
    ++facts;
    if (!cond)
      ++fails;
    std::printf("  [%s] %s\n", cond ? "PASS" : "FAIL", what);
  };
  char label[160];

  std::printf("== genomes: the assembly reorder map (graph/bijective.hpp)"
              " ==\n");

  // ---- 0. the raw lists, and the ranks derived from the catalog ----------
  const std::vector<uintlen_t> a_rank(genomes_lab::k_a_rank,
                                      genomes_lab::k_a_rank + genomes_lab::k_n);
  const std::vector<uintlen_t> b_rank(genomes_lab::k_b_rank,
                                      genomes_lab::k_b_rank + genomes_lab::k_n);
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i) {
    std::snprintf(label, sizeof(label),
                  "raw rank sanity: catalog rank of A[%llu]=%s is %llu",
                  (unsigned long long)i, genomes_lab::k_a_names[i],
                  (unsigned long long)a_rank[i]);
    ck(a_rank[i] == genomes_lab::k_catalog_rank_of(genomes_lab::k_a_names[i]),
       label);
  }
  for (uintlen_t j = 0; j < genomes_lab::k_n; ++j) {
    std::snprintf(label, sizeof(label),
                  "raw rank sanity: catalog rank of B[%llu]=%s is %llu",
                  (unsigned long long)j, genomes_lab::k_b_names[j],
                  (unsigned long long)b_rank[j]);
    ck(b_rank[j] == genomes_lab::k_catalog_rank_of(genomes_lab::k_b_names[j]),
       label);
  }

  // ---- 1. D1: the argsort face derives pos_in_b from the raw B ranks ------
  const std::vector<uintlen_t> pos_in_b = optimize_transformer_ordering(
      genomes_lab::k_n, [&](uintlen_t j) noexcept { return b_rank[j]; });
  for (uintlen_t r = 0; r < genomes_lab::k_n; ++r) {
    std::snprintf(label, sizeof(label),
                  "D1 argsort: pos_in_b[%llu] (B position of catalog rank"
                  " %llu) == %llu",
                  (unsigned long long)r, (unsigned long long)r,
                  (unsigned long long)genomes_lab::k_pos_in_b[r]);
    ck(pos_in_b[r] == genomes_lab::k_pos_in_b[r], label);
  }
  bool pos_bijective = true;
  for (uintlen_t r = 0; r < genomes_lab::k_n; ++r)
    pos_bijective = pos_bijective && b_rank[pos_in_b[r]] == r;
  ck(pos_bijective, "D1 self-consistency: b_rank[pos_in_b[r]] == r for all r");

  // ---- 2. D2: the reorder map via the view face (the rank->B-pos crosswalk)
  auto bpos_view = std::views::iota(uintlen_t{0}, genomes_lab::k_n) |
                   original_order_transform(pos_in_b);
  std::vector<uintlen_t> perm(genomes_lab::k_n);
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i)
    perm[i] = bpos_view[a_rank[i]];
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i) {
    std::snprintf(label, sizeof(label),
                  "D2 reorder map: perm[%llu] (B home of A contig %s) == %llu",
                  (unsigned long long)i, genomes_lab::k_a_names[i],
                  (unsigned long long)genomes_lab::k_perm[i]);
    ck(perm[i] == genomes_lab::k_perm[i], label);
  }
  bool fixed_ok = true;
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i)
    fixed_ok = fixed_ok &&
               ((perm[i] == i) == (i == uintlen_t(4) || i == uintlen_t(8)));
  ck(fixed_ok, "D5 fixed points of perm are exactly {4 (chr2), 8 (chr6)}");

  // ---- 3. D3: the inverse face --------------------------------------------
  const std::vector<uintlen_t> inv = range_bijective_inv(perm);
  for (uintlen_t j = 0; j < genomes_lab::k_n; ++j) {
    std::snprintf(label, sizeof(label),
                  "D3 inverse: inv[%llu] (A index of B contig %s) == %llu",
                  (unsigned long long)j, genomes_lab::k_b_names[j],
                  (unsigned long long)genomes_lab::k_inv[j]);
    ck(inv[j] == genomes_lab::k_inv[j], label);
  }

  // ---- 4. D4: the round-trip proof, EVERY position, both directions ------
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i) {
    std::snprintf(label, sizeof(label),
                  "D4 round trip: inv[perm[%llu]] == %llu",
                  (unsigned long long)i, (unsigned long long)i);
    ck(inv[perm[i]] == i, label);
  }
  for (uintlen_t j = 0; j < genomes_lab::k_n; ++j) {
    std::snprintf(label, sizeof(label),
                  "D4 round trip: perm[inv[%llu]] == %llu",
                  (unsigned long long)j, (unsigned long long)j);
    ck(perm[inv[j]] == j, label);
  }
  bool inv_fixed_same = true;
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i)
    inv_fixed_same = inv_fixed_same && ((inv[i] == i) == (perm[i] == i));
  ck(inv_fixed_same, "D5 the inverse shares the fixed-point set with perm");

  // ---- 5. D7: the argsort of perm equals the inverse ----------------------
  const std::vector<uintlen_t> argsort_perm = optimize_transformer_ordering(
      genomes_lab::k_n, [&](uintlen_t i) noexcept { return perm[i]; });
  bool argsort_ok = argsort_perm.size() == genomes_lab::k_n;
  for (uintlen_t j = 0; j < genomes_lab::k_n && argsort_ok; ++j)
    argsort_ok = argsort_perm[j] == inv[j];
  ck(argsort_ok, "D7 argsort(perm) == inv (distinct keys, no ties)");

  // ---- 6. D6: name-level gathers, both faces, plus the round trip ---------
  const std::vector<std::string> a_names(
      genomes_lab::k_a_names, genomes_lab::k_a_names + genomes_lab::k_n);
  const std::vector<std::string> b_names(
      genomes_lab::k_b_names, genomes_lab::k_b_names + genomes_lab::k_n);
  const std::vector<std::string> b_from_inv =
      make_reorder_bijective_transform_indices(inv, a_names.data());
  const std::vector<std::string> b_from_invtwin =
      make_reorder_inv_bijective_transform_indices(perm, a_names.data());
  const std::vector<std::string> a_from_perm =
      make_reorder_bijective_transform_indices(perm, b_names.data());
  for (uintlen_t j = 0; j < genomes_lab::k_n; ++j) {
    std::snprintf(label, sizeof(label),
                  "D6 gather A through inv: rebuild[%llu] == B contig %s",
                  (unsigned long long)j, genomes_lab::k_b_names[j]);
    ck(b_from_inv[j] == b_names[j], label);
  }
  for (uintlen_t j = 0; j < genomes_lab::k_n; ++j) {
    std::snprintf(
        label, sizeof(label),
        "D6 inverse-twin face: (perm, A) rebuild[%llu] == B contig %s",
        (unsigned long long)j, genomes_lab::k_b_names[j]);
    ck(b_from_invtwin[j] == b_names[j], label);
  }
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i) {
    std::snprintf(label, sizeof(label),
                  "D6 round trip by name: gather B through perm[%llu] == A"
                  " contig %s",
                  (unsigned long long)i, genomes_lab::k_a_names[i]);
    ck(a_from_perm[i] == a_names[i], label);
  }

  // ---- 7. D8: the in-place cycle-chase pair (on copies) ------------------
  std::vector<uintlen_t> map_copy(perm);
  std::vector<std::string> data_copy(b_names);
  reorder_range_bijective_transform_indices(map_copy, data_copy.data());
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i) {
    std::snprintf(label, sizeof(label),
                  "D8 in-place cycle chase: B copy position %llu back to A"
                  " contig %s",
                  (unsigned long long)i, genomes_lab::k_a_names[i]);
    ck(data_copy[i] == a_names[i], label);
  }
  const std::vector<uintlen_t> identity =
      make_index_vector_range(genomes_lab::k_n);
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i) {
    std::snprintf(label, sizeof(label),
                  "D8 the undocumented contract: the map copy[%llu] was"
                  " rewritten to the identity",
                  (unsigned long long)i);
    ck(map_copy[i] == identity[i], label);
  }

  // ---- 8. D9: the sanity faces --------------------------------------------
  std::vector<std::vector<uintlen_t>> rows(genomes_lab::k_n);
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i)
    rows[i].push_back(perm[i]);
  const traversal_result_t<> perm_graph = make_basic_forest(rows);
  ck(perm_graph.is_graph(),
     "D9 sanity: perm as a functional graph (row i = {perm[i]}) is_graph()");
  ck(perm_graph.node_count() == genomes_lab::k_n &&
         perm_graph.edge_count() == genomes_lab::k_n,
     "D9 sanity: the functional graph has 9 nodes and 9 edges");
  std::vector<uintlen_t> seen(genomes_lab::k_n, 0);
  for (uintlen_t i = 0; i < genomes_lab::k_n; ++i)
    ++seen[perm[i]];
  bool bijection = true;
  for (uintlen_t v = 0; v < genomes_lab::k_n; ++v)
    bijection = bijection && seen[v] == 1;
  ck(bijection, "D9 hand bijection check: every value 0..8 appears exactly"
                " once in perm (bijective.hpp exposes no such predicate)");

  std::printf("\ngenomes facts: %d derived, %d passed, %d FAILED\n", facts,
              facts - fails, fails);
  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_genomes(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_genomes();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_GENOMES_FILE_
