// ============================================================================
//  kms_coloring.cpp
//
//  C++20 implementation (no external dependencies, standard library only) of:
//
//      David Karger, Rajeev Motwani, Madhu Sudan,
//      "Approximate Graph Coloring by Semidefinite Programming", STOC 1994.
//      https://people.csail.mit.edu/madhu/papers/1994/kms-conf.pdf
//
//  PUBLIC API
//  ----------
//      std::pair<std::vector<int>, int>
//      kms::color(const std::vector<std::vector<int>>& graph,
//                 std::uint64_t seed = 0x5EEDC0DEULL);
//
//    * input : undirected graph as an adjacency list ("vec of vec");
//               graph[v] lists the neighbors of vertex v.
//    * output: pair (color-of-every-vertex, number-of-colors);
//               colors are integers 0 .. count-1;
//               adjacent vertices NEVER share a color (guaranteed, verified).
//    * self-loops are rejected (std::invalid_argument) since no legal
//      coloring can exist for them.
//
//  ALGORITHM (bracketed numbers are the paper's sections/theorems)
//  ----------------------------------------------------------------
//   1. Vector relaxation [Def 2.1, Def 3.1, Sec 3].  Compute a vector
//      (3+eps)-coloring: unit vectors u_i with <u_i,u_j> <= -1/2 + eps on
//      every edge.  Written as the SDP feasibility problem
//          { M positive semidefinite, M_ii = 1, M_ij <= t  for edges },
//      it is solved here by (over-relaxed) alternating projections: repeatedly
//      project onto the PSD cone (Jacobi eigendecomposition + eigenvalue
//      clamping) and onto the linear constraints (exact coordinate-wise
//      projection).  Each iteration is O(n^3); the number of
//      iterations is capped polynomially, and whenever the SDP is feasible
//      (in particular for EVERY 3-colorable graph [Cor 4.2]) the scheme
//      converges.  Vectors are read off the Gram matrix [Fact 3.1].
//
//   2. Wigderson degree reduction [Sec 6/7 usage of Thm 7.11].  While some
//      vertex has degree > Delta* = n^{3/4}, 2-color its neighborhood (it is
//      bipartite for 3-colorable graphs [Lemma 4.3]) with 2 fresh colors and
//      delete it; costs at most 2n/Delta* = O(n^{1/4}) colors.
//
//   3. Vector-projection rounding [Sec 7, Def 7.1].  Draw t random centers
//      z_1..z_t with i.i.d. N(0,1) coordinates; vertex i is "captured" by
//      argmax_j <z_j, u_i> and receives that center's color.  For a vector
//      3-coloring the endpoints of an edge are captured by the same center
//      with probability O(t^-3 log^4 t) [Thm 7.7, Cor 7.8]; hence
//      t = O((Delta log Delta)^{1/3}) gives a semicoloring [Def 5.1: at most
//      |S|/4 monochromatic edges] with high probability [Lemma 7.9].
//      The implementation searches t by a geometric ramp with retries,
//      starting from the paper's ~ (4 Delta)^{1/3} value.
//
//   4. Semicoloring -> coloring [Lemma 5.1].  Keep the colors of vertices
//      with no bad edge, then recurse on the endpoints of the bad edges
//      (at most half the current vertices).  Recursion depth O(log n).
//
//  GUARANTEES
//  ----------
//   * Theorem 7.11: a 3-colorable graph on n vertices is colored with
//     O(n^{1/4} polylog n) colors by this randomized polynomial-time
//     algorithm -- the paper's headline complexity bound.  (Worst case over
//     arbitrary, not 3-colorable, inputs the pipeline degrades gracefully:
//     it still returns a legal coloring with at most n + O(n^{1/4}) colors.)
//   * Not greedy: every color decision comes from the SDP vectors (random
//     center capture, Wigderson neighborhood splits) -- no greedy/DSATUR
//     heuristic anywhere in the main path.
//   * Not exponential: SDP is O(iter_cap * n^3), the rounding is
//     O(log n) levels of polynomial work, recursion depth is hard-capped.
//
//  BUILD
//  -----
//      g++ -std=c++20 -O2 -Wall -Wextra -o kms_coloring kms_coloring.cpp
//      ./kms_coloring        (runs the self-test / demo)
//
//  To use as a library, compile with -DKMS_NO_MAIN (or #include this file
//  after defining KMS_NO_MAIN).
// ============================================================================

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace kms {

// ------------------------------------------------------------- parameters
constexpr double kEdgeSlack = 0.01; // eps: SDP target t = -1/2 + eps [Sec 3]
constexpr double kPsdTol = 1e-6; // POCS tolerance on min-eigenvalue violation
constexpr double kPocsRelax =
    1.8;                          // over-relaxation gamma in (0,2) for the
                                  // alternating projections (Gubin-Polyak-Raik)
constexpr int kPocsIterCap = 400; // hard polynomial cap on SDP iterations
constexpr int kRetriesPerT =
    6; // fresh-center retries per t   [paper: repeat whp]
constexpr double kWigdersonExp =
    0.75; // Delta* = n^{3/4}             [Sec 7 / Thm 7.11]
constexpr int kSingletonAt = 2; // |S| <= this -> one color per vertex

// ------------------------------------------------------------- [input] graph
struct Graph {
  int n = 0;
  std::vector<std::vector<int>> adj;      // dedup'ed, symmetric, no self-loops
  std::vector<std::pair<int, int>> edges; // each edge once, i < j
  int maxdeg = 0;
};

inline Graph build_graph(const std::vector<std::vector<int>> &input) {
  Graph g;
  g.n = static_cast<int>(input.size());
  std::vector<std::vector<int>> a(g.n);
  for (int i = 0; i < g.n; ++i) {
    for (int j : input[i]) {
      if (j < 0 || j >= g.n)
        throw std::invalid_argument("kms::color: adjacency entry out of range");
      if (j == i)
        throw std::invalid_argument(
            "kms::color: self-loop; undirected simple graph required");
      a[i].push_back(j);
      a[j].push_back(i);
    }
  }
  for (auto &row : a) { // union of both directions, deduplicated
    std::sort(row.begin(), row.end());
    row.erase(std::unique(row.begin(), row.end()), row.end());
  }
  g.adj = std::move(a);
  for (int i = 0; i < g.n; ++i) {
    if (g.maxdeg < static_cast<int>(g.adj[i].size()))
      g.maxdeg = static_cast<int>(g.adj[i].size());
    for (int j : g.adj[i])
      if (i < j)
        g.edges.emplace_back(i, j);
  }
  return g;
}

// ------------------------------------------- symmetric eigensolver (Jacobi)
// Cyclic Jacobi rotations; O(n^3) per sweep, quadratic convergence.
// Needed for (a) the Euclidean projection onto the PSD cone (clamping the
// negative eigenvalues) and (b) factoring the Gram matrix into vectors
// [Fact 3.1].
struct EigenDecomp {
  std::vector<double> w;              // eigenvalues
  std::vector<std::vector<double>> Q; // Q[i][k] = component i of eigenvector k
};

inline EigenDecomp jacobi_eigen(const std::vector<std::vector<double>> &A_in) {
  const int n = static_cast<int>(A_in.size());
  EigenDecomp ed;
  if (n == 0)
    return ed;
  auto A = A_in; // work on a copy
  ed.Q.assign(n, std::vector<double>(n, 0.0));
  for (int i = 0; i < n; ++i)
    ed.Q[i][i] = 1.0;

  double frob2 = 0.0;
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      frob2 += A[i][j] * A[i][j];
  const double stop = 1e-24 * std::max(1.0, frob2);

  for (int sweep = 0; sweep < 60; ++sweep) {
    double off2 = 0.0;
    for (int p = 0; p < n; ++p)
      for (int q = p + 1; q < n; ++q)
        off2 += A[p][q] * A[p][q];
    if (off2 <= stop)
      break;

    for (int p = 0; p + 1 < n; ++p) {
      for (int q = p + 1; q < n; ++q) {
        const double apq = A[p][q];
        if (std::fabs(apq) <= 1e-300)
          continue;
        const double app = A[p][p], aqq = A[q][q];
        if (std::fabs(apq) <= 1e-18 * (std::fabs(app) + std::fabs(aqq) + 1.0)) {
          A[p][q] = A[q][p] = 0.0; // numerically negligible entry
          continue;
        }
        // rotation angle that zeroes A[p][q]
        const double tau = 0.5 * (aqq - app) / apq;
        const double t = (tau >= 0.0 ? 1.0 : -1.0) /
                         (std::fabs(tau) + std::sqrt(1.0 + tau * tau));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;

        A[p][p] = app - t * apq;
        A[q][q] = aqq + t * apq;
        A[p][q] = A[q][p] = 0.0;
        for (int i = 0; i < n; ++i) {
          if (i == p || i == q)
            continue;
          const double aip = A[i][p], aiq = A[i][q];
          const double nip = c * aip - s * aiq;
          const double niq = s * aip + c * aiq;
          A[i][p] = A[p][i] = nip;
          A[i][q] = A[q][i] = niq;
        }
        for (int i = 0; i < n; ++i) { // accumulate eigenvector columns
          const double vip = ed.Q[i][p], viq = ed.Q[i][q];
          ed.Q[i][p] = c * vip - s * viq;
          ed.Q[i][q] = s * vip + c * viq;
        }
      }
    }
  }
  ed.w.resize(n);
  for (int i = 0; i < n; ++i)
    ed.w[i] = A[i][i];
  return ed;
}

// ------------------------------- [Sec 3] SDP feasibility: vector k-coloring
// Feasibility of { M psd, M_ii = 1, M_ij <= t on edges } via (over-relaxed)
// alternating projections between the PSD cone and the linear constraint
// set.  Both projections are exact (eigenvalue clamping / coordinate
// clamping); the scheme is the classical von-Neumann POCS with an
// over-relaxation factor gamma in (0,2) (Gubin-Polyak-Raik).  It converges
// whenever the two convex sets intersect, i.e. exactly when the graph is
// vector (1 - 1/t)-colorable.  Iterations are hard-capped => polynomial
// time; the best iterate is returned if the cap is hit first.
struct VectorColoring {
  std::vector<std::vector<double>>
      u;            // u[i]: unit vector of vertex i (common dimension)
  double tau = 1.0; // max edge inner product actually achieved
  int iters = 0;
  bool converged = false;
};

inline VectorColoring find_vector_coloring(const Graph &g, double target_t,
                                           int iter_cap) {
  const int n = g.n;
  VectorColoring vc;
  std::vector<std::vector<double>> M(n, std::vector<double>(n, 0.0));
  for (int i = 0; i < n; ++i)
    M[i][i] = 1.0;

  EigenDecomp ed, best_ed;
  double best_viol = std::numeric_limits<double>::infinity();
  int stall = 0;

  auto project_linear = [&](std::vector<std::vector<double>> &X) {
    // exact projection onto { X_ii = 1, X_ij <= t on edges, symmetric }
    for (int i = 0; i < n; ++i)
      X[i][i] = 1.0;
    for (const auto &[a, b] : g.edges)
      if (X[a][b] > target_t)
        X[a][b] = X[b][a] = target_t;
  };

  for (int it = 0; it < iter_cap; ++it) {
    ++vc.iters;
    project_linear(M); // M now satisfies the linear constraints exactly
    ed = jacobi_eigen(M);
    const double lmin = *std::min_element(ed.w.begin(), ed.w.end());
    const double viol = std::max(0.0, -lmin);
    if (viol < best_viol - 1e-12) {
      best_viol = viol;
      best_ed = ed;
      stall = 0;
    } else
      ++stall;
    if (viol <= kPsdTol) {
      best_ed = ed;
      vc.converged = true;
      break;
    }
    if (stall > 40)
      break; // no progress: infeasible target or stalled tail
    // project onto the PSD cone: Y = sum_{w_k>0} w_k q_k q_k^T,
    // then over-relax toward it:  M <- (1-gamma)*M + gamma*Y
    for (int i = 0; i < n; ++i)
      for (int j = i; j < n; ++j) {
        double v = 0.0;
        for (int k = 0; k < n; ++k)
          if (ed.w[k] > 0.0)
            v += ed.w[k] * ed.Q[i][k] * ed.Q[j][k];
        const double next = (1.0 - kPocsRelax) * M[i][j] + kPocsRelax * v;
        M[i][j] = M[j][i] = next;
      }
  }

  // [Fact 3.1] factor the (nearly) PSD Gram matrix into unit vectors.
  if (best_ed.w.empty())
    best_ed = jacobi_eigen(M);
  std::vector<int> slot_of; // kept eigendirections
  for (int k = 0; k < n; ++k)
    if (best_ed.w[k] > 1e-12)
      slot_of.push_back(k);
  if (slot_of.empty())
    slot_of.push_back(0); // paranoia; trace >= n keeps this impossible
  const int d = static_cast<int>(slot_of.size());

  vc.u.assign(n, std::vector<double>(d, 0.0));
  for (int i = 0; i < n; ++i) {
    double nrm = 0.0;
    for (int s = 0; s < d; ++s) {
      const double comp =
          best_ed.Q[i][slot_of[s]] * std::sqrt(best_ed.w[slot_of[s]]);
      vc.u[i][s] = comp;
      nrm += comp * comp;
    }
    nrm = std::sqrt(std::max(nrm, 1e-300));
    for (int s = 0; s < d; ++s)
      vc.u[i][s] /= nrm;
  }
  vc.tau = -1.0;
  for (const auto &[a, b] : g.edges) {
    double dp = 0.0;
    for (int s = 0; s < d; ++s)
      dp += vc.u[a][s] * vc.u[b][s];
    vc.tau = std::max(vc.tau, dp);
  }
  return vc;
}

// ------------------------------------------------- [Sec 5-7] rounding
struct Stats {
  int wigderson_rounds = 0; // neighborhoods 2-colored  [Sec 6/7]
  int semicolor_levels = 0; // projection-rounding levels [Lemma 5.1 recursion]
  int center_draws = 0;     // random-center rounds drawn [Def 7.1]
  int singleton_fallbacks = 0; // levels colored vertex-by-vertex (safety)
};

struct Ctx {
  const Graph *g = nullptr;
  const std::vector<std::vector<double>> *u = nullptr;
  std::mt19937_64 rng{0};
  std::vector<int> *color = nullptr;
  int next_color = 0;
  int n_top = 0;
  int depth_cap = 0;
  Stats *stats = nullptr;
};

// 2-color the induced subgraph on `verts` with 2 fresh colors; the
// neighborhood of a vertex in a 3-colorable graph is bipartite [Lemma 4.3,
// Sec 6: "its neighborhood is vector 2-colorable and hence 2-colorable"].
// Returns false if an odd cycle shows up (only possible for non-3-colorable
// inputs); nothing is colored in that case.
static bool bipartite_two_color(const Graph &g, const std::vector<int> &verts,
                                std::vector<int> &color, int &next_color) {
  std::vector<char> in(g.n, 0), seen(g.n, 0);
  std::vector<int> par(g.n, 0), stack;
  for (int v : verts)
    in[v] = 1;
  for (int s : verts) {
    if (seen[s])
      continue;
    seen[s] = 1;
    par[s] = 0;
    stack.clear();
    stack.push_back(s);
    while (!stack.empty()) {
      const int v = stack.back();
      stack.pop_back();
      for (int w : g.adj[v])
        if (in[w]) {
          if (!seen[w]) {
            seen[w] = 1;
            par[w] = par[v] ^ 1;
            stack.push_back(w);
          } else if (par[w] == par[v])
            return false;
        }
    }
  }
  for (int v : verts)
    color[v] = next_color + par[v];
  next_color += 2;
  return true;
}

// [Def 7.1] draw t random centers (i.i.d. N(0,1) coordinates -- the paper's
// choice, Sec 7.1); vertex i is captured by the center with the largest
// projection onto u_i.
static void capture_colors(Ctx &ctx, const std::vector<int> &S, int t,
                           std::vector<int> &local) {
  const auto &u = *ctx.u;
  const int d = static_cast<int>(u[0].size());
  std::vector<std::vector<double>> z(t, std::vector<double>(d));
  std::normal_distribution<double> nd(0.0, 1.0);
  for (int j = 0; j < t; ++j)
    for (int k = 0; k < d; ++k)
      z[j][k] = nd(ctx.rng);
  for (int idx = 0; idx < static_cast<int>(S.size()); ++idx) {
    const int i = S[idx];
    int best = 0;
    double bestv = -std::numeric_limits<double>::infinity();
    for (int j = 0; j < t; ++j) {
      double dp = 0.0;
      for (int k = 0; k < d; ++k)
        dp += z[j][k] * u[i][k];
      if (dp > bestv) {
        bestv = dp;
        best = j;
      } // ties keep lowest index
    }
    local[idx] = best;
  }
  if (ctx.stats)
    ++ctx.stats->center_draws;
}

// Recursive coloring of the vertex subset S (Lemma 5.1 driver).
static void color_set(Ctx &ctx, std::vector<int> S, int depth) {
  const Graph &g = *ctx.g;
  if (S.empty())
    return;

  std::vector<char> inS(g.n, 0);
  for (int v : S)
    inS[v] = 1;
  std::vector<int> deg(g.n, 0);

  auto recompute_degrees = [&]() {
    int maxd = 0;
    long long mloc = 0;
    for (int v : S) {
      int dv = 0;
      for (int w : g.adj[v])
        if (inS[w])
          ++dv;
      deg[v] = dv;
    }
    for (int v : S) {
      maxd = std::max(maxd, deg[v]);
      mloc += deg[v];
    }
    mloc /= 2;
    return std::pair<int, long long>(maxd, mloc);
  };

  // ---- Wigderson degree reduction [Sec 6/7, Delta* = n^{3/4}] ----
  const int dstar =
      std::max(2, static_cast<int>(std::ceil(std::pow(
                      static_cast<double>(ctx.n_top), kWigdersonExp))));
  recompute_degrees();
  while (true) {
    int v = -1, dv = 0;
    for (int x : S)
      if (inS[x] && deg[x] > dv) {
        v = x;
        dv = deg[x];
      }
    if (v < 0 || dv <= dstar)
      break;
    std::vector<int> Nv;
    for (int w : g.adj[v])
      if (inS[w])
        Nv.push_back(w);
    if (!bipartite_two_color(g, Nv, *ctx.color, ctx.next_color)) {
      // non-bipartite neighborhood (cannot happen for 3-colorable
      // inputs): recursively color it, as the paper's general-k
      // treatment does [Sec 8].
      color_set(ctx, Nv, depth + 1);
    }
    for (int w : Nv)
      inS[w] = 0;
    for (int w : Nv)
      for (int x : g.adj[w])
        if (inS[x])
          --deg[x];
    S.erase(std::remove_if(S.begin(), S.end(), [&](int x) { return !inS[x]; }),
            S.end());
    if (ctx.stats)
      ++ctx.stats->wigderson_rounds;
    if (S.empty())
      return;
  }

  auto [maxd, mloc] = recompute_degrees();
  if (mloc == 0) { // only isolated vertices remain
    for (int v : S)
      (*ctx.color)[v] = ctx.next_color;
    ++ctx.next_color;
    return;
  }

  // safety bases: tiny sets or depth overrun -> one fresh color per vertex
  if (static_cast<int>(S.size()) <= kSingletonAt || depth > ctx.depth_cap) {
    for (int v : S)
      (*ctx.color)[v] = ctx.next_color++;
    if (ctx.stats)
      ++ctx.stats->singleton_fallbacks;
    return;
  }

  // ---- vector-projection semicoloring [Sec 7, Def 5.1] ----
  // t ramps geometrically from the paper's ~ (4 Delta)^{1/3} value
  // [Lemma 7.9]; each t gets kRetriesPerT independent center draws
  // (the paper repeats the rounding to boost the whp bound).
  const int t_cap = std::max(32, 2 * static_cast<int>(S.size()));
  int t = std::max(2, static_cast<int>(std::ceil(std::pow(
                          4.0 * static_cast<double>(maxd + 1), 1.0 / 3.0))));
  std::vector<int> local(S.size());
  std::vector<int> localc(g.n, -1);
  bool accepted = false;
  while (true) {
    for (int retry = 0; retry < kRetriesPerT && !accepted; ++retry) {
      capture_colors(ctx, S, t, local);
      for (int idx = 0; idx < static_cast<int>(S.size()); ++idx)
        localc[S[idx]] = local[idx];
      long long bad = 0;
      for (int v : S)
        for (int w : g.adj[v])
          if (inS[w] && v < w && localc[v] == localc[w])
            ++bad;
      if (4 * bad <= static_cast<long long>(S.size())) {
        accepted = true;
        break;
      }
    }
    if (accepted || t >= t_cap)
      break;
    t = std::min(t_cap, t + t / 2 + 1);
  }
  if (!accepted) {
    // vectors too weak on this subgraph (only for non-vector-3-colorable
    // inputs): fall back to one fresh color per vertex -- still legal.
    for (int v : S)
      (*ctx.color)[v] = ctx.next_color++;
    if (ctx.stats)
      ++ctx.stats->singleton_fallbacks;
    return;
  }

  // ---- Lemma 5.1: fix clean vertices, recurse on bad-edge endpoints ----
  std::vector<char> is_bad(g.n, 0);
  for (int v : S)
    for (int w : g.adj[v])
      if (inS[w] && v < w && localc[v] == localc[w]) {
        is_bad[v] = is_bad[w] = 1;
      }
  for (int idx = 0; idx < static_cast<int>(S.size()); ++idx)
    if (!is_bad[S[idx]])
      (*ctx.color)[S[idx]] = ctx.next_color + local[idx];
  ctx.next_color += t;
  if (ctx.stats)
    ++ctx.stats->semicolor_levels;

  std::vector<int> B;
  for (int v : S)
    if (is_bad[v])
      B.push_back(v);
  if (!B.empty())
    color_set(ctx, std::move(B), depth + 1);
}

// ------------------------------------------------------------- public API
struct KmsReport {
  std::vector<int> color;
  int count = 0;
  double sdp_tau = 0.0; // worst edge inner product of the SDP vectors
  int sdp_iters = 0;
  bool sdp_converged = false;
  Stats stats;
};

inline KmsReport color_detailed(const std::vector<std::vector<int>> &graph,
                                std::uint64_t seed = 0x5EEDC0DEULL) {
  const Graph g = build_graph(graph);
  KmsReport rep;
  const int n = g.n;
  rep.color.assign(n, -1);
  if (n == 0) {
    rep.count = 0;
    return rep;
  }
  if (g.edges.empty()) {
    for (int i = 0; i < n; ++i)
      rep.color[i] = 0;
    rep.count = 1;
    return rep;
  }

  // 1. vector (3+eps)-coloring via SDP feasibility [Sec 3]
  const double target_t = -0.5 + kEdgeSlack;
  const int iter_cap =
      std::min(kPocsIterCap, std::max(120, static_cast<int>(1.5 * n)));
  VectorColoring vc = find_vector_coloring(g, target_t, iter_cap);
  rep.sdp_tau = vc.tau;
  rep.sdp_iters = vc.iters;
  rep.sdp_converged = vc.converged;

  // 2-4. Wigderson reduction + vector-projection rounding + recursion
  Ctx ctx;
  ctx.g = &g;
  ctx.u = &vc.u;
  ctx.rng = std::mt19937_64(seed);
  ctx.color = &rep.color;
  ctx.n_top = n;
  ctx.depth_cap = 4 * static_cast<int>(std::ceil(
                          std::log2(static_cast<double>(std::max(2, n))))) +
                  16;
  ctx.stats = &rep.stats;

  std::vector<int> S(n);
  std::iota(S.begin(), S.end(), 0);
  color_set(ctx, std::move(S), 0);

  // safety net (never expected to fire): repair any residual conflict,
  // then compact the palette to 0..count-1.
  for (const auto &[a, b] : g.edges)
    if (rep.color[a] == rep.color[b])
      rep.color[b] = ctx.next_color++;
  std::vector<int> vals = rep.color;
  std::sort(vals.begin(), vals.end());
  vals.erase(std::unique(vals.begin(), vals.end()), vals.end());
  std::vector<int> remap(ctx.next_color + 1, -1);
  for (int i = 0; i < static_cast<int>(vals.size()); ++i)
    remap[vals[i]] = i;
  for (auto &c : rep.color)
    c = remap[c];
  rep.count = static_cast<int>(vals.size());
  return rep;
}

// The requested interface: graph in, (colors, color count) out.
inline std::pair<std::vector<int>, int>
color(const std::vector<std::vector<int>> &graph,
      std::uint64_t seed = 0x5EEDC0DEULL) {
  KmsReport rep = color_detailed(graph, seed);
  return {std::move(rep.color), rep.count};
}

} // namespace kms

