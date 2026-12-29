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
SOFTWARE.*/

// s116_semicolor_family.hpp -- THE SEMICOLOR FAMILY ROUND ( the s116
// ask batch ) : the SDP semicolor family 's 23 faces out of opt/
// semicolor.hpp , every one driven DIRECTLY -- the math kernels
// ( cx_fabs_ / cx_floor_ / cx_ceil_ / cx_sqrt_ / cx_exp_ ) vs my own
// floor / ceil / sqrt / exp arithmetic mirrors ( the negative
// fractional band truncs -- the header 's own weakness note -- and
// the exp guards past the honest window ) , the splitmix rng
// ( uniform01 / approx_normal01 ) vs my golden-gamma stream mirror ,
// dot_ / fill_unit_direction_ vs the plain sums + the replayed
// stream , collect_edge_pairs_ vs my row walk ,
// greedy_saturation_color_ vs my independent used-set greedy mirror ,
// run_jacobi_eigen_ vs the algebraic invariants , find_vector_coloring
// ( MY tau off the factored rows , the C5 pin ) ,
// repair_monochromatic_edges vs my epoch-free repair mirror , the
// three kms_engine_t faces on a hand-built engine ( the struct spells
// no private member -- bipartite_two_color_ / capture_colors_ /
// color_set_ driven straight ) , descend_exponential_potential ( the
// sphere / seed / ramp / noise knobs , the one-hot F0 == | E | pin ) ,
// round_vectors_ and the four public faces color_graph_sdp ( _events )
// + color_graph_sdp_exponential ( _events ) vs the legality / bounds /
// determinism / events-vs-plain differentials . the degenerates ride
// every arm -- the empty graph , the lone + the self-loop node , the
// cliques , the zero / one color knobs -- and the junk rows ( -1 +
// out-of-range + self loops + parallel arcs ) ride the shared
// undirected board ( the family 's CSR contract skips them everywhere ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s116_semicolor_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s116_semicolor_family_FILE_

#include "../../../opt/semicolor.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

// the exact double pins ( the rng stream , the one-hot F0 identity ,
// the ramp end alphas , the same-seed bit equality ) -- the
// float-equal face stays off for the section .
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

