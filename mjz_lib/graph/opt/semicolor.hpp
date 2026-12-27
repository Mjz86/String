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

#ifndef MJZ_SRC_OPT_semicolor_FILE_
#define MJZ_SRC_OPT_semicolor_FILE_
#include "../color.hpp"
#include "../csr.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// semicolor_detail_ns: the self-computed math + the deterministic rng
// ---------------------------------------------------------------------------
// THE CONTRACT. Every double this family evaluates is computed BY THE FAMILY
// ( cx_sqrt_ / cx_exp_ / cx_floor_ -- Newton with an exponent-halving seed ,
// a 2^k-reduced Taylor pair , a bit-masked floor ) : no libm face is called ,
// so the whole pipeline is constexpr ON EVERY BOX and -- because the
// arithmetic is spelled the same everywhere -- bit-identical across boxes :
// the same seed answers the same coloring on every platform ( the
// differential-fuzz determinism gate rides exactly this ) .
//   THE RNG. splitmix64 ( integer ops only , the golden gamma state walk )
// with two derived draws : uniform01 ( 53-bit mantissa ) and the
// Irwin-Hall-12 normal approximation ( twelve uniforms summed minus six --
// a moment-matched stand-in for N ( 0 , 1 ) ; the capture rounding wants
// only a dispersed center set , and the legality repair guarantees the
// coloring regardless of the draw ) .
namespace semicolor_detail_ns {

MJZ_CX_FN double cx_fabs_(double v) noexcept { return v < 0.0 ? -v : v; }

// the floor by exponent masks : |v| < 1 answers -1 / 0 , the integral band
// ( exponent >= 52 ) answers v , the fractional band clears the mantissa
// tail ( negatives truncate toward -inf already ) .
MJZ_CX_FN double cx_floor_(double v) noexcept {
  const uint64_t bits = std::bit_cast<uint64_t>(v);
  const uint64_t infbits =
      std::bit_cast<uint64_t>(std::numeric_limits<double>::infinity());
  const uint64_t nonmsb = uint64_t(-1) >> 1;
  if (v != v || (bits & nonmsb) == (infbits & nonmsb))
    return v;
  const intlen_t t = intlen_t((bits >> 52) & 0x7ff) - 1023;
  if (t >= 52)
    return v; // integral already
  if (t < 0)
    return v < 0.0 ? -1.0 : 0.0;
  const uint64_t frac_mask = (uint64_t(1) << (52 - uintlen_t(t))) - 1;
  const uint64_t frac = bits & frac_mask;
  if (!frac)
    return v;
  if (v < 0.0)
    return std::bit_cast<double>(bits - frac);
  return std::bit_cast<double>(bits - frac);
}

MJZ_CX_FN double cx_ceil_(double v) noexcept { return -cx_floor_(-v); }

// the square root : rescale by the even part of the exponent so the
// mantissa lands in [1,4) , seed Newton with the exponent-halved bits ( the
// classic <2x seed ) and take seven pair steps -- quadratic convergence
// lands past ulp from a 2x start . 0 / nan / +inf answer themselves ; a
// negative or -0 answers itself ( every caller sums squares first ) .
MJZ_CX_FN double cx_sqrt_(double v) noexcept {
  const uint64_t bits = std::bit_cast<uint64_t>(v);
  if (!(v > 0.0) ||
      bits == std::bit_cast<uint64_t>(std::numeric_limits<double>::infinity()))
    return v;
  const uint64_t eb = (bits >> 52) & 0x7ff;
  if (!eb) // denormal : the exact power-of-two prescale makes it normal
    return cx_sqrt_(v * 0x1.0p+512) * 0x1.0p-256;
  const intlen_t t = intlen_t(eb) - 1023;
  const intlen_t odd = t & 1;
  const intlen_t half = (t - odd) >> 1;
  v *= std::bit_cast<double>(uint64_t(1023 - (t - odd)) << 52);
  double g = std::bit_cast<double>((std::bit_cast<uint64_t>(v) >> 1) +
                                   (uint64_t(1) << 61));
  for (uintlen_t i{}; i < 7; ++i)
    g = (g + v / g) * 0.5;
  return g * std::bit_cast<double>(uint64_t(1023 + half) << 52);
}

// the exponential : k = round ( x * log2 e ) leaves |r| <= ln2 / 2 , the
// two-part ln2 keeps r exact past the k*ln2 subtraction , and the 18-term
// Taylor pair on r covers the doubled window too ( a boundary-straddling
// k picks |r| up to ln2 -- 18 terms keep that past 1e-17 ) ; 2^k is the
// exponent bits and the overflow guards keep k in the intlen_t range .
MJZ_CX_FN double cx_exp_(double x) noexcept {
  if (x != x)
    return x;
  if (x > 710.0)
    return std::numeric_limits<double>::infinity();
  if (x < -746.0)
    return 0.0;
  constexpr double ln2_v = 0x1.62E42FEFA39EFp-1;   // ln ( 2 )
  constexpr double log2e_v = 0x1.71547652B82FEp+0; // log2 ( e )
  constexpr double ln2_hi = std::bit_cast<double>(
      std::bit_cast<uint64_t>(ln2_v) & 0xfffffffffffff000ull);
  constexpr double ln2_lo = ln2_v - ln2_hi;
  const intlen_t k = intlen_t(cx_floor_(x * log2e_v + 0.5));
  double r = x - double(k) * ln2_hi;
  r -= double(k) * ln2_lo;
  double term = 1.0;
  double sum = 1.0;
  for (uintlen_t j = 1; j <= 18; ++j) {
    term *= r / double(j);
    sum += term;
  }
  if (k < -1022)
    return 0.0;
  if (k > 1023)
    return std::numeric_limits<double>::infinity();
  return sum * std::bit_cast<double>(uint64_t(k + 1023) << 52);
}

struct splitmix_rng_t final {
  uint64_t state{};
  MJZ_CX_FN uint64_t next() noexcept {
    state += 0x9E3779B97F4A7C15ull; // the golden gamma
    uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  }
  MJZ_CX_FN double uniform01() noexcept {
    return double(next() >> 11) * 0x1.0p-53;
  }
  // the Irwin-Hall-12 normal approximation : twelve uniforms minus six .
  MJZ_CX_FN double approx_normal01() noexcept {
    double acc = -6.0;
    for (uintlen_t i{}; i < 12; ++i)
      acc += uniform01();
    return acc;
  }
};

// a random unit direction : d Irwin-Hall coordinates , normalized . the
// all-zero draw is impossible in practice and answered by the first axis .
MJZ_CX_FN double fill_unit_direction_(std::span<double> dst,
                                      splitmix_rng_t &rng) noexcept {
  double n2{};
  for (double &c : dst) {
    c = rng.approx_normal01();
    n2 += c * c;
  }
  if (!(n2 > 0.0)) {
    dst.front() = 1.0;
    return 1.0;
  }
  const double nrm = cx_sqrt_(n2);
  for (double &c : dst)
    c /= nrm;
  return nrm;
}

MJZ_CX_FN double dot_(const double *a, const double *b, uintlen_t d) noexcept {
  double acc{};
  for (uintlen_t i{}; i < d; ++i)
    acc += a[i] * b[i];
  return acc;
}

// the unique-edge pair stream : every CSR arc with from < to ( the mirror
// half skipped ) , self loops and junk targets skipped -- the undirected
// contract the mst / cut / matching family spells . parallel arcs are
// legal : each is its own constraint / potential term .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN std::vector<pair_t<uintlen_t, uintlen_t>>
    collect_edge_pairs_(const basic_forest_t<version_v, R> &graph) noexcept {
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  std::vector<pair_t<uintlen_t, uintlen_t>> pairs{};
  for (auto eid_row : graph.edge_range())
    for (auto eid : eid_row) {
      const uintlen_t u = eid.from, v = eid.to;
      if (u >= n || v >= n || u == v || u > v)
        continue;
      pairs.push_back({u, v});
    }
  return pairs;
}

// the saturation-largest-first greedy ( DSATUR ) : each pick the uncolored
// vertex with the max ( saturation , clean degree ) , ties by the lowest id ;
// the color the smallest slot free of the neighbor colors . The saturation
// and the free slot read ONE presence-bit row per vertex ( word color / 64 ,
// bit color % 64 -- parallel arcs are idempotent on the bits , the row holds
// the neighborhood color SET ) , maintained incrementally : coloring v with
// c sets the bit on every UNCOLORED clean neighbor 's row and counts it
// once . Junk targets and self loops are skipped outright ( the family 's
// rows contract -- color.hpp 's own greedy indexes colors [ j ] for the RAW
// row targets , this face never touches an unfiltered id ) . The palette
// never exceeds maxdeg + 1 ( the first-fit ceiling : the distinct neighbor
// colors are at most the clean degree , a free slot always waits below the
// bound ) , so the presence matrix is n x ceil ( ( maxdeg + 1 ) / 64 )
// words , sized once . ANSWERS { labels , count } , every vertex colored .
// COMPLEXITY. O ( n^2 + E ) time ( the pick scan pays n per pick , the
// incremental updates pay E across all picks ) , O ( n x ceil ( ( maxdeg +
// 1 ) / 64 ) ) words of scratch .
template <version_t version_v = version_t{}, class R>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t> greedy_saturation_color_(
    const basic_forest_t<version_v, R> &graph) noexcept {
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  auto adjs = graph.range();
  if (!n)
    return {};
  // the clean degrees ( junk-tolerant in-kernel ) + the palette ceiling
  std::vector<uintlen_t> deg(n, 0);
  uintlen_t maxdeg{};
  for (uintlen_t v{}; v < n; ++v)
    for (uintlen_t w : adjs[v])
      if (w < n && w != v)
        ++deg[v];
  for (uintlen_t v{}; v < n; ++v)
    maxdeg = (maxdeg > deg[v]) ? maxdeg : deg[v];
  const uintlen_t words = (maxdeg + 1 + 63) / 64; // the presence row width
  std::vector<uint64_t> present(uintlen_t(n) * words, 0);
  std::vector<uintlen_t> sat(n, 0);
  std::vector<uintlen_t> colors(n, uintlen_t(-1));
  uintlen_t count{};
  for (uintlen_t pick{}; pick < n; ++pick) {
    // the max ( saturation , clean degree ) , ties by the lowest id
    uintlen_t v = uintlen_t(-1);
    for (uintlen_t x{}; x < n; ++x) {
      if (colors[x] != uintlen_t(-1))
        continue;
      if (v == uintlen_t(-1) || sat[x] > sat[v] ||
          (sat[x] == sat[v] && deg[x] > deg[v]))
        v = x;
    }
    // the smallest free slot : the first zero bit of the presence row ( the
    // ceiling argument keeps one below maxdeg + 1 -- words covers it )
    uintlen_t c = maxdeg + 1;
    for (uintlen_t wi{}; wi < words; ++wi) {
      const uint64_t w = present[uintlen_t(v) * words + wi];
      if (~w) {
        c = wi * 64 + uintlen_t(std::countr_one(w));
        break;
      }
    }
    colors[v] = c;
    count = (count > c + 1) ? count : c + 1;
    // every UNCOLORED clean neighbor learns the color ( once -- the idempotent
    // bits make the parallel arcs free )
    for (uintlen_t w : adjs[v])
      if (w < n && w != v && colors[w] == uintlen_t(-1)) {
        const uint64_t bit = uint64_t(1) << (c % 64);
        if (!(present[uintlen_t(w) * words + c / 64] & bit)) {
          present[uintlen_t(w) * words + c / 64] |= bit;
          ++sat[w];
        }
      }
  }
  return {std::move(colors), count};
}

} // namespace semicolor_detail_ns