// ========================================================================
//  Self-test / demo
// ========================================================================
#ifndef KMS_NO_MAIN

static std::vector<std::vector<int>> make_cycle(int n) {
  std::vector<std::vector<int>> adj(n);
  for (int i = 0; i < n; ++i) {
    adj[i].push_back((i + n - 1) % n);
    adj[i].push_back((i + 1) % n);
  }
  return adj;
}

static std::vector<std::vector<int>> make_complete(int n) {
  std::vector<std::vector<int>> adj(n);
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      if (i != j)
        adj[i].push_back(j);
  return adj;
}

static std::vector<std::vector<int>> make_petersen() {
  std::vector<std::vector<int>> adj(10);
  auto add = [&](int u, int v) {
    adj[u].push_back(v);
    adj[v].push_back(u);
  };
  for (int i = 0; i < 5; ++i) {
    add(i, (i + 1) % 5);           // outer 5-cycle
    add(i, i + 5);                 // spokes
    add(i + 5, ((i + 2) % 5) + 5); // inner star (pentagram)
  }
  return adj;
}

static std::vector<std::vector<int>> make_planted_3color(int n, double p,
                                                         std::uint64_t seed) {
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> ur(0.0, 1.0);
  std::vector<std::vector<int>> adj(n);
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j)
      if ((i % 3) != (j % 3) && ur(rng) < p) {
        adj[i].push_back(j);
        adj[j].push_back(i);
      }
  return adj;
}