static void s116_semicolor_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s116]\n");

  // the shared events callback -- ONE named local , every events face
  // of the round rides this instantiation ( the empty-dead discipline )
  uintlen_t pocs_ev{}, exp_ev{}, repair_ev{}, other_ev{};
  auto cb = [&](semicolor_phase_e ph, uintlen_t, double) noexcept {
    if (ph == semicolor_phase_e::pocs_round_v)
      ++pocs_ev;
    else if (ph == semicolor_phase_e::exp_round_v)
      ++exp_ev;
    else if (ph == semicolor_phase_e::repair_v)
      ++repair_ev;
    else
      ++other_ev;
  };
  using cb_t = decltype(cb);

  // my own golden-gamma splitmix mirror -- the stream spelled plain
  const auto mirror_next_ = [](uint64_t &s_) noexcept -> uint64_t {
    s_ += 0x9E3779B97F4A7C15ull;
    uint64_t z = s_;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
  };
  const auto mirror_uni_ = [&](uint64_t &s_) noexcept -> double {
    return double(mirror_next_(s_) >> 11) * 0x1.0p-53;
  };
  const auto mirror_norm_ = [&](uint64_t &s_) noexcept -> double {
    double acc = -6.0;
    for (uintlen_t i{}; i < 12; ++i)
      acc += mirror_uni_(s_);
    return acc;
  };

  // the shared undirected junk board : the symmetric twins + the
  // parallel arcs + the self loops + the out-of-range / none rows
  const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 8, seed)); // 2..9
  std::vector<std::vector<uintlen_t>> adj(sn);
  for (uintlen_t k{}, draws = uintlen_t(2 + 2 * g_div.mod(rng(), sn, seed));
       k < draws; ++k) {
    const uintlen_t u = uintlen_t(g_div.mod(rng(), sn, seed));
    const uintlen_t v = uintlen_t(g_div.mod(rng(), sn, seed));
    if (u == v)
      continue;
    adj[u].push_back(v);
    adj[v].push_back(u);
    if (g_div.mod(rng(), 4, seed) == 0) { // the parallel twin
      adj[u].push_back(v);
      adj[v].push_back(u);
    }
  }
  bool live_{};
  for (uintlen_t u{}; u < sn; ++u) // the liveness pin : one clean arc
    for (uintlen_t v : adj[u])
      if (v < sn && u < v)
        live_ = true;
  if (!live_) {
    adj[0].push_back(1);
    adj[1].push_back(0);
  }
  for (uintlen_t b{}; b < sn; ++b) {
    if (g_div.mod(rng(), 3, seed) == 0)
      adj[b].push_back(b); // the self loop
    if (g_div.mod(rng(), 3, seed) == 0)
      adj[b].push_back(sn + 1); // the out-of-range junk
    if (g_div.mod(rng(), 3, seed) == 0)
      adj[b].push_back(uintlen_t(-1)); // the none_v junk
  }
  const auto sg = make_basic_forest<pi_version_v>(adj);
  // my clean pair stream ( the u < v walk , every parallel arc its own
  // term ) -- the round 's edge oracle
  std::vector<pair_t<uintlen_t, uintlen_t>> mypairs{};
  for (uintlen_t u{}; u < sn; ++u)
    for (uintlen_t v : adj[u])
      if (v < sn && u < v)
        mypairs.push_back({u, v});
  const uint64_t sdp_seed = rng();

  // the degenerate forests + the clique , shared across the arms
  const auto eforest =
      make_basic_forest<pi_version_v>(std::vector<std::vector<uintlen_t>>{});
  const auto sforest = make_basic_forest<pi_version_v>(
      std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{}});
  const auto oforest = make_basic_forest<pi_version_v>(
      std::vector<std::vector<uintlen_t>>{std::vector<uintlen_t>{0}});
  std::vector<std::vector<uintlen_t>> k5(5);
  for (uintlen_t a{}; a < 5; ++a)
    for (uintlen_t b{}; b < 5; ++b)
      if (a != b)
        k5[a].push_back(b);
  const auto k5f = make_basic_forest<pi_version_v>(k5);

  // my independent dsatur mirror ( the used-set spelling -- the lib 's
  // presence-bit rows never consulted ) : the max ( saturation , clean
  // arc degree ) pick , the ties by the lowest id , the smallest free
  // slot -- the s116e / s116j oracle
  const auto dsatur_mirror_ =
      [](const std::vector<std::vector<uintlen_t>> &rows) {
        const uintlen_t m = uintlen_t(rows.size());
        std::vector<uintlen_t> cols(m, uintlen_t(-1));
        uintlen_t count{};
        for (uintlen_t pick{}; pick < m; ++pick) {
          uintlen_t v = uintlen_t(-1), bsat{}, bdeg{};
          for (uintlen_t x{}; x < m; ++x) {
            if (cols[x] != uintlen_t(-1))
              continue;
            uintlen_t dv{};
            std::vector<uintlen_t> used{};
            for (uintlen_t w : rows[x]) {
              if (w >= m || w == x)
                continue;
              ++dv; // every clean arc counts , the parallels too
              if (cols[w] == uintlen_t(-1) ||
                  std::find(used.begin(), used.end(), cols[w]) != used.end())
                continue;
              used.push_back(cols[w]);
            }
            const uintlen_t sv = uintlen_t(used.size());
            if (v == uintlen_t(-1) || sv > bsat || (sv == bsat && dv > bdeg)) {
              v = x;
              bsat = sv;
              bdeg = dv;
            }
          }
          uintlen_t c_{}; // the smallest slot free of the live colors
          for (;; ++c_) {
            bool taken{};
            for (uintlen_t w : rows[v])
              if (w < m && w != v && cols[w] != uintlen_t(-1) &&
                  cols[w] == c_) {
                taken = true;
                break;
              }
            if (!taken)
              break;
          }
          cols[v] = c_;
          if (c_ + 1 > count)
            count = c_ + 1;
        }
        return std::pair<std::vector<uintlen_t>, uintlen_t>{cols, count};
      };
  const auto dsm_ = dsatur_mirror_(adj);
  const std::vector<uintlen_t> &wl_ = dsm_.first;
  const uintlen_t wc_ = dsm_.second;

  // the hand vector board : 16 rows , d = 2 , the angle-drawn unit
  // rows -- the engine + the rounding arms ride it ( every board of
  // the round fits under 16 rows )
  vector_coloring_t<pi_version_v> hvc{};
  hvc.d = 2;
  hvc.u.assign(32, 0.0);
  for (uintlen_t v{}; v < 16; ++v) {
    const double ang = double(g_div.mod(rng(), 629, seed)) / 100.0;
    hvc.u[uintlen_t(v) * 2] = std::cos(ang);
    hvc.u[uintlen_t(v) * 2 + 1] = std::sin(ang);
  }

  // ( s116a ) the math kernels vs my own arithmetic mirrors -- the
  // banded floor / ceil ( the negative fractional band truncs , the
  // cx_ceil_ mirror onto the positive side ) , the self-answering
  // sqrt faces , the exp on its honest window with the guards past it
  // . the degenerate menu ( the zeros , the denormal , the 2^52 band ,
  // the powers , the infinities , the nan , the guard fringes ) + the
  // drawn jitter .
  {
    const double inf_v = std::numeric_limits<double>::infinity();
    const double nan_v = std::numeric_limits<double>::quiet_NaN();
    const double menu[] = {0.0,
                           -0.0,
                           1.0,
                           -1.0,
                           2.5,
                           -2.5,
                           3.75,
                           -0.5,
                           0.25,
                           1.5,
                           -1.25,
                           6.0,
                           -6.5,
                           0.125,
                           1e-300,
                           -1e-300,
                           1e300,
                           -1e300,
                           4.9e-324,
                           4503599627370496.0,
                           -4503599627370496.0,
                           708.0,
                           -708.0,
                           710.5,
                           -747.5,
                           inf_v,
                           -inf_v,
                           nan_v};
    const auto kernel_check_ = [&](double v) {
      if (v != v) { // the nan face : every kernel answers itself
        if (semicolor_detail_ns::cx_fabs_(v) ==
                semicolor_detail_ns::cx_fabs_(v) ||
            semicolor_detail_ns::cx_floor_(v) ==
                semicolor_detail_ns::cx_floor_(v) ||
            semicolor_detail_ns::cx_sqrt_(v) ==
                semicolor_detail_ns::cx_sqrt_(v) ||
            semicolor_detail_ns::cx_exp_(v) == semicolor_detail_ns::cx_exp_(v))
          fail("semicolor-kernel-nan", seed);
        g_checks++;
        return;
      }
      if (!(semicolor_detail_ns::cx_fabs_(v) == std::fabs(v)))
        fail("semicolor-fabs", seed);
      const double wf_ =
          (v <= -1.0 && std::floor(v) != v) ? std::trunc(v) : std::floor(v);
      if (!(semicolor_detail_ns::cx_floor_(v) == wf_))
        fail("semicolor-floor", seed);
      const double wc2_ =
          (v >= 1.0 && std::ceil(v) != v) ? std::trunc(v) : std::ceil(v);
      if (!(semicolor_detail_ns::cx_ceil_(v) == wc2_))
        fail("semicolor-ceil", seed);
      if (v == inf_v || !(v > 0.0)) { // the self-answering sqrt faces
        if (!(semicolor_detail_ns::cx_sqrt_(v) == v))
          fail("semicolor-sqrt-self", seed);
      } else {
        const double ws_ = std::sqrt(v);
        if (!(std::fabs(semicolor_detail_ns::cx_sqrt_(v) - ws_) <=
              1e-9 * (ws_ > 1.0 ? ws_ : 1.0)))
          fail("semicolor-sqrt", seed);
      }
      if (v > 710.0) { // the over guard
        if (!(semicolor_detail_ns::cx_exp_(v) == inf_v))
          fail("semicolor-exp-over", seed);
      } else if (v < -746.0) { // the under guard
        if (!(semicolor_detail_ns::cx_exp_(v) == 0.0))
          fail("semicolor-exp-under", seed);
      } else { // the honest window
        const double we_ = std::exp(v);
        if (!(std::fabs(semicolor_detail_ns::cx_exp_(v) - we_) <=
              1e-9 * (we_ > 1.0 ? we_ : 1.0)))
          fail("semicolor-exp", seed);
      }
      g_checks++;
    };
    for (double v : menu)
      kernel_check_(v);
    for (uintlen_t k{}; k < 24; ++k) // the drawn jitter ( the honest
      // window only -- the k-guards flush the subnormal band )
      kernel_check_(double(g_div.mod(rng(), 1401, seed)) - 700.0 +
                    double(g_div.mod(rng(), 977, seed)) / 977.0);
  }

  // ( s116b ) the rng stream vs my own golden-gamma mirror -- the same
  // arithmetic spelled the same way answers the same bits ( the
  // cross-box determinism gate ) . the degenerate states : 0 , the
  // all-ones , the golden gamma itself .
  {
    for (const uint64_t sd :
         {seed, uint64_t(0), ~uint64_t(0), uint64_t(0x9E3779B97F4A7C15)}) {
      splitmix_rng_t lib{sd};
      uint64_t ms = sd;
      for (uintlen_t k{}; k < 33; ++k) {
        const double lu = lib.uniform01();
        const double mu = mirror_uni_(ms);
        if (!(lu == mu))
          fail("semicolor-rng-uniform", seed);
        if (!(lu >= 0.0 && lu < 1.0))
          fail("semicolor-rng-range", seed);
      }
      for (uintlen_t k{}; k < 7; ++k) {
        const double ln = lib.approx_normal01();
        const double mn = mirror_norm_(ms);
        if (!(ln == mn))
          fail("semicolor-rng-normal", seed);
        if (!(ln >= -6.0 && ln <= 6.0))
          fail("semicolor-rng-normal-range", seed);
      }
      g_checks++;
    }
  }

  // ( s116c ) dot_ ( the plain-order sum + the empty-d pin ) +
  // fill_unit_direction_ ( the replayed stream : the raw coordinates ,
  // the returned norm vs my own sqrt , the unit rows -- d = 1 too ) .
  {
    double a[5]{}, b[5]{};
    for (double &x : a)
      x = double(g_div.mod(rng(), 1001, seed)) / 101.0 - 5.0;
    for (double &x : b)
      x = double(g_div.mod(rng(), 1001, seed)) / 101.0 - 5.0;
    double want{};
    for (uintlen_t i{}; i < 5; ++i)
      want += a[i] * b[i];
    if (!(semicolor_detail_ns::dot_(a, b, 5) == want))
      fail("semicolor-dot", seed);
    if (!(semicolor_detail_ns::dot_(a, b, 0) == 0.0))
      fail("semicolor-dot-empty", seed);
    g_checks += 2;
    for (const uintlen_t d :
         {uintlen_t(1), uintlen_t(2), uintlen_t(3), uintlen_t(7)}) {
      std::vector<double> dst(d, 0.0);
      splitmix_rng_t lib{seed ^ 0xd1ceBEEFull};
      const double nrm = semicolor_detail_ns::fill_unit_direction_(
          std::span<double>(dst), lib);
      uint64_t ms = seed ^ 0xd1ceBEEFull; // my replay of the same stream
      std::vector<double> raw(d, 0.0);
      double n2{};
      for (uintlen_t i{}; i < d; ++i) {
        raw[i] = mirror_norm_(ms);
        n2 += raw[i] * raw[i];
      }
      const double wnr = std::sqrt(n2);
      if (!(std::fabs(nrm - wnr) <= 1e-9 * (wnr > 1.0 ? wnr : 1.0)))
        fail("semicolor-unit-norm", seed);
      for (uintlen_t i{}; i < d; ++i)
        if (!(std::fabs(dst[i] * wnr - raw[i]) <=
              1e-9 * (std::fabs(raw[i]) > 1.0 ? std::fabs(raw[i]) : 1.0)))
          fail("semicolor-unit-comp", seed);
      double ss{};
      for (double e_ : dst)
        ss += e_ * e_;
      if (!(std::fabs(ss - 1.0) <= 1e-9))
        fail("semicolor-unit-length", seed);
      g_checks++;
    }
  }

  // ( s116d ) collect_edge_pairs_ : the unique-arc pair stream ( from <
  // to , the mirror half + the self loops + the junk targets skipped ,
  // every parallel arc its own term ) vs my own row walk . the
  // degenerates : the empty board , the lone node , the self-loop node ,
  // the K5 ( the 10 canonical pairs ) .
  {
    const auto pairs_mirror_ =
        [](const std::vector<std::vector<uintlen_t>> &rows) {
          const uintlen_t m = uintlen_t(rows.size());
          std::vector<pair_t<uintlen_t, uintlen_t>> want{};
          for (uintlen_t u{}; u < m; ++u)
            for (uintlen_t v : rows[u])
              if (v < m && u < v)
                want.push_back({u, v});
          return want;
        };
    if (!(semicolor_detail_ns::collect_edge_pairs_<pi_version_v>(sg) ==
          pairs_mirror_(adj)))
      fail("semicolor-pairs", seed);
    g_checks++;
    if (!semicolor_detail_ns::collect_edge_pairs_<pi_version_v>(eforest)
             .empty())
      fail("semicolor-pairs-empty", seed);
    if (!semicolor_detail_ns::collect_edge_pairs_<pi_version_v>(sforest)
             .empty())
      fail("semicolor-pairs-single", seed);
    if (!semicolor_detail_ns::collect_edge_pairs_<pi_version_v>(oforest)
             .empty())
      fail("semicolor-pairs-self-loop", seed);
    const auto k5p =
        semicolor_detail_ns::collect_edge_pairs_<pi_version_v>(k5f);
    if (!(k5p.size() == 10 && k5p == pairs_mirror_(k5)))
      fail("semicolor-pairs-clique", seed);
    g_checks += 4;
  }

  // ( s116e ) greedy_saturation_color_ vs my independent used-set
  // mirror + the clean-arc legality + the first-fit ceiling . the
  // degenerates : the empty board , the lone node , the self-loop node ,
  // the K5 ( all distinct , count 5 ) .
  {
    const auto [labels, cnt] =
        semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(sg);
    if (labels != wl_ || cnt != wc_)
      fail("semicolor-dsatur", seed);
    uintlen_t maxdeg{};
    for (uintlen_t u{}; u < sn; ++u) {
      uintlen_t du{};
      for (uintlen_t w : adj[u])
        if (w < sn && w != u)
          ++du;
      maxdeg = (maxdeg > du) ? maxdeg : du;
      for (uintlen_t w : adj[u])
        if (w < sn && w != u && labels[u] == labels[w])
          fail("semicolor-dsatur-legal", seed);
    }
    if (!(cnt >= 1 && cnt <= maxdeg + 1))
      fail("semicolor-dsatur-ceiling", seed);
    g_checks += 3;
    const auto [el_, ec_] =
        semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(eforest);
    if (!el_.empty() || ec_)
      fail("semicolor-dsatur-empty", seed);
    const auto [sl_, sc_] =
        semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(sforest);
    if (!(sc_ == 1 && sl_.size() == 1))
      fail("semicolor-dsatur-single", seed);
    const auto [ol_, oc_] =
        semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(oforest);
    if (!(oc_ == 1 && ol_.size() == 1 && ol_[0] == 0))
      fail("semicolor-dsatur-self-loop", seed);
    const auto [kl_, kc_] =
        semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(k5f);
    if (!(kc_ == 5 && kl_ == dsatur_mirror_(k5).first))
      fail("semicolor-dsatur-clique", seed);
    g_checks += 4;
  }

  // ( s116f ) run_jacobi_eigen_ vs the algebraic invariants -- the
  // orthonormal q columns , the eigen equation A q_k == w_k q_k ( the
  // kernel takes its matrix BY VALUE , my caller copy the oracle ) , the
  // trace + the frobenius spectrum pins . the degenerates : n = 0 ,
  // n = 1 , the exact diagonal ( the identity q , no rotation fires ) ,
  // the zero matrix .
  {
    const uintlen_t kn = uintlen_t(2 + g_div.mod(rng(), 4, seed)); // 2..5
    std::vector<double> mat((uintlen_t)(kn)*kn, 0.0);
    for (uintlen_t i{}; i < kn; ++i)
      for (uintlen_t j{i}; j < kn; ++j) {
        const double val = double(g_div.mod(rng(), 21, seed)) / 2.0 - 5.0;
        mat[uintlen_t(i) * kn + j] = val;
        mat[uintlen_t(j) * kn + i] = val;
      }
    double frob{};
    for (double x : mat)
      frob += x * x;
    const auto ed =
        semicolor_detail_ns::run_jacobi_eigen_<pi_version_v>(mat, kn);
    if (ed.w.size() != kn || ed.q.size() != uintlen_t(kn) * kn)
      fail("semicolor-jacobi-shape", seed);
    for (uintlen_t aa{}; aa < kn; ++aa) // the orthonormal columns
      for (uintlen_t bb{}; bb < kn; ++bb) {
        double d_{};
        for (uintlen_t i{}; i < kn; ++i)
          d_ += ed.q[uintlen_t(i) * kn + aa] * ed.q[uintlen_t(i) * kn + bb];
        if (!(std::fabs(d_ - (aa == bb ? 1.0 : 0.0)) <= 1e-6))
          fail("semicolor-jacobi-ortho", seed);
      }
    double tr_w{}, tr_a{}, fw{};
    for (uintlen_t i{}; i < kn; ++i) {
      tr_w += ed.w[i];
      tr_a += mat[uintlen_t(i) * kn + i];
      for (uintlen_t k_{}; k_ < kn; ++k_) { // the eigen equation
        double lhs{};
        for (uintlen_t j{}; j < kn; ++j)
          lhs += mat[uintlen_t(i) * kn + j] * ed.q[uintlen_t(j) * kn + k_];
        if (!(std::fabs(lhs - ed.w[k_] * ed.q[uintlen_t(i) * kn + k_]) <=
              1e-7 * (1.0 + frob)))
          fail("semicolor-jacobi-eigen", seed);
      }
    }
    for (double w_ : ed.w)
      fw += w_ * w_;
    if (!(std::fabs(tr_w - tr_a) <= 1e-7 * (1.0 + std::fabs(tr_a))))
      fail("semicolor-jacobi-trace", seed);
    if (!(std::fabs(fw - frob) <= 1e-6 * (1.0 + frob)))
      fail("semicolor-jacobi-frob", seed);
    g_checks += 5;
    const auto ed0 = semicolor_detail_ns::run_jacobi_eigen_<pi_version_v>(
        std::vector<double>{}, 0);
    if (!ed0.w.empty() || !ed0.q.empty())
      fail("semicolor-jacobi-empty", seed);
    const auto ed1 = semicolor_detail_ns::run_jacobi_eigen_<pi_version_v>(
        std::vector<double>{3.5}, 1);
    if (!(ed1.w.size() == 1 && ed1.w[0] == 3.5 && ed1.q[0] == 1.0))
      fail("semicolor-jacobi-one", seed);
    const auto edd = semicolor_detail_ns::run_jacobi_eigen_<pi_version_v>(
        std::vector<double>{2.0, 0.0, 0.0, 0.0, -3.0, 0.0, 0.0, 0.0, 0.5}, 3);
    for (uintlen_t i{}; i < 3; ++i) {
      if (!(edd.w[i] == (i == 0 ? 2.0 : (i == 1 ? -3.0 : 0.5))))
        fail("semicolor-jacobi-diag", seed);
      for (uintlen_t j{}; j < 3; ++j)
        if (!(edd.q[uintlen_t(i) * 3 + j] == (i == j ? 1.0 : 0.0)))
          fail("semicolor-jacobi-diag-q", seed);
    }
    const auto edz = semicolor_detail_ns::run_jacobi_eigen_<pi_version_v>(
        std::vector<double>(4, 0.0), 2);
    for (double w_ : edz.w)
      if (!(w_ == 0.0))
        fail("semicolor-jacobi-zero", seed);
    g_checks += 4;
  }

  // ( s116g ) find_vector_coloring : the POCS kernel -- the empty board
  // ( no vectors , no rounds , tau -1 ) , the live board ( the unit
  // rows , MY tau -- the worst clean-pair dot recomputed off the
  // factored rows -- the pocs stream , the same-call determinism ) ,
  // the C5 pin ( vector-3-colorable : the tau under the target -- a
  // clique 's would not ) .
  {
    const auto vc0 = find_vector_coloring<pi_version_v>(eforest, -0.49, 4, cb);
    if (vc0.iters != 0 || vc0.d != 0 || !vc0.u.empty() || !(vc0.tau == -1.0))
      fail("semicolor-vc-empty", seed);
    g_checks++;
    const uintlen_t pocs_before = pocs_ev;
    const auto vc = find_vector_coloring<pi_version_v>(sg, -0.49, 3, cb);
    if (!(vc.d >= 1 && vc.u.size() == uintlen_t(sn) * vc.d && vc.iters <= 3))
      fail("semicolor-vc-shape", seed);
    for (uintlen_t v{}; v < sn; ++v) { // the unit rows
      double ss{};
      for (uintlen_t s_{}; s_ < vc.d; ++s_)
        ss += vc.u[uintlen_t(v) * vc.d + s_] * vc.u[uintlen_t(v) * vc.d + s_];
      if (!(std::fabs(ss - 1.0) <= 1e-6))
        fail("semicolor-vc-unit", seed);
    }
    double mytau{-1.0}; // MY tau off the factored rows
    for (const auto [u, v] : mypairs) {
      double d_{};
      for (uintlen_t s_{}; s_ < vc.d; ++s_)
        d_ += vc.u[uintlen_t(u) * vc.d + s_] * vc.u[uintlen_t(v) * vc.d + s_];
      if (d_ > mytau)
        mytau = d_;
    }
    if (!(std::fabs(vc.tau - mytau) <= 1e-9 * (1.0 + std::fabs(mytau))))
      fail("semicolor-vc-tau", seed);
    if (!(pocs_ev > pocs_before))
      fail("semicolor-vc-events", seed);
    const auto vc2 = find_vector_coloring<pi_version_v>(sg, -0.49, 3, cb);
    if (vc2.u != vc.u || vc2.iters != vc.iters || !(vc2.tau == vc.tau))
      fail("semicolor-vc-determinism", seed);
    g_checks += 4;
    const auto c5f =
        make_basic_forest<pi_version_v>(std::vector<std::vector<uintlen_t>>{
            {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}});
    const auto vc5 = find_vector_coloring<pi_version_v>(c5f, -0.49, 4, cb);
    if (!vc5.iters || !vc5.d ||
        !(vc5.tau <= -0.5 + semicolor_edge_slack_v + 1e-6))
      fail("semicolor-vc-c5", seed);
    g_checks++;
  }

  // ( s116h ) repair_monochromatic_edges vs MY repair mirror -- the
  // ascending conflicted walk , the smallest free slot w.r.t. the live
  // neighbor colors , the fresh color past the palette , the
  // belt-and-braces re-check ( the epoch stamps mirrored with plain
  // used-set scans ) . the broken board : the drawn colors + the
  // uncolored -1 slots + the junk rows . the degenerates : the K4
  // all-zero , the empty board , the all -1 board .
  {
    const auto repair_mirror_ =
        [](const std::vector<std::vector<uintlen_t>> &rows,
           const std::vector<uintlen_t> &in_cols, uintlen_t in_count) {
          const uintlen_t m = uintlen_t(rows.size());
          std::vector<uintlen_t> cols = in_cols;
          uintlen_t count = in_count, repairs{};
          bool dirty{true};
          while (dirty) {
            dirty = false;
            uintlen_t round_repairs{};
            for (uintlen_t v{}; v < m; ++v) {
              if (cols[v] == uintlen_t(-1))
                continue;
              bool conflict{};
              for (uintlen_t u : rows[v])
                if (u < m && u != v && cols[u] == cols[v]) {
                  conflict = true;
                  break;
                }
              if (!conflict)
                continue;
              uintlen_t pick = count; // the fresh color when none free
              for (uintlen_t c_{}; c_ < count; ++c_) {
                bool taken{};
                for (uintlen_t u : rows[v])
                  if (u < m && u != v && cols[u] != uintlen_t(-1) &&
                      cols[u] == c_) {
                    taken = true;
                    break;
                  }
                if (!taken) {
                  pick = c_;
                  break;
                }
              }
              cols[v] = pick;
              if (pick + 1 > count)
                count = pick + 1;
              ++round_repairs;
            }
            if (round_repairs) {
              repairs += round_repairs;
              dirty = true; // the re-check : hostile rows only
            }
          }
          return std::tuple<std::vector<uintlen_t>, uintlen_t, uintlen_t>{
              cols, count, repairs};
        };
    const uintlen_t kc = uintlen_t(1 + g_div.mod(rng(), 4, seed)); // 1..4
    std::vector<uintlen_t> broken(sn);
    for (uintlen_t &c_ : broken) {
      c_ = uintlen_t(g_div.mod(rng(), kc, seed));
      if (g_div.mod(rng(), 5, seed) == 0)
        c_ = uintlen_t(-1); // the uncolored slot
    }
    std::vector<uintlen_t> lib_cols = broken;
    uintlen_t lib_count = kc;
    const uintlen_t repair_before = repair_ev;
    const uintlen_t got =
        repair_monochromatic_edges<pi_version_v>(sg, lib_cols, lib_count, cb);
    const auto [mc_, mcnt_, mrep_] = repair_mirror_(adj, broken, kc);
    if (lib_cols != mc_ || lib_count != mcnt_ || got != mrep_)
      fail("semicolor-repair", seed);
    if (!(repair_ev > repair_before))
      fail("semicolor-repair-event", seed);
    for (uintlen_t u{}; u < sn; ++u) { // the legality + the range
      if (lib_cols[u] != uintlen_t(-1) && lib_cols[u] >= lib_count)
        fail("semicolor-repair-range", seed);
      for (uintlen_t w : adj[u])
        if (w < sn && w != u && lib_cols[u] != uintlen_t(-1) &&
            lib_cols[w] == lib_cols[u])
          fail("semicolor-repair-legal", seed);
    }
    g_checks += 3;
    { // the degenerates
      const std::vector<std::vector<uintlen_t>> k4rows{
          {1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}};
      const auto k4f_ = make_basic_forest<pi_version_v>(k4rows);
      std::vector<uintlen_t> all0(4, 0);
      uintlen_t cnt0 = 1;
      const uintlen_t r4 =
          repair_monochromatic_edges<pi_version_v>(k4f_, all0, cnt0, cb);
      const auto [m4_, mn4_, mr4_] =
          repair_mirror_(k4rows, std::vector<uintlen_t>(4, 0), 1);
      if (all0 != m4_ || cnt0 != mn4_ || r4 != mr4_ || !r4)
        fail("semicolor-repair-k4", seed);
      std::vector<uintlen_t> ec{};
      uintlen_t ecc = 2;
      if (repair_monochromatic_edges<pi_version_v>(eforest, ec, ecc, cb))
        fail("semicolor-repair-empty", seed);
      std::vector<uintlen_t> un(sn, uintlen_t(-1));
      uintlen_t unc = 0;
      if (repair_monochromatic_edges<pi_version_v>(sg, un, unc, cb) || unc)
        fail("semicolor-repair-uncolored", seed);
      g_checks += 3;
    }
  }

  // ( s116i ) the kms engine faces DIRECT -- kms_engine_t spells no
  // private member , so a hand-built engine drives all three straight :
  // bipartite_two_color_ ( my parity-DFS verdict mirror + the
  // proper-2-coloring certificate / the odd-cycle nothing-painted
  // contract ) , capture_colors_ ( the argmax capture vs my own mirror
  // over the centers the call filled , ties to the lowest center ) ,
  // color_set_ ( the full Lemma-5.1 driver : the coverage , the
  // legality , the range , the same-seed determinism , the phases ) .
  {
    const auto make_engine_ =
        [&](const auto &gf, uintlen_t m, std::vector<uintlen_t> &cols,
            sdp_coloring_report_t<pi_version_v> &rep, uint64_t esd) noexcept {
          kms_engine_t<pi_version_v, std::vector<uintlen_t>, cb_t> e_{};
          e_.graph = &gf;
          e_.vc = &hvc;
          e_.rng = splitmix_rng_t{esd};
          e_.color = &cols;
          e_.n_top = m;
          e_.depth_cap = 6;
          e_.report = &rep;
          e_.on_progress = &cb;
          return e_;
        };
    // my own bipartite verdict ( the parity DFS , independently spelled )
    const auto bipartite_mirror_ =
        [](const std::vector<std::vector<uintlen_t>> &rows,
           const std::vector<uintlen_t> &verts) -> bool {
      const uintlen_t m = uintlen_t(rows.size());
      std::vector<uint8_t> in_(m, 0), vis(m, 0), par(m, 0);
      for (uintlen_t v : verts)
        in_[v] = 1;
      std::vector<uintlen_t> stk{};
      for (uintlen_t s : verts) {
        if (vis[s])
          continue;
        vis[s] = 1;
        stk.push_back(s);
        while (!stk.empty()) {
          const uintlen_t x = stk.back();
          stk.pop_back();
          for (uintlen_t y : rows[x])
            if (y < m && in_[y]) {
              if (!vis[y]) {
                vis[y] = 1;
                par[y] = uint8_t(par[x] ^ 1);
                stk.push_back(y);
              } else if (par[y] == par[x])
                return false; // the odd cycle
            }
        }
      }
      return true;
    };
    // the named shapes : the path ( bipartite ) , the C5 + the triangle
    // ( the odd cycles -- nothing painted , nothing spent )
    const std::vector<std::vector<uintlen_t>> bshapes_[] = {
        std::vector<std::vector<uintlen_t>>{{1}, {0, 2}, {1, 3}, {2, 4}, {3}},
        std::vector<std::vector<uintlen_t>>{
            {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}},
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1}}};
    for (const auto &rows : bshapes_) {
      const uintlen_t m = uintlen_t(rows.size());
      const auto gf = make_basic_forest<pi_version_v>(rows);
      std::vector<uintlen_t> cols(m, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep{};
      auto eng = make_engine_(gf, m, cols, rep, seed);
      std::vector<uint8_t> inb(m, 0), seenb(m, 0), parb(m, 0);
      std::vector<uintlen_t> stackb{}, verts(m);
      for (uintlen_t i{}; i < m; ++i)
        verts[i] = i;
      const bool g_ = eng.bipartite_two_color_(verts, inb, seenb, parb, stackb);
      if (g_ != bipartite_mirror_(rows, verts))
        fail("semicolor-bipartite-verdict", seed);
      if (g_) { // the proper 2-coloring certificate on the induced arcs
        if (eng.next_color != 2)
          fail("semicolor-bipartite-pair", seed);
        for (uintlen_t v : verts)
          if (!(cols[v] == 0 || cols[v] == 1))
            fail("semicolor-bipartite-painted", seed);
        for (uintlen_t u{}; u < m; ++u)
          for (uintlen_t w : rows[u])
            if (w < m && w != u && inb[u] && inb[w] && cols[u] == cols[w])
              fail("semicolor-bipartite-legal", seed);
      } else { // the odd cycle : nothing painted , nothing spent
        if (eng.next_color)
          fail("semicolor-bipartite-odd-pair", seed);
        for (uintlen_t v{}; v < m; ++v)
          if (cols[v] != uintlen_t(-1))
            fail("semicolor-bipartite-odd", seed);
      }
      g_checks++;
    }
    // the junk hub neighborhood : the distinct clean neighbors of a
    // drawn hub ( the junk arcs never enter the subset )
    {
      std::vector<uintlen_t> verts{}, dedup_{};
      const uintlen_t hub = uintlen_t(g_div.mod(rng(), sn, seed));
      for (uintlen_t w : adj[hub])
        if (w < sn && w != hub &&
            std::find(dedup_.begin(), dedup_.end(), w) == dedup_.end()) {
          dedup_.push_back(w);
          verts.push_back(w);
        }
      std::vector<uintlen_t> cols(sn, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep{};
      auto eng = make_engine_(sg, sn, cols, rep, seed);
      std::vector<uint8_t> inb(sn, 0), seenb(sn, 0), parb(sn, 0);
      std::vector<uintlen_t> stackb{};
      const bool g_ = eng.bipartite_two_color_(verts, inb, seenb, parb, stackb);
      if (g_ != bipartite_mirror_(adj, verts))
        fail("semicolor-bipartite-junk-verdict", seed);
      if (g_) {
        if (eng.next_color != 2)
          fail("semicolor-bipartite-junk-pair", seed);
        for (uintlen_t v : verts)
          if (!(cols[v] == 0 || cols[v] == 1))
            fail("semicolor-bipartite-junk-painted", seed);
        for (uintlen_t u{}; u < sn; ++u)
          for (uintlen_t w : adj[u])
            if (w < sn && w != u && inb[u] && inb[w] && cols[u] == cols[w])
              fail("semicolor-bipartite-junk-legal", seed);
      } else if (eng.next_color)
        fail("semicolor-bipartite-junk-odd", seed);
      g_checks++;
    }
    // the degenerate verts : the lone vert ( painted 0 , the pair spent )
    // + the empty set ( nobody painted , the pair still spent )
    {
      const auto pf =
          make_basic_forest<pi_version_v>(std::vector<std::vector<uintlen_t>>{
              {1}, {0, 2}, {1, 3}, {2, 4}, {3}});
      std::vector<uintlen_t> cols(5, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep{};
      auto eng = make_engine_(pf, 5, cols, rep, seed);
      std::vector<uint8_t> inb(5, 0), seenb(5, 0), parb(5, 0);
      std::vector<uintlen_t> stackb{};
      const std::vector<uintlen_t> solo{0};
      if (!eng.bipartite_two_color_(solo, inb, seenb, parb, stackb) ||
          cols[0] != 0 || eng.next_color != 2)
        fail("semicolor-bipartite-single", seed);
      g_checks++;
      std::vector<uintlen_t> cols2(5, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep2{};
      auto eng2 = make_engine_(pf, 5, cols2, rep2, seed);
      std::vector<uint8_t> inb2(5, 0), seenb2(5, 0), parb2(5, 0);
      std::vector<uintlen_t> stackb2{};
      if (!eng2.bipartite_two_color_({}, inb2, seenb2, parb2, stackb2) ||
          eng2.next_color != 2)
        fail("semicolor-bipartite-nobody", seed);
      g_checks++;
    }
    // ---- the capture face : the argmax mirror over the filled centers
    {
      std::vector<uintlen_t> S(sn);
      for (uintlen_t i{}; i < sn; ++i)
        S[i] = i;
      const uintlen_t t = 3;
      std::vector<double> centers{};
      std::vector<uintlen_t> local(sn, uintlen_t(-1));
      std::vector<uintlen_t> cols(sn, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep{};
      auto eng = make_engine_(sg, sn, cols, rep, seed ^ 0xCAFEull);
      const uintlen_t draws_before = rep.center_draws;
      eng.capture_colors_(S, t, centers, local);
      if (centers.size() != uintlen_t(t) * hvc.d)
        fail("semicolor-capture-centers", seed);
      if (rep.center_draws != draws_before + 1)
        fail("semicolor-capture-draws", seed);
      for (uintlen_t idx{}; idx < sn; ++idx) { // my argmax , ties lowest
        uintlen_t best = 0;
        double bestv = -std::numeric_limits<double>::infinity();
        for (uintlen_t j{}; j < t; ++j) {
          double dp{};
          for (uintlen_t s_{}; s_ < hvc.d; ++s_)
            dp += hvc.u[uintlen_t(S[idx]) * hvc.d + s_] *
                  centers[uintlen_t(j) * hvc.d + s_];
          if (dp > bestv) {
            bestv = dp;
            best = j;
          }
        }
        if (local[idx] != best || local[idx] >= t)
          fail("semicolor-capture-argmax", seed);
      }
      g_checks++;
    }
    // ---- the color_set_ face : the full Lemma-5.1 driver
    {
      const uintlen_t other_before = other_ev;
      std::vector<uintlen_t> cols(sn, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep{};
      auto eng = make_engine_(sg, sn, cols, rep, seed ^ 0x5EEDull);
      std::vector<uintlen_t> S(sn);
      for (uintlen_t i{}; i < sn; ++i)
        S[i] = i;
      eng.color_set_(std::move(S), 0);
      if (!eng.next_color)
        fail("semicolor-colorset-palette", seed);
      for (uintlen_t u{}; u < sn; ++u) {
        if (cols[u] == uintlen_t(-1) || cols[u] >= eng.next_color)
          fail("semicolor-colorset-range", seed);
        for (uintlen_t w : adj[u])
          if (w < sn && w != u && cols[u] == cols[w])
            fail("semicolor-colorset-legal", seed);
      }
      if (!(other_ev > other_before)) // a wigderson / level / singleton
        fail("semicolor-colorset-phases", seed); // phase fired on the way
      g_checks += 2;
      { // the same-seed determinism
        std::vector<uintlen_t> cols2(sn, uintlen_t(-1));
        sdp_coloring_report_t<pi_version_v> rep2{};
        auto eng2 = make_engine_(sg, sn, cols2, rep2, seed ^ 0x5EEDull);
        std::vector<uintlen_t> S2(sn);
        for (uintlen_t i{}; i < sn; ++i)
          S2[i] = i;
        eng2.color_set_(std::move(S2), 0);
        if (cols2 != cols || eng2.next_color != eng.next_color)
          fail("semicolor-colorset-determinism", seed);
        g_checks++;
      }
    }
    // the degenerate boards : the empty set / the lone self-loop node /
    // the K6 clique ( the splits + the fallbacks )
    {
      std::vector<uintlen_t> cols0{};
      sdp_coloring_report_t<pi_version_v> rep0{};
      auto eng0 = make_engine_(eforest, 0, cols0, rep0, seed);
      std::vector<uintlen_t> nobody{};
      eng0.color_set_(std::move(nobody), 0);
      if (eng0.next_color || !cols0.empty())
        fail("semicolor-colorset-empty", seed);
      std::vector<uintlen_t> cols1(1, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep1{};
      auto eng1 = make_engine_(oforest, 1, cols1, rep1, seed);
      std::vector<uintlen_t> solo{0};
      eng1.color_set_(std::move(solo), 0);
      if (cols1[0] != 0 || eng1.next_color != 1)
        fail("semicolor-colorset-single", seed);
      std::vector<std::vector<uintlen_t>> k6(6);
      for (uintlen_t a{}; a < 6; ++a)
        for (uintlen_t b{}; b < 6; ++b)
          if (a != b)
            k6[a].push_back(b);
      const auto k6f = make_basic_forest<pi_version_v>(k6);
      std::vector<uintlen_t> cols6(6, uintlen_t(-1));
      sdp_coloring_report_t<pi_version_v> rep6{};
      auto eng6 = make_engine_(k6f, 6, cols6, rep6, seed);
      std::vector<uintlen_t> all6{0, 1, 2, 3, 4, 5};
      eng6.color_set_(std::move(all6), 0);
      for (uintlen_t u{}; u < 6; ++u)
        for (uintlen_t w : k6[u])
          if (cols6[u] == cols6[w] || cols6[u] == uintlen_t(-1))
            fail("semicolor-colorset-clique", seed);
      g_checks += 3;
    }
  }

  // ( s116j ) descend_exponential_potential : the exponential kernel --
  // the sphere face ( d == n , the unit rows , the monotone potential
  // on the fixed schedule , MY potential mirror recomputed off the
  // returned rows at the final alpha ) , the greedy seed ( the
  // dimension == my dsatur mirror 's count -- the cross-family pin ,
  // the one-hot F0 == | E | identity EXACTLY ) , the ramps ( the full
  // cap , the quiet gate off , the end alphas exactly ) , the noise
  // face + the same-seed determinism , the degenerate boards ( the
  // empty + the edgeless : the trivial story ) .
  {
    splitmix_rng_t dr{seed};
    const auto drep = descend_exponential_potential<pi_version_v>(
        sg, 5.0, 0.05, 3, 1e-6, dr, cb);
    if (!(drep.d == sn && drep.u.size() == uintlen_t(sn) * sn &&
          drep.rounds >= 1 && drep.rounds <= 3))
      fail("semicolor-descend-shape", seed);
    for (uintlen_t v{}; v < sn; ++v) { // the unit rows
      double ss{};
      for (uintlen_t s_{}; s_ < drep.d; ++s_)
        ss += drep.u[uintlen_t(v) * drep.d + s_] *
              drep.u[uintlen_t(v) * drep.d + s_];
      if (!(std::fabs(ss - 1.0) <= 1e-6))
        fail("semicolor-descend-unit", seed);
    }
    if (!(drep.potential <= drep.initial_potential))
      fail("semicolor-descend-monotone", seed);
    double myF{}; // my potential at the final alpha
    for (const auto [u, v] : mypairs) {
      double d_{};
      for (uintlen_t s_{}; s_ < drep.d; ++s_)
        d_ += drep.u[uintlen_t(u) * drep.d + s_] *
              drep.u[uintlen_t(v) * drep.d + s_];
      myF += std::exp(drep.alpha * d_);
    }
    if (!(std::fabs(myF - drep.potential) <= 1e-6 * (myF > 1.0 ? myF : 1.0)))
      fail("semicolor-descend-potential", seed);
    g_checks += 3;
    splitmix_rng_t gr{seed}; // the greedy seed : the dim + the F0 pin
    const auto grep = descend_exponential_potential<pi_version_v>(
        sg, 5.0, 0.05, 0, 1e-6, gr, cb, exp_init_e::greedy_one_hot_v);
    if (grep.d != wc_)
      fail("semicolor-descend-seed-dim", seed);
    if (!(grep.initial_potential == double(mypairs.size())))
      fail("semicolor-descend-seed-f0", seed);
    g_checks += 2;
    { // the ramps : the full cap + the end alphas exactly
      splitmix_rng_t lr{seed};
      const auto lrep = descend_exponential_potential<pi_version_v>(
          sg, 5.0, 0.05, 4, 1e-6, lr, cb, exp_init_e::sphere_v,
          exp_alpha_schedule_e::low_to_high_v);
      splitmix_rng_t hr{seed};
      const auto hrep = descend_exponential_potential<pi_version_v>(
          sg, 5.0, 0.05, 4, 1e-6, hr, cb, exp_init_e::sphere_v,
          exp_alpha_schedule_e::high_to_low_v);
      if (lrep.rounds != 4 || lrep.converged || !(lrep.alpha == 20.0) ||
          hrep.rounds != 4 || hrep.converged || !(hrep.alpha == 2.0))
        fail("semicolor-descend-ramp", seed);
      g_checks++;
    }
    { // the noise face + the same-seed determinism
      splitmix_rng_t n1{seed}, n2{seed};
      const auto r1 = descend_exponential_potential<pi_version_v>(
          sg, 5.0, 0.05, 3, 1e-6, n1, cb, exp_init_e::greedy_one_hot_v,
          exp_alpha_schedule_e::fixed_v, 0.1);
      const auto r2 = descend_exponential_potential<pi_version_v>(
          sg, 5.0, 0.05, 3, 1e-6, n2, cb, exp_init_e::greedy_one_hot_v,
          exp_alpha_schedule_e::fixed_v, 0.1);
      if (r1.u != r2.u || r1.rounds != r2.rounds ||
          !(r1.potential == r2.potential))
        fail("semicolor-descend-determinism", seed);
      g_checks++;
    }
    { // the degenerate boards : the trivial story
      splitmix_rng_t er{seed};
      const auto e0 = descend_exponential_potential<pi_version_v>(
          eforest, 5.0, 0.05, 4, 1e-6, er, cb);
      if (e0.rounds || !e0.converged || !e0.u.empty() || e0.d ||
          !(e0.potential == 0.0))
        fail("semicolor-descend-empty", seed);
      splitmix_rng_t er2{seed};
      const auto e1 = descend_exponential_potential<pi_version_v>(
          sforest, 5.0, 0.05, 4, 1e-6, er2, cb);
      if (e1.rounds || !e1.converged || !e1.u.empty() || e1.d ||
          !(e1.potential == 0.0))
        fail("semicolor-descend-edgeless", seed);
      g_checks += 2;
    }
  }

  // ( s116k ) round_vectors_ : the shared rounding tail -- k random
  // unit centers off the caller 's own stream , the argmax , the
  // repair , the compaction -- on the hand vector board . the pins :
  // the legality , the count == the distinct labels , the same-seed
  // determinism , the degenerates ( the empty board ; the edgeless
  // board with k = 0 -- one center , one color ) .
  {
    const uintlen_t kk = uintlen_t(1 + g_div.mod(rng(), sn, seed)); // 1..sn
    splitmix_rng_t rr{seed ^ 0xBEEFull};
    const auto [rc_, rcount] =
        round_vectors_<pi_version_v>(sg, hvc.u.data(), 2, kk, rr, cb);
    if (rc_.size() != sn)
      fail("semicolor-round-shape", seed);
    {
      std::vector<uintlen_t> vals = rc_;
      std::ranges::sort(vals);
      vals.erase(std::ranges::unique(vals).begin(), vals.end());
      if (rcount != uintlen_t(vals.size()))
        fail("semicolor-round-compaction", seed);
      for (uintlen_t c_ : rc_)
        if (c_ >= rcount)
          fail("semicolor-round-range", seed);
    }
    for (uintlen_t u{}; u < sn; ++u)
      for (uintlen_t w : adj[u])
        if (w < sn && w != u && rc_[u] == rc_[w])
          fail("semicolor-round-legal", seed);
    splitmix_rng_t rr2{seed ^ 0xBEEFull};
    const auto [rc2_, rn2_] =
        round_vectors_<pi_version_v>(sg, hvc.u.data(), 2, kk, rr2, cb);
    if (rc2_ != rc_ || rn2_ != rcount)
      fail("semicolor-round-determinism", seed);
    g_checks += 2;
    { // the degenerates
      const auto [z_, zc_] =
          round_vectors_<pi_version_v>(eforest, hvc.u.data(), 1, 0, rr, cb);
      if (!z_.empty() || zc_)
        fail("semicolor-round-empty", seed);
      const uintlen_t iso_n = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      const auto iso = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>(iso_n));
      std::vector<double> zu(iso_n, 0.0);
      const auto [ic_, icnt_] =
          round_vectors_<pi_version_v>(iso, zu.data(), 1, 0, rr, cb);
      if (icnt_ != 1 || ic_.size() != iso_n)
        fail("semicolor-round-one-center", seed);
      for (uintlen_t c_ : ic_)
        if (c_)
          fail("semicolor-round-one-color", seed);
      g_checks += 2;
    }
  }

  // ( s116l ) the four public pipeline faces : the events pair vs the
  // plain pair ( the same seed answers the same bits ) , the legality
  // + the count bounds + the exp monotone story + the same-seed
  // determinism , the k = 1 knob ( the one-center rounding repairs
  // legal ) . the degenerates : the empty graph , the lone node , the
  // self-loop node , the K5 clique .
  {
    {
      const auto [c0, n0] = color_graph_sdp<pi_version_v>(eforest, sdp_seed);
      const auto [e0, en0] =
          color_graph_sdp_exponential<pi_version_v>(eforest, 0, sdp_seed);
      if (!(n0 == 0 && c0.empty() && en0 == 0 && e0.empty()))
        fail("semicolor-face-empty", seed);
      const auto [c1, n1] = color_graph_sdp<pi_version_v>(sforest, sdp_seed);
      const auto [e1, en1] =
          color_graph_sdp_exponential<pi_version_v>(sforest, 0, sdp_seed);
      if (!(n1 == 1 && en1 == 1 && c1.size() == 1 && e1.size() == 1))
        fail("semicolor-face-single", seed);
      const auto [c2, n2] = color_graph_sdp<pi_version_v>(oforest, sdp_seed);
      const auto [e2, en2] =
          color_graph_sdp_exponential<pi_version_v>(oforest, 0, sdp_seed);
      if (!(n2 == 1 && en2 == 1))
        fail("semicolor-face-self-loop", seed);
      g_checks += 3;
    }
    {
      const auto [cols, cnt] = color_graph_sdp<pi_version_v>(k5f, sdp_seed);
      const auto [ecols, ecnt] =
          color_graph_sdp_exponential<pi_version_v>(k5f, 0, sdp_seed);
      for (uintlen_t u{}; u < 5; ++u)
        for (uintlen_t w : k5[u])
          if (cols[u] == cols[w] || ecols[u] == ecols[w])
            fail("semicolor-face-clique", seed);
      if (!(cnt >= 1 && cnt <= 5 && ecnt >= 1 && ecnt <= 5))
        fail("semicolor-face-clique-count", seed);
      g_checks += 2;
    }
    { // the live board
      const auto [cols, cnt] = color_graph_sdp<pi_version_v>(sg, sdp_seed);
      auto rep = color_graph_sdp_events<pi_version_v>(sg, cb, sdp_seed);
      const auto [ecols, ecnt] =
          color_graph_sdp_exponential<pi_version_v>(sg, 0, sdp_seed);
      auto erep =
          color_graph_sdp_exponential_events<pi_version_v>(sg, 0, cb, sdp_seed);
      if (rep.colors != cols || rep.count != cnt)
        fail("semicolor-face-events", seed);
      if (erep.colors != ecols || erep.count != ecnt)
        fail("semicolor-face-exp-events", seed);
      for (uintlen_t u{}; u < sn; ++u) { // the legality + the bounds
        if (cols[u] >= cnt || ecols[u] >= ecnt)
          fail("semicolor-face-range", seed);
        for (uintlen_t w : adj[u])
          if (w < sn && w != u && (cols[u] == cols[w] || ecols[u] == ecols[w]))
            fail("semicolor-face-legal", seed);
      }
      if (!(cnt >= 1 && cnt <= sn && ecnt >= 1 && ecnt <= sn))
        fail("semicolor-face-count", seed);
      if (!(erep.potential <= erep.initial_potential))
        fail("semicolor-face-monotone", seed);
      if (!erep.rounds)
        fail("semicolor-face-rounds", seed);
      const auto [k1c, k1n] = // the one-center knob
          color_graph_sdp_exponential<pi_version_v>(sg, 1, sdp_seed);
      for (uintlen_t u{}; u < sn; ++u)
        for (uintlen_t w : adj[u])
          if (w < sn && w != u && k1c[u] == k1c[w])
            fail("semicolor-face-one-center", seed);
      if (!(k1n >= 1 && k1n <= sn))
        fail("semicolor-face-one-center-count", seed);
      const auto [cols2, cnt2] = // the same-seed determinism
          color_graph_sdp<pi_version_v>(sg, sdp_seed);
      const auto [ecols2, ecnt2] =
          color_graph_sdp_exponential<pi_version_v>(sg, 0, sdp_seed);
      if (cols2 != cols || cnt2 != cnt || ecols2 != ecols || ecnt2 != ecnt)
        fail("semicolor-face-determinism", seed);
      g_checks += 7;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#pragma GCC diagnostic pop

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_opt_s116_semicolor_family(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s116_semicolor_family",
      [](fn::fuzz_state_t &st) { fn::s116_semicolor_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