using semicolor_detail_ns::splitmix_rng_t;

// ---------------------------------------------------------------------------
// the SDP coloring family : the KMS pipeline + the exponential relaxation
// ---------------------------------------------------------------------------
// THE CONTRACT. The input is the UNDIRECTED adjacency in the lib 's CSR (
// feed the symmetric twin -- make_basic_undirect_forest_from_directed --
// exactly the mst / cut / matching family 's contract ) : rows are the
// neighbor lists , every arc with from < to is one edge ( the mirror half
// and the self loops / junk targets are skipped outright ) , parallel arcs
// are legal and each pays its own term . The ANSWER is always legal : the
// closing repair pass guarantees no monochromatic edge for ANY input ,
// 3-colorable or not . The palette is compacted to [ 0 , count ) .
//   THE TWO RELAXATIONS .
//   * the KMS face ( color_graph_sdp ) : the Karger-Motwani-Sudan
//     semicoloring pipeline -- the vector ( 3 + eps ) -coloring SDP
//     feasibility solved by over-relaxed alternating projections ( POCS :
//     the exact linear-constraint projection + the PSD-cone projection ,
//     a cyclic Jacobi eigensolver per iteration ) , the Wigderson degree
//     reduction ( the > n^3/4-degree neighborhoods 2-colored with fresh
//     pairs ) , the random-center capture rounding , and the Lemma-5.1
//     recursion ( clean vertices keep their capture color , the bad-edge
//     endpoints recurse -- at most half the set ) .
//   * the exponential face ( color_graph_sdp_exponential ) : the
//     exponential-potential relaxation -- each vertex a unit vector ,
//     minimize sum_edges exp ( alpha < x_u , x_v > ) ( alpha = 5 by
//     default : the potential 0.0067 .. 148.4 table the dot range pays )
//     by the tangent-projected gradient descent on the unit sphere (
//     g_v = alpha * sum_u e^alpha<x_v,x_u> ( x_u - <x_v,x_u> x_v ) ,
//     x_v <- normalize ( x_v - eta * g_v ) ) , rounded by k random unit
//     centers ( argmax < x_v , c_i > ) with the local first-fit repair .
//     The Gram-matrix view ( min_X sum e^alpha*X_uv s.t. X psd , X_vv = 1 )
//     is the convex program the low-rank descent approximates . The knobs :
//     the seed ( sphere random at the full Gram rank n , or the graph 's
//     own DSATUR one-hot at the rank k_g -- exp_init_e , the seeded face
//     starting every edge dot at EXACTLY zero , F0 = | E | ) and the
//     schedule ( the fixed sharpness , or the two ramps -- low_to_high /
//     high_to_low blending alpha_low ( 2 ) into alpha_high ( 20 ) across
//     the round cap -- exp_alpha_schedule_e , the ramped objective riding
//     the full cap : the quiet-round gate is the fixed schedule 's own ) .
//   THE EVENTS. The *_events kernels take on_progress ( phase , index ,
//   value ) and stream every phase transition : each POCS round ( value =
//   the min-eigenvalue violation ) , each exponential round ( value = the
//   potential F ) , each Wigderson split , each semicolor level , each
//   singleton fallback , each repair pass . The plain faces bind the dummy
//   and return the color pair exactly the color.hpp family spells .
//   THE MATH , once more : everything is constexpr ( the self-computed
//   doubles above ) , so the whole pipeline runs at compile time for KAT
//   graphs and at runtime identically .
// THE RETURN. The events faces answer the report struct ( the colors , the
// count , and the stats the phases fired ) ; the plain faces answer the
// color.hpp pair : { colors , color_count } .
// THEORY. The KMS pipeline is the paper 's polynomial bound on
// 3-colorable graphs ( O ( n^1/4 polylog n ) colors whp ) and degrades
// gracefully ( a legal coloring with at most n + O ( n^1/4 ) colors ) on
// arbitrary input . The exponential relaxation is a heuristic ( the
// nonconvex low-rank face of a convex program ) : the potential strictly
// decreases along the eta-scaled projected steps while they are small , and
// the repair pass certifies legality whatever the descent found .