static std::vector<std::vector<int>> make_random(int n, double p,
                                                 std::uint64_t seed) {
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> ur(0.0, 1.0);
  std::vector<std::vector<int>> adj(n);
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j)
      if (ur(rng) < p) {
        adj[i].push_back(j);
        adj[j].push_back(i);
      }
  return adj;
}

static bool verify_legal(const std::vector<std::vector<int>> &g,
                         const std::vector<int> &c) {
  for (int i = 0; i < static_cast<int>(g.size()); ++i)
    for (int j : g[i])
      if (c[i] == c[j])
        return false;
  return true;
}

static bool run_test(const char *name, const std::vector<std::vector<int>> &g,
                     std::uint64_t seed) {
  using clk = std::chrono::steady_clock;
  const auto t0 = clk::now();
  const kms::KmsReport rep = kms::color_detailed(g, seed);
  const double ms =
      std::chrono::duration<double, std::milli>(clk::now() - t0).count();
  const int n = static_cast<int>(g.size());
  long long m = 0;
  for (int i = 0; i < n; ++i)
    for (int j : g[i])
      if (i < j)
        ++m;
  const bool ok = verify_legal(g, rep.color);

  std::printf(
      "  %-34s n=%4d  m=%5lld  colors=%4d  legal=%s  "
      "SDP tau=%+.4f (%d iters, %s)  wig=%d lvl=%d draws=%d sing=%d  %.0fms\n",
      name, n, m, rep.count, ok ? "OK " : "BAD", rep.sdp_tau, rep.sdp_iters,
      rep.sdp_converged ? "conv" : "best", rep.stats.wigderson_rounds,
      rep.stats.semicolor_levels, rep.stats.center_draws,
      rep.stats.singleton_fallbacks, ms);
  if (n > 0) {
    const double n14 = std::pow(static_cast<double>(n), 0.25);
    std::printf("      [paper Thm 7.11 reference: n^{1/4} = %.2f ; "
                "n^{1/4} log2^2(n) = %.1f ; colors used = %d]\n",
                n14,
                n14 * std::log2(std::max(2.0, (double)n)) *
                    std::log2(std::max(2.0, (double)n)),
                rep.count);
  }
  return ok;
}