enum class semicolor_phase_e : uint8_t {
  pocs_round_v,         // value = the min-eigenvalue violation of the Gram
  exp_round_v,          // value = the potential F = sum e^alpha<x_u,x_v>
  wigderson_split_v,    // value = the split neighborhood's vertex count
  semicolor_level_v,    // value = the level's vertex count
  singleton_fallback_v, // value = the one-per-color vertex count
  repair_v,             // value = the recolored vertex count
};

template <version_t version_v = version_t{}> struct vector_coloring_t final {
  std::vector<double>
      u{};          // n*d flat : the unit vector of vertex i at u[i*d .. ]
  uintlen_t d{};    // the common dimension ( the kept eigenpairs )
  double tau{-1.0}; // the max edge inner product the factoring achieved
  uintlen_t iters{};
  bool converged{};
};

template <version_t version_v = version_t{}>
struct sdp_coloring_report_t final {
  std::vector<uintlen_t> colors{}; // [0 , count) after the closing compaction
  uintlen_t count{};
  double sdp_tau{-1.0}; // the worst edge inner product of the SDP vectors
  uintlen_t sdp_iters{};
  bool sdp_converged{};
  uintlen_t wigderson_rounds{};
  uintlen_t semicolor_levels{};
  uintlen_t center_draws{};
  uintlen_t singleton_fallbacks{};
  uintlen_t repairs{};
};

template <version_t version_v = version_t{}>
struct exp_coloring_report_t final {
  std::vector<uintlen_t> colors{};
  uintlen_t count{};
  double alpha{5.0};  // the final round 's sharpness ( the ramp 's last alpha )
  double potential{}; // the final sum_edges exp ( alpha < x_u , x_v > )
  double initial_potential{}; // the potential at the FIRST round 's own alpha
  uintlen_t rounds{};         // the descent rounds that ran
  bool converged{}; // a quiet round ended the sweep ( the fixed schedule only )
  uintlen_t repairs{};
  std::vector<double> u{}; // n*d flat : the unit vector of vertex i
  uintlen_t d{}; // the common dimension ( the Gram rank / the seed count )
};

// the family's named constants ( the paper's + the spec's ) .
inline constexpr double semicolor_edge_slack_v = 0.01; // eps : t = -1/2 + eps
inline constexpr double semicolor_psd_tol_v = 1e-6;    // the POCS tolerance
inline constexpr double semicolor_pocs_relax_v =
    1.8; // the over-relaxation gamma
inline constexpr uintlen_t semicolor_pocs_iter_cap_v = 400;
inline constexpr uintlen_t semicolor_stall_cap_v = 40;
inline constexpr double semicolor_wigderson_exp_f_v = 0.75; // Delta* = n^3/4
inline constexpr uintlen_t semicolor_singleton_at_v = 2;
inline constexpr uintlen_t semicolor_center_retries_v = 6;
inline constexpr uintlen_t semicolor_jacobi_sweeps_v = 60;
inline constexpr double semicolor_default_eta_v = 0.05;
inline constexpr uintlen_t semicolor_default_rounds_v = 128;
inline constexpr double semicolor_default_tol_v = 1e-6;
inline constexpr double semicolor_exp_alpha_low_v = 2.0; // the ramp 's soft end
inline constexpr double semicolor_exp_alpha_high_v =
    20.0; // the ramp 's sharp end

// the exponential descent 's init modes : the random sphere ( the full-rank
// n-dimension draw ) or the greedy one-hot seed -- the graph 's OWN DSATUR
// labels , one axis per greedy color , dimension = the greedy count ( the
// rank-k_g embedding : the descent only tilts the seed 's geometry , a far
// smaller arena than the full Gram rank , and the rounding palette defaults
// to the seed 's own count ) .
enum class exp_init_e : uint8_t {
  sphere_v,         // random unit directions , d = n ( the full Gram rank )
  greedy_one_hot_v, // the DSATUR seed one-hot ( + noise ) , d = k_g
};

// the exponential descent 's alpha schedule across the rounds : the fixed
// sharpness ( the classic face ) or one of the two ramps -- low_to_high
// anneals the objective from the soft alpha_low up to the sharp alpha_high
// ( the greedy seed 's coarse geometry survives the soft start , the sharp
// end does the separating ) , high_to_low walks the reverse ( the sharp
// start separates first , the soft end polishes ) . The ramped objective is
// TIME-VARYING : the quiet-round gate is the fixed schedule 's own ( the
// ramps ride the full round cap , the potential story is told at each round
// 's own alpha ) .
enum class exp_alpha_schedule_e : uint8_t {
  fixed_v,       // alpha , every round
  high_to_low_v, // alpha_high -> alpha_low across the rounds
  low_to_high_v, // alpha_low  -> alpha_high across the rounds
};

// ---------------------------------------------------------------------------
// the cyclic Jacobi eigensolver ( the family's own , flat arenas )
// ---------------------------------------------------------------------------
// THE CONTRACT. A symmetric n*n matrix A ( consumed , the caller's copy )
// is diagonalized in place : w [ i ] the eigenvalue , q [ i*n + k ] the
// i-th component of eigenvector k . The sweeps are capped ( 60 ) , the
// rotation zeroes A [ p ] [ q ] and carries the pair through q . The
// eigenvalues are NOT sorted ( discovery order ) -- the factoring picks
// the kept directions by their value , not their slot .
namespace semicolor_detail_ns {

template <version_t version_v = version_t{}> struct eigen_decomp_t final {
  std::vector<double> w{}; // n eigenvalues
  std::vector<double> q{}; // n*n : q [ i*n + k ] = component i of eigvec k
};

template <version_t version_v = version_t{}>
MJZ_CX_FN eigen_decomp_t<version_v> run_jacobi_eigen_(std::vector<double> a,
                                                      uintlen_t n) noexcept {
  eigen_decomp_t<version_v> ed{};
  if (!n)
    return ed;
  ed.q.assign(uintlen_t(n) * n, 0.0);
  for (uintlen_t i{}; i < n; ++i)
    ed.q[i * n + i] = 1.0;
  double frob2{};
  for (uintlen_t i{}; i < n; ++i)
    for (uintlen_t j{}; j < n; ++j)
      frob2 += a[i * n + j] * a[i * n + j];
  const double stop = 1e-24 * (frob2 > 1.0 ? frob2 : 1.0);
  for (uintlen_t sweep{}; sweep < semicolor_jacobi_sweeps_v; ++sweep) {
    double off2{};
    for (uintlen_t p{}; p < n; ++p)
      for (uintlen_t q = p + 1; q < n; ++q)
        off2 += a[p * n + q] * a[p * n + q];
    if (off2 <= stop)
      break;
    for (uintlen_t p{}; p + 1 < n; ++p)
      for (uintlen_t q = p + 1; q < n; ++q) {
        const double apq = a[p * n + q];
        if (!(cx_fabs_(apq) > 1e-300))
          continue;
        const double app = a[p * n + p], aqq = a[q * n + q];
        if (cx_fabs_(apq) <= 1e-18 * (cx_fabs_(app) + cx_fabs_(aqq) + 1.0)) {
          a[p * n + q] = a[q * n + p] = 0.0; // numerically negligible
          continue;
        }
        const double tau = 0.5 * (aqq - app) / apq;
        const double t = (tau >= 0.0 ? 1.0 : -1.0) /
                         (cx_fabs_(tau) + cx_sqrt_(1.0 + tau * tau));
        const double c = 1.0 / cx_sqrt_(1.0 + t * t);
        const double s = t * c;
        a[p * n + p] = app - t * apq;
        a[q * n + q] = aqq + t * apq;
        a[p * n + q] = a[q * n + p] = 0.0;
        for (uintlen_t i{}; i < n; ++i) {
          if (i == p || i == q)
            continue;
          const double aip = a[i * n + p], aiq = a[i * n + q];
          const double nip = c * aip - s * aiq;
          const double niq = s * aip + c * aiq;
          a[i * n + p] = a[p * n + i] = nip;
          a[i * n + q] = a[q * n + i] = niq;
        }
        for (uintlen_t i{}; i < n; ++i) { // accumulate the eigenvector pair
          const double vip = ed.q[i * n + p], viq = ed.q[i * n + q];
          ed.q[i * n + p] = c * vip - s * viq;
          ed.q[i * n + q] = s * vip + c * viq;
        }
      }
  }
  ed.w.assign(n, 0.0);
  for (uintlen_t i{}; i < n; ++i)
    ed.w[i] = a[i * n + i];
  return ed;
}

} // namespace semicolor_detail_ns