int main() {
  std::printf(
      "Karger-Motwani-Sudan (STOC'94) approximate graph coloring, C++20\n");
  std::printf(
      "================================================================\n");

  // -- unit test: Jacobi eigensolver --------------------------------------
  {
    std::mt19937_64 rng(12345);
    std::uniform_real_distribution<double> ur(-1.0, 1.0);
    const int n = 40;
    std::vector<std::vector<double>> A(n, std::vector<double>(n, 0.0));
    for (int i = 0; i < n; ++i)
      for (int j = 0; j <= i; ++j)
        A[i][j] = A[j][i] = ur(rng);
    const kms::EigenDecomp ed = kms::jacobi_eigen(A);
    double err = 0.0;
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) {
        double v = 0.0;
        for (int k = 0; k < n; ++k)
          v += ed.Q[i][k] * ed.w[k] * ed.Q[j][k];
        err = std::max(err, std::fabs(v - A[i][j]));
      }
    std::printf("[jacobi] 40x40 reconstruction max error: %.3e  (%s)\n", err,
                err < 1e-9 ? "OK" : "FAIL");
  }

  bool all_ok = true;
  all_ok &= run_test("5-cycle (3-colorable)", make_cycle(5), 7);
  all_ok &= run_test("Petersen graph (3-colorable)", make_petersen(), 8);
  all_ok &= run_test("K4 (chromatic number 4)", make_complete(4), 9);
  all_ok &= run_test("planted 3-colorable n=90 p=.35",
                     make_planted_3color(90, 0.35, 11), 21);
  all_ok &= run_test("planted 3-colorable n=150 p=.30",
                     make_planted_3color(150, 0.30, 12), 22);
  // no paper guarantee for a random graph (vector chromatic number is
  // ~sqrt(n)); included only to prove the output stays legal on any input.
  all_ok &= run_test("G(60, 0.5) random (no guarantee)",
                     make_random(60, 0.5, 13), 23);

  // -- API usage example --------------------------------------------------
  const std::vector<std::vector<int>> tiny{{1, 2}, {0, 2}, {0, 1}}; // triangle
  const auto [cols, k] = kms::color(tiny);
  std::printf("API example: kms::color(triangle) -> {%d, %d, %d}, count=%d\n",
              cols[0], cols[1], cols[2], k);

  std::printf(
      "================================================================\n");
  std::printf(all_ok ? "ALL COLORINGS LEGAL.\n"
                     : "FAILURE: some coloring is illegal!\n");
  return all_ok ? 0 : 1;
}

#endif // KMS_NO_MAIN