// ---------------------------------------------------------------------------
// find_vector_coloring_ : the SDP feasibility kernel ( the POCS face )
// ---------------------------------------------------------------------------
// THE CONTRACT. { X psd , X_ii = 1 , X_ij <= t on edges } for the target t
// ( the vector ( 1 - 1/t ) -coloring of the paper ) : alternate the exact
// projection onto the linear constraints ( the diagonal reset + the edge
// clamps ) with the projection onto the PSD cone ( the eigendecomposition ,
// the negative eigenvalues clamped away ) , over-relaxed by gamma -- the
// von-Neumann / Gubin-Polyak-Raik scheme . It converges whenever the sets
// intersect ( every 3-colorable graph at t = -1/2 + eps ) ; the iteration
// cap keeps it polynomial and the BEST iterate by min-eigenvalue violation
// is the one factored . The vectors : the kept positive eigendirections
// scaled by their sqrt eigenvalue , rows renormalized to the unit sphere .
template <version_t version_v = version_t{}, class R, class On_progress_fn>
MJZ_CX_FN vector_coloring_t<version_v>
    find_vector_coloring(const basic_forest_t<version_v, R> &graph,
                         double target_t, uintlen_t iter_cap,
                         On_progress_fn &&on_progress) noexcept
  requires requires(semicolor_phase_e phase_v, uintlen_t round_v,
                    double value_v) {
    { on_progress(phase_v, +round_v, +value_v) } noexcept -> std::same_as<void>;
  }
{
  using namespace semicolor_detail_ns;
  vector_coloring_t<version_v> vc{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const auto pairs = collect_edge_pairs_<version_v>(graph);
  if (!n)
    return vc; // the empty graph : no vectors , no tau , no rounds
  std::vector<double> m(uintlen_t(n) * n, 0.0);
  for (uintlen_t i{}; i < n; ++i)
    m[i * n + i] = 1.0;
  eigen_decomp_t<version_v> best_ed{};
  double best_viol = std::numeric_limits<double>::infinity();
  uintlen_t stall{};
  const uintlen_t cap = iter_cap ? iter_cap
                                 : (semicolor_pocs_iter_cap_v > 2 * n
                                        ? 2 * n + 120
                                        : semicolor_pocs_iter_cap_v);
  for (uintlen_t it{}; it < cap; ++it) {
    // the exact linear projection : the diagonal reset + the edge clamps
    for (uintlen_t i{}; i < n; ++i)
      m[i * n + i] = 1.0;
    for (const auto [u, v] : pairs)
      if (m[u * n + v] > target_t) {
        m[u * n + v] = target_t;
        m[v * n + u] = target_t;
      }
    auto ed = run_jacobi_eigen_<version_v>(m, n);
    double lmin = ed.w.front();
    for (double w : ed.w)
      if (w < lmin)
        lmin = w;
    const double viol = lmin < 0.0 ? -lmin : 0.0;
    on_progress(semicolor_phase_e::pocs_round_v, +it, +viol);
    if (viol < best_viol - 1e-12) {
      best_viol = viol;
      best_ed = ed;
      stall = 0;
    } else {
      ++stall;
    }
    if (viol <= semicolor_psd_tol_v) {
      best_ed = ed;
      vc.iters = it + 1;
      vc.converged = true;
      break;
    }
    if (stall > semicolor_stall_cap_v) {
      vc.iters = it + 1;
      break;
    }
    // the PSD-cone projection , over-relaxed toward it
    for (uintlen_t i{}; i < n; ++i)
      for (uintlen_t j = i; j < n; ++j) {
        double v{};
        for (uintlen_t k{}; k < n; ++k)
          if (ed.w[k] > 0.0)
            v += ed.w[k] * ed.q[i * n + k] * ed.q[j * n + k];
        const double next = (1.0 - semicolor_pocs_relax_v) * m[i * n + j] +
                            semicolor_pocs_relax_v * v;
        m[i * n + j] = m[j * n + i] = next;
      }
    vc.iters = it + 1;
  }
  if (best_ed.w.empty())
    best_ed = run_jacobi_eigen_<version_v>(m, n);
  // the factoring : the kept positive eigendirections , rows normalized
  std::vector<uintlen_t> slot_of{};
  for (uintlen_t k{}; k < n; ++k)
    if (best_ed.w[k] > 1e-12)
      slot_of.push_back(k);
  if (slot_of.empty())
    slot_of.push_back(0); // paranoia : trace >= n keeps this impossible
  const uintlen_t d = uintlen_t(slot_of.size());
  vc.d = d;
  vc.u.assign(uintlen_t(n) * d, 0.0);
  for (uintlen_t i{}; i < n; ++i) {
    double nrm{};
    for (uintlen_t s{}; s < d; ++s) {
      const double comp =
          best_ed.q[i * n + slot_of[s]] * cx_sqrt_(best_ed.w[slot_of[s]]);
      vc.u[i * d + s] = comp;
      nrm += comp * comp;
    }
    nrm = cx_sqrt_(nrm > 1e-300 ? nrm : 1e-300);
    for (uintlen_t s{}; s < d; ++s)
      vc.u[i * d + s] /= nrm;
  }
  // the achieved tau : the worst edge inner product of the factoring
  vc.tau = -1.0;
  for (const auto [u, v] : pairs)
    vc.tau = (vc.tau > dot_(vc.u.data() + u * d, vc.u.data() + v * d, d)
                  ? vc.tau
                  : dot_(vc.u.data() + u * d, vc.u.data() + v * d, d));
  return vc;
}

// ---------------------------------------------------------------------------
// repair_monochromatic_edges_ : the closing legality pass ( the family 's
// safety net )
// ---------------------------------------------------------------------------
// THE CONTRACT. One sequential first-fit pass over the conflicted vertices
// ( every vertex whose color equals a neighbor 's ) : the smallest color
// free w.r.t. the CURRENT neighbor colors , a fresh color past the palette
// when none is free . The pass is order-deterministic ( the ascending
// vertex walk ) and ONE pass suffices ( each assignment avoids the live
// colors , and a repaired vertex never changes again in the pass ) ; the
// loop body is kept as the belt-and-braces re-check for hostile rows .
// The used-color row is ONE epoch-stamped scratch for the whole call (
// stamp [ c ] == the bumping counter marks c taken by the vertex in
// flight -- the row never clears , it grows with the palette , one
// allocation per call ) .
template <version_t version_v = version_t{}, class R, class On_progress_fn>
MJZ_CX_FN uintlen_t repair_monochromatic_edges(
    const basic_forest_t<version_v, R> &graph, std::vector<uintlen_t> &colors,
    uintlen_t &color_count, On_progress_fn &&on_progress) noexcept
  requires requires(semicolor_phase_e phase_v, uintlen_t round_v,
                    double value_v) {
    { on_progress(phase_v, +round_v, +value_v) } noexcept -> std::same_as<void>;
  }
{
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  auto adjs = graph.range();
  uintlen_t repairs{};
  bool dirty{true};
  // the epoch-stamped used row : stamp [ c ] == e = color c is taken by
  // the in-flight vertex ( e = the bumping counter -- unique across the
  // belt-and-braces rounds , no clearing , the resize-only growth rides
  // the palette 's own growth ) .
  std::vector<uintlen_t> stamp(color_count + 1, 0);
  uintlen_t epoch{};
  while (dirty) {
    dirty = false;
    uintlen_t round_repairs{};
    for (uintlen_t v{}; v < n; ++v) {
      if (colors[v] == uintlen_t(-1))
        continue;
      bool conflict{};
      for (uintlen_t u : adjs[v])
        if (u < n && u != v && colors[u] == colors[v]) {
          conflict = true;
          break;
        }
      if (!conflict)
        continue;
      // the smallest color free w.r.t. the live neighbor colors
      uintlen_t pick = color_count;
      const uintlen_t my_epoch = ++epoch;
      for (uintlen_t u : adjs[v])
        if (u < n && u != v && colors[u] != uintlen_t(-1) &&
            colors[u] < color_count)
          stamp[colors[u]] = my_epoch;
      for (uintlen_t c{}; c < color_count; ++c)
        if (stamp[c] != my_epoch) {
          pick = c;
          break;
        }
      colors[v] = pick;
      if (pick + 1 > color_count) {
        color_count = pick + 1;
        stamp.resize(color_count + 1, 0);
      }
      ++round_repairs;
    }
    if (round_repairs) {
      repairs += round_repairs;
      dirty = true; // re-check : hostile rows only ( one pass suffices )
    }
  }
  on_progress(semicolor_phase_e::repair_v, +repairs, +double(repairs));
  return repairs;
}

// ---------------------------------------------------------------------------
// kms_engine_t : the Wigderson + capture + recursion driver
// ---------------------------------------------------------------------------
// THE CONTRACT. The engine colors one vertex subset per call (
// color_set_ ) : the > Delta* -degree vertices are split off (
// bipartite_two_color_ paints the neighborhood with a fresh color pair ;
// an odd cycle -- impossible on 3-colorable input -- recurses on the
// neighborhood instead ) , then the survivors are captured by t random
// centers ( argmax < x_v , c_i > , ties keep the lowest center ) , the
// clean vertices keep their capture color , and the bad-edge endpoints
// recurse ( at most half the set -- Lemma 5.1 ) . The safety bases :
// a tiny set , a depth overrun or an unaccepted capture answers one
// fresh color per vertex -- still legal , never wrong . The degrees are
// maintained DECREMENTALLY through the splits ( the one O ( V + E )
// scan at the head computes them , the splits and the adjacency removals
// pay O ( 1 ) each ) .
template <version_t version_v, class R, class On_progress_fn>
struct kms_engine_t final {
  const basic_forest_t<version_v, R> *graph{};
  const vector_coloring_t<version_v> *vc{};
  splitmix_rng_t rng{};
  std::vector<uintlen_t> *color{};
  uintlen_t next_color{};
  uintlen_t n_top{};
  uintlen_t depth_cap{};
  sdp_coloring_report_t<version_v> *report{};
  On_progress_fn *on_progress{};

  // 2-color the induced neighborhood : a parity DFS over the subset . the
  // answer rides the shared color array with a fresh pair . false = an odd
  // cycle lives there ( only non-3-colorable inputs ) -- nothing painted .
  MJZ_CX_FN bool bipartite_two_color_(const std::vector<uintlen_t> &verts,
                                      std::vector<uint8_t> &in,
                                      std::vector<uint8_t> &seen,
                                      std::vector<uint8_t> &par,
                                      std::vector<uintlen_t> &stack) noexcept {
    auto adjs = graph->range();
    const uintlen_t n = uintlen_t(std::ranges::size(adjs));
    for (uintlen_t v : verts) {
      in[v] = 1;
      seen[v] = 0;
    }
    for (uintlen_t s : verts) {
      if (seen[s])
        continue;
      seen[s] = 1;
      par[s] = 0;
      stack.clear();
      stack.push_back(s);
      while (!stack.empty()) {
        const uintlen_t v = stack.back();
        stack.pop_back();
        for (uintlen_t w : adjs[v])
          if (w < n && in[w]) {
            if (!seen[w]) {
              seen[w] = 1;
              par[w] = uint8_t(par[v] ^ 1);
              stack.push_back(w);
            } else if (par[w] == par[v])
              return false; // the odd cycle
          }
      }
    }
    for (uintlen_t v : verts)
      (*color)[v] = next_color + par[v];
    next_color += 2;
    return true;
  }

  // the random-center capture : t Irwin-Hall unit centers , every vertex
  // takes the center its vector projects on best ( ties : the lowest ) .
  MJZ_CX_FN void capture_colors_(const std::vector<uintlen_t> &S, uintlen_t t,
                                 std::vector<double> &centers,
                                 std::vector<uintlen_t> &local) noexcept {
    const uintlen_t d = vc->d;
    centers.assign(uintlen_t(t) * d, 0.0);
    for (uintlen_t j{}; j < t; ++j)
      semicolor_detail_ns::fill_unit_direction_(
          std::span(centers).subspan(uintlen_t(j) * d, d), rng);
    for (uintlen_t idx{}; idx < S.size(); ++idx) {
      const uintlen_t i = S[idx];
      uintlen_t best = 0;
      double bestv = -std::numeric_limits<double>::infinity();
      for (uintlen_t j{}; j < t; ++j) {
        const double dp = semicolor_detail_ns::dot_(
            vc->u.data() + i * d, centers.data() + uintlen_t(j) * d, d);
        if (dp > bestv) {
          bestv = dp;
          best = j;
        }
      }
      local[idx] = best;
    }
    ++report->center_draws;
  }

  // the recursion body ( Lemma 5.1 driver ) .
  MJZ_CX_FN void color_set_(std::vector<uintlen_t> S,
                            uintlen_t depth) noexcept {
    auto adjs = graph->range();
    const uintlen_t n = uintlen_t(std::ranges::size(adjs));
    if (S.empty())
      return;
    // the member marks FIRST , then the degrees ( a one-pass merge
    // under-counts the not-yet-marked neighbors and the later removal
    // walks underflow the counts ) . the degrees count DISTINCT in-S
    // neighbors ( parallel arcs are legal rows -- the neighborhood is a
    // set , the arc loops walk the epoch stamp ) .
    std::vector<uint8_t> inS(n, 0);
    std::vector<uintlen_t> deg(n, 0);
    for (uintlen_t v : S)
      inS[v] = 1;
    uintlen_t maxd{};
    uint32_t epoch{};
    std::vector<uint32_t> hit(n, 0);
    for (uintlen_t v : S) {
      uintlen_t dv{};
      ++epoch;
      for (uintlen_t w : adjs[v])
        if (w < n && inS[w] && hit[w] != epoch) {
          hit[w] = epoch;
          ++dv;
        }
      deg[v] = dv;
      maxd = (maxd > dv) ? maxd : dv;
    }
    // ---- the Wigderson degree reduction ( Delta* = n^3/4 ) ----
    const uintlen_t dstar = [this]() noexcept {
      const double w = semicolor_detail_ns::cx_sqrt_(
          semicolor_detail_ns::cx_sqrt_(double(n_top)));
      const double d3 = w * w * w;
      const double up = semicolor_detail_ns::cx_ceil_(d3);
      return uintlen_t(up < 2.0 ? 2.0 : up);
    }();
    // the bipartite scratch , hoisted once for every split of the round
    std::vector<uint8_t> in(n, 0), seen(n, 0), par(n, 0);
    std::vector<uintlen_t> stack{};
    while (true) {
      uintlen_t v = uintlen_t(-1), dv = 0;
      for (uintlen_t x : S)
        if (inS[x] && deg[x] > dv) {
          v = x;
          dv = deg[x];
        }
      if (v == uintlen_t(-1) || dv <= dstar)
        break;
      // Nv : the DISTINCT in-S neighbor set ( the epoch stamp dedups the
      // parallel arcs -- a duplicate entry double-decrements the degrees )
      std::vector<uintlen_t> Nv{};
      ++epoch;
      for (uintlen_t w : adjs[v])
        if (w < n && inS[w] && hit[w] != epoch) {
          hit[w] = epoch;
          Nv.push_back(w);
        }
      if (!bipartite_two_color_(Nv, in, seen, par, stack)) {
        ++report->wigderson_rounds;
        (*on_progress)(semicolor_phase_e::wigderson_split_v, +Nv.size(),
                       +double(Nv.size()));
        if (depth < depth_cap)       // the cap guards THIS recursion too ( the
          color_set_(Nv, depth + 1); // odd-cycle fallback ( Sec 8 )
        else // the capped odd-cycle : the safety net , one-per-color (
             // the dropped set would stay uncolored -- the -1 sentinel
             // reaching the compaction 's remap , the OOB )
          for (uintlen_t w : Nv)
            (*color)[w] = next_color++;
      } else {
        ++report->wigderson_rounds;
        (*on_progress)(semicolor_phase_e::wigderson_split_v, +Nv.size(),
                       +double(Nv.size()));
      }
      for (uintlen_t w : Nv)
        inS[w] = 0;
      // the degree maintenance : every DISTINCT still-in-S neighbor of
      // each removed vertex loses one ( the epoch stamp dedups the arcs )
      for (uintlen_t w : Nv) {
        ++epoch;
        for (uintlen_t x : adjs[w])
          if (x < n && inS[x] && hit[x] != epoch) {
            hit[x] = epoch;
            --deg[x];
          }
      }
      S.erase(std::ranges::remove_if(
                  S, [&](uintlen_t x) noexcept { return !inS[x]; })
                  .begin(),
              S.end());
      if (S.empty())
        return;
    }
    // the survivor scan : max degree and the inner-edge verdict in ONE pass
    // ( the degrees were maintained decrementally through the splits )
    maxd = 0;
    for (uintlen_t v : S)
      maxd = (maxd > deg[v]) ? maxd : deg[v];
    bool inner_edge{};
    for (uintlen_t v : S)
      for (uintlen_t w : adjs[v])
        if (w < n && inS[w] && w != v) {
          inner_edge = true;
          break;
        }
    if (!inner_edge) { // only isolated vertices remain
      for (uintlen_t v : S)
        (*color)[v] = next_color;
      ++next_color;
      return;
    }
    // the safety bases : tiny sets / depth overruns answer one-per-color
    if (S.size() <= semicolor_singleton_at_v || depth > depth_cap) {
      for (uintlen_t v : S)
        (*color)[v] = next_color++;
      ++report->singleton_fallbacks;
      (*on_progress)(semicolor_phase_e::singleton_fallback_v, +S.size(),
                     +double(S.size()));
      return;
    }
    // ---- the vector-projection semicoloring ( t ramps geometrically ) ----
    const uintlen_t t_cap =
        32 > 2 * S.size() ? uintlen_t(32) : uintlen_t(2 * S.size());
    uintlen_t t =
        uintlen_t(semicolor_detail_ns::cx_ceil_(semicolor_detail_ns::cx_sqrt_(
            4.0 * double(maxd + 1)))); // ~ ( 4 Delta ) ^ 1/3 per the paper
    if (t < 2)
      t = 2;
    std::vector<uintlen_t> local(S.size(), 0);
    std::vector<double> centers{};
    std::vector<uintlen_t> localc(n, uintlen_t(-1));
    bool accepted = false;
    while (true) {
      for (uintlen_t retry{}; retry < semicolor_center_retries_v && !accepted;
           ++retry) {
        capture_colors_(S, t, centers, local);
        for (uintlen_t idx{}; idx < S.size(); ++idx)
          localc[S[idx]] = local[idx];
        uintlen_t bad{};
        for (uintlen_t v : S)
          for (uintlen_t w : adjs[v])
            if (w < n && inS[w] && w != v && v < w && localc[v] == localc[w])
              ++bad;
        if (4 * bad <= S.size()) { // Def 5.1 : the semicoloring verdict
          accepted = true;
          break;
        }
      }
      if (accepted || t >= t_cap)
        break;
      t = (t_cap < t + t / 2 + 1) ? t_cap : t + t / 2 + 1;
    }
    if (!accepted) { // the vectors too weak here : still legal , one each
      for (uintlen_t v : S)
        (*color)[v] = next_color++;
      ++report->singleton_fallbacks;
      (*on_progress)(semicolor_phase_e::singleton_fallback_v, +S.size(),
                     +double(S.size()));
      return;
    }
    // ---- Lemma 5.1 : the clean keep , the bad-edge endpoints recurse ----
    std::vector<uint8_t> is_bad(n, 0);
    for (uintlen_t v : S)
      for (uintlen_t w : adjs[v])
        if (w < n && inS[w] && w != v && v < w && localc[v] == localc[w]) {
          is_bad[v] = 1;
          is_bad[w] = 1;
        }
    for (uintlen_t idx{}; idx < S.size(); ++idx)
      if (!is_bad[S[idx]])
        (*color)[S[idx]] = next_color + local[idx];
    next_color += t;
    ++report->semicolor_levels;
    (*on_progress)(semicolor_phase_e::semicolor_level_v, +S.size(),
                   +double(S.size()));
    std::vector<uintlen_t> B{};
    for (uintlen_t v : S)
      if (is_bad[v])
        B.push_back(v);
    if (!B.empty())
      color_set_(std::move(B), depth + 1);
  }
};

// ---------------------------------------------------------------------------
// descend_exponential_potential : the exponential-relaxation kernel
// ---------------------------------------------------------------------------
// THE CONTRACT. Each vertex a unit vector x_v ; the potential F = sum_edges
// exp ( alpha < x_u , x_v > ) ( alpha = 5 by default -- the spec 's
// sharpness ) is minimized by the tangent-projected gradient descent : g_v =
// alpha * sum_u e^alpha<x_v,x_u> ( x_u - <x_v,x_u> x_v ) ( the Euclidean
// gradient projected off the radial component ) , the step x_v <-
// normalize ( x_v - eta * g_v ) . The sweep is one full pass over the
// vertices ( jacobi-style : the newest vectors are visible within the sweep )
// and repeats until a quiet round ( the relative potential change under tol )
// or the round cap .
//   THE SEED ( exp_init_e ) . sphere_v : d = n random unit directions ( the
// full Gram rank ) . greedy_one_hot_v : the graph 's own DSATUR labels ,
// one axis per greedy color ( d = k_g , the rank-k_g embedding -- the edge
// dots all start EXACTLY zero , F0 = | E | whatever the alpha ) , plus the
// optional init_noise Irwin-Hall dispersion ( <= 0 draws nothing , the
// rows renormalized either way ) .
//   THE SCHEDULE ( exp_alpha_schedule_e ) . fixed_v : one alpha every round ,
// the quiet-round gate live . The ramps : alpha_t = the linear blend of
// alpha_low / alpha_high across the round cap ( round / max ( cap - 1 , 1 )
// -- low_to_high walks up , high_to_low walks down ) ; the objective is
// time-varying so the quiet gate is OFF ( the full cap runs ) and the two
// potential fields tell the story at each round 's OWN alpha ( the initial /
// final pair is apples-to-oranges across a ramp -- the monotone gates the
// callers pin ride the fixed schedule only ) . The kernel answers the
// vectors + the potential story ; the ROUNDING is the caller 's (
// round_vectors_ ) .
// THEORY. F is the objective of the convex Gram program ( min_X sum e^
// alpha*X_uv s.t. X psd , X_vv = 1 ) restricted to the rank-d factored
// manifold ( d = n the faithful face , d = k_g the seeded low-rank face )
// ; the projected step is the Riemannian gradient on the sphere , a small
// eta descends F monotonically while the steps stay small enough , and exp
// ( alpha * dot ) with alpha = 5 strongly punishes positively correlated
// neighbors ( the -1 .. 1 dot range pays 0.0067 .. 148.4 ) .
template <version_t version_v = version_t{}, class R, class On_progress_fn>
MJZ_CX_FN exp_coloring_report_t<version_v> descend_exponential_potential(
    const basic_forest_t<version_v, R> &graph, double alpha, double eta,
    uintlen_t max_rounds, double tol, splitmix_rng_t &rng,
    On_progress_fn &&on_progress, exp_init_e init = exp_init_e::sphere_v,
    exp_alpha_schedule_e schedule = exp_alpha_schedule_e::fixed_v,
    double init_noise = 0.0, double alpha_low = semicolor_exp_alpha_low_v,
    double alpha_high = semicolor_exp_alpha_high_v) noexcept
  requires requires(semicolor_phase_e phase_v, uintlen_t round_v,
                    double value_v) {
    { on_progress(phase_v, +round_v, +value_v) } noexcept -> std::same_as<void>;
  }
{
  using namespace semicolor_detail_ns;
  exp_coloring_report_t<version_v> rep{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  const auto pairs = collect_edge_pairs_<version_v>(graph);
  rep.alpha = alpha;
  if (!n || pairs.empty()) {
    // nothing to separate : the identity vectors , the trivial potential
    rep.rounds = 0;
    rep.potential = double(pairs.size());
    rep.initial_potential = rep.potential;
    rep.converged = true;
    return rep;
  }
  // ---- the seed : the dimension rides the init mode ----
  uintlen_t d{};
  std::vector<double> u{};
  if (init == exp_init_e::greedy_one_hot_v) {
    // the DSATUR seed : one axis per greedy color ( the edge dots all start
    // exactly zero ) , + the noise draws off the same stream , rows
    // renormalized ( the identity at noise zero -- one code path )
    const auto seed = greedy_saturation_color_<version_v>(graph);
    d = seed.second ? seed.second : 1;
    u.assign(uintlen_t(n) * d, 0.0);
    for (uintlen_t v{}; v < n; ++v)
      u[uintlen_t(v) * d + seed.first[v]] = 1.0;
    if (init_noise > 0.0)
      for (double &c : u)
        c += init_noise * rng.approx_normal01();
    for (uintlen_t v{}; v < n; ++v) {
      double n2{};
      for (uintlen_t s{}; s < d; ++s)
        n2 += u[uintlen_t(v) * d + s] * u[uintlen_t(v) * d + s];
      const double nrm = cx_sqrt_(n2 > 1e-300 ? n2 : 1e-300);
      for (uintlen_t s{}; s < d; ++s)
        u[uintlen_t(v) * d + s] /= nrm;
    }
  } else {
    d = n; // the full Gram rank
    u.assign(uintlen_t(n) * d, 0.0);
    for (uintlen_t v{}; v < n; ++v)
      fill_unit_direction_(std::span(u).subspan(uintlen_t(v) * d, d), rng);
  }
  // the per-arc scratch : the tangent-projected step per vertex
  std::vector<double> g(uintlen_t(n) * d, 0.0);
  // ---- the schedule : the fixed sharpness or the ramp across the cap ----
  const bool ramped = schedule != exp_alpha_schedule_e::fixed_v;
  const auto alpha_at_ = [&](uintlen_t round) noexcept {
    const double frac =
        max_rounds > 1 ? double(round) / double(max_rounds - 1) : 0.0;
    switch (schedule) {
    case exp_alpha_schedule_e::fixed_v:
      return alpha;
    case exp_alpha_schedule_e::high_to_low_v:
      return alpha_high + frac * (alpha_low - alpha_high);
    case exp_alpha_schedule_e::low_to_high_v:
    default:
      return alpha_low + frac * (alpha_high - alpha_low);
    }
  };
  const auto potential_at_ = [&](double a) noexcept {
    double f{};
    for (const auto [x, y] : pairs)
      f += cx_exp_(a * dot_(u.data() + x * d, u.data() + y * d, d));
    return f;
  };
  rep.alpha = alpha_at_(0);
  rep.initial_potential = potential_at_(rep.alpha);
  rep.potential = rep.initial_potential;
  for (uintlen_t round{}; round < max_rounds; ++round) {
    const double a_t = alpha_at_(round);
    ++rep.rounds;
    for (double &c : g)
      c = 0.0;
    // the gradient accumulation : every edge pays BOTH endpoints , the
    // weight e^alpha<.,.> the edge already pays for the potential
    for (const auto [a, b] : pairs) {
      const double p = dot_(u.data() + a * d, u.data() + b * d, d);
      const double w = cx_exp_(a_t * p);
      for (uintlen_t s{}; s < d; ++s) {
        g[a * d + s] += w * (u[b * d + s] - p * u[a * d + s]);
        g[b * d + s] += w * (u[a * d + s] - p * u[b * d + s]);
      }
    }
    // the tangent-projected step : y = x - eta * a_t * g_scale ,
    // renormalized . g_scale rescales the gradient when its own norm
    // exceeds one ( the angular step stays <= eta radians -- the fixed-eta
    // first-round overshoot the s84 fuzz caught ; a small gradient rides
    // unscaled so the quiet-round convergence is untouched )
    for (uintlen_t v{}; v < n; ++v) {
      double gn{};
      for (uintlen_t s{}; s < d; ++s)
        gn += g[v * d + s] * g[v * d + s];
      const double scale = (gn > 1.0) ? 1.0 / cx_sqrt_(gn) : 1.0;
      double nrm{};
      for (uintlen_t s{}; s < d; ++s) {
        const double y = u[v * d + s] - eta * a_t * g[v * d + s] * scale;
        g[v * d + s] = y;
        nrm += y * y;
      }
      nrm = cx_sqrt_(nrm > 1e-300 ? nrm : 1e-300);
      for (uintlen_t s{}; s < d; ++s)
        u[v * d + s] = g[v * d + s] / nrm;
    }
    const double f = potential_at_(a_t);
    rep.alpha = a_t;
    on_progress(semicolor_phase_e::exp_round_v, +round, +f);
    const double prev = rep.potential;
    rep.potential = f;
    const double scale = prev > 1.0 ? prev : 1.0;
    if (!ramped && cx_fabs_(f - prev) <= tol * scale) {
      rep.converged = true;
      break;
    }
  }
  rep.u = std::move(u);
  rep.d = d;
  return rep;
}

// ---------------------------------------------------------------------------
// round_vectors_ : the shared rounding + repair + compaction tail
// ---------------------------------------------------------------------------
// THE CONTRACT. k random unit centers , every vertex takes its best-project
// center ( ties : the lowest center id ) , then the repair pass certifies
// legality and the palette compacts to [ 0 , count ) . The centers share the
// SAME stream as the caller 's vectors ( the seed the caller drew its state
// from -- pass the advanced rng ) .
template <version_t version_v = version_t{}, class R, class On_progress_fn>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
    round_vectors_(const basic_forest_t<version_v, R> &graph, const double *u,
                   uintlen_t d, uintlen_t k, splitmix_rng_t &rng,
                   On_progress_fn &&on_progress) noexcept
  requires requires(semicolor_phase_e phase_v, uintlen_t round_v,
                    double value_v) {
    { on_progress(phase_v, +round_v, +value_v) } noexcept -> std::same_as<void>;
  }
{
  using namespace semicolor_detail_ns;
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  std::vector<uintlen_t> colors(n, uintlen_t(-1));
  if (!n)
    return {std::move(colors), 0};
  if (!k)
    k = 1;
  // the centers : k random unit directions off the same stream
  std::vector<double> centers(uintlen_t(k) * d, 0.0);
  for (uintlen_t j{}; j < k; ++j)
    fill_unit_direction_(std::span(centers).subspan(uintlen_t(j) * d, d), rng);
  for (uintlen_t v{}; v < n; ++v) {
    uintlen_t best = 0;
    double bestv = -std::numeric_limits<double>::infinity();
    for (uintlen_t j{}; j < k; ++j) {
      const double dp =
          dot_(u + uintlen_t(v) * d, centers.data() + uintlen_t(j) * d, d);
      if (dp > bestv) {
        bestv = dp;
        best = j;
      }
    }
    colors[v] = best;
  }
  uintlen_t color_count = k;
  repair_monochromatic_edges<version_v>(
      graph, colors, color_count, std::forward<On_progress_fn>(on_progress));
  // the closing compaction : the used palette to [ 0 , count )
  std::vector<uintlen_t> vals = colors;
  std::ranges::sort(vals);
  vals.erase(std::ranges::unique(vals).begin(), vals.end());
  std::vector<uintlen_t> remap(
      (color_count > vals.size() ? color_count : vals.size()) + 1,
      uintlen_t(-1));
  for (uintlen_t i{}; i < vals.size(); ++i)
    remap[vals[i]] = i;
  for (uintlen_t &c : colors)
    c = remap[c];
  return {std::move(colors), uintlen_t(vals.size())};
}

// ---------------------------------------------------------------------------
// color_graph_sdp_events : the KMS pipeline 's public events face
// ---------------------------------------------------------------------------
template <version_t version_v = version_t{}, class T, class On_progress_fn>
MJZ_CX_FN sdp_coloring_report_t<version_v>
    color_graph_sdp_events(const basic_forest_t<version_v, T> &graph,
                           On_progress_fn &&on_progress,
                           uint64_t seed = 0x5EEDC0DEull) noexcept
  requires requires(semicolor_phase_e phase_v, uintlen_t round_v,
                    double value_v) {
    { on_progress(phase_v, +round_v, +value_v) } noexcept -> std::same_as<void>;
  }
{
  sdp_coloring_report_t<version_v> rep{};
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  rep.colors.assign(n, uintlen_t(-1));
  if (!n) {
    rep.count = 0;
    return rep;
  }
  if (!uintlen_t(std::ranges::size(graph.edges))) { // no edges : one color
    for (uintlen_t i{}; i < n; ++i)
      rep.colors[i] = 0;
    rep.count = 1;
    return rep;
  }
  // 1. the vector ( 3 + eps ) -coloring SDP feasibility
  auto vc = find_vector_coloring<version_v>(
      graph, -0.5 + semicolor_edge_slack_v, uintlen_t(0), on_progress);
  rep.sdp_tau = vc.tau;
  rep.sdp_iters = vc.iters;
  rep.sdp_converged = vc.converged;
  // 2-4. the Wigderson reduction + the capture rounding + the recursion
  using progress_t = std::remove_cvref_t<On_progress_fn>;
  kms_engine_t<version_v, T, progress_t> engine{};
  engine.graph = &graph;
  engine.vc = &vc;
  engine.rng = splitmix_rng_t{seed};
  engine.color = &rep.colors;
  engine.n_top = n;
  engine.depth_cap =
      uintlen_t(4 * std::bit_width(n > 1 ? n - 1 : uintlen_t(1))) + 16;
  engine.report = &rep;
  engine.on_progress = &on_progress;
  std::vector<uintlen_t> S(n, 0);
  for (uintlen_t i{}; i < n; ++i)
    S[i] = i;
  engine.color_set_(std::move(S), 0);
  // the safety net + the compaction ( never expected to fire )
  uintlen_t count = engine.next_color ? engine.next_color : 1;
  rep.repairs = repair_monochromatic_edges<version_v>(graph, rep.colors, count,
                                                      on_progress);
  std::vector<uintlen_t> vals = rep.colors;
  std::ranges::sort(vals);
  vals.erase(std::ranges::unique(vals).begin(), vals.end());
  std::vector<uintlen_t> remap((count > vals.size() ? count : vals.size()) + 1,
                               uintlen_t(-1));
  for (uintlen_t i{}; i < vals.size(); ++i)
    remap[vals[i]] = i;
  for (uintlen_t &c : rep.colors)
    c = remap[c];
  rep.count = uintlen_t(vals.size());
  return rep;
}

// the plain KMS face : the dummy callback , the color.hpp pair answer .
template <version_t version_v = version_t{}, class T>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
    color_graph_sdp(const basic_forest_t<version_v, T> &graph,
                    uint64_t seed = 0x5EEDC0DEull) noexcept {
  dummy_lambda_t dum{};
  auto rep = color_graph_sdp_events<version_v>(graph, dum, seed);
  return {std::move(rep.colors), rep.count};
}

// ---------------------------------------------------------------------------
// color_graph_sdp_exponential_events : the exponential relaxation 's face
// ---------------------------------------------------------------------------
// THE CONTRACT. color_count = 0 derives the palette from the init 's own
// book : the greedy seed answers the DSATUR count ( the tight k_g <=
// maxdeg + 1 ceiling , already computed ) , the sphere seed the degree
// upper bound ( max clean out-degree + 1 -- the first-fit ceiling ,
// junk-tolerant in-kernel ) ; an explicit k overrides it . alpha / eta /
// rounds / tol are the descent 's knobs ( 5 / 0.05 / 128 / 1e-6 the
// defaults , the spec 's alpha ) ; init / schedule / init_noise /
// alpha_low / alpha_high are the experiment 's knobs ( the sphere / the
// fixed defaults -- the greedy-seeded low_to_high face the ask spells ) .
// The centers continue the SAME splitmix stream the descent seeded ( the
// rng threads through the kernel by reference ) .
template <version_t version_v = version_t{}, class T, class On_progress_fn>
MJZ_CX_FN exp_coloring_report_t<version_v> color_graph_sdp_exponential_events(
    const basic_forest_t<version_v, T> &graph, uintlen_t color_count,
    On_progress_fn &&on_progress, uint64_t seed = 0x5EEDC0DEull,
    double alpha = 5.0, double eta = semicolor_default_eta_v,
    uintlen_t max_rounds = semicolor_default_rounds_v,
    double tol = semicolor_default_tol_v,
    exp_init_e init = exp_init_e::sphere_v,
    exp_alpha_schedule_e schedule = exp_alpha_schedule_e::fixed_v,
    double init_noise = 0.0, double alpha_low = semicolor_exp_alpha_low_v,
    double alpha_high = semicolor_exp_alpha_high_v) noexcept
  requires requires(semicolor_phase_e phase_v, uintlen_t round_v,
                    double value_v) {
    { on_progress(phase_v, +round_v, +value_v) } noexcept -> std::same_as<void>;
  }
{
  const uintlen_t n = uintlen_t(std::ranges::size(graph.range()));
  splitmix_rng_t rng{seed};
  auto rep = descend_exponential_potential<version_v>(
      graph, alpha, eta, max_rounds, tol, rng, on_progress, init, schedule,
      init_noise, alpha_low, alpha_high);
  if (!n) {
    rep.count = 0;
    return rep;
  }
  if (!rep.u.empty()) {
    // the rounding : the centers continue the descent 's own stream
    if (!color_count) {
      if (init == exp_init_e::greedy_one_hot_v && rep.d) {
        // the seed 's own count -- the tight k_g palette ( <= the degree
        // bound by the first-fit ceiling , computed junk-tolerant where
        // color.hpp 's greedy reads the rows raw )
        color_count = rep.d;
      } else {
        // the degree upper bound ( max clean out-degree + 1 -- the
        // first-fit ceiling ) : junk-tolerant and allocation-free
        auto adjs = graph.range();
        const uintlen_t nn = uintlen_t(std::ranges::size(adjs));
        uintlen_t maxdeg{};
        for (uintlen_t v{}; v < nn; ++v) {
          uintlen_t dv{};
          for (uintlen_t w : adjs[v])
            if (w < nn && w != v)
              ++dv;
          maxdeg = (maxdeg > dv) ? maxdeg : dv;
        }
        color_count = maxdeg + 1;
      }
    }
    auto [colors, count] = round_vectors_<version_v>(
        graph, rep.u.data(), rep.d, color_count, rng, on_progress);
    rep.colors = std::move(colors);
    rep.count = count;
  } else {
    // no edges to separate : the trivial one-palette coloring
    rep.colors.assign(n, 0);
    rep.count = 1;
  }
  return rep;
}

// the plain exponential face : the dummy callback , the color.hpp pair
// answer .
template <version_t version_v = version_t{}, class T>
MJZ_CX_FN pair_t<std::vector<uintlen_t>, uintlen_t>
    color_graph_sdp_exponential(const basic_forest_t<version_v, T> &graph,
                                uintlen_t color_count = 0,
                                uint64_t seed = 0x5EEDC0DEull) noexcept {
  dummy_lambda_t dum{};
  auto rep = color_graph_sdp_exponential_events<version_v>(graph, color_count,
                                                           dum, seed);
  return {std::move(rep.colors), rep.count};
}

} // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_semicolor_FILE_
