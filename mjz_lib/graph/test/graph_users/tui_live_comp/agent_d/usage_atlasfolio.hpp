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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/
// usage_atlasfolio.hpp -- ATLASFOLIO ( the cartographer 's garret , the
// archipelago desk ) : sixteen islands , a fixed ferryweb ( twelve
// fare-1 crossings , two fare-2 straits , twelve open-sea verticals at
// fare 4+tide ) , and CHARTER diagonals the keeper can draw ( fare 3 ) .
// THE KEYS mothball lines , charter diagonals , raise the tide -- and
// the whole ferryweb re-prices live : the kruskal / prim / boruvka
// trio re-runs over the live weighted CSR on EVERY keypress ( the
// criterion : one total ) while the contract ( total <= 23 with the
// web whole ) is the desk 's game .
#ifndef MJZ_SRC_TUI_LIVE_AGENT_D_ATLASFOLIO_FILE_
#define MJZ_SRC_TUI_LIVE_AGENT_D_ATLASFOLIO_FILE_
#include "../../../../opt/mst.hpp"
#include "../../../tui_host.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {
namespace af_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t af_rows_v = 4;
inline constexpr uintlen_t af_cols_v = 4;
inline constexpr uintlen_t af_islands_v = af_rows_v * af_cols_v;
inline constexpr uintlen_t af_h_lines_v = 12; // (r,c)-(r,c+1)
inline constexpr uintlen_t af_v_lines_v = 12; // (r,c)-(r+1,c)
inline constexpr uintlen_t af_fixed_v = 24;
inline constexpr uintlen_t af_charter_slots_v =
    18; // 9 down-right + 9 down-left
inline constexpr uintlen_t af_charter_fare_v = 3;
inline constexpr uintlen_t af_v_base_fare_v = 4;
inline constexpr uintlen_t af_contract_cap_v = 23;

inline constexpr uintlen_t af_node(uintlen_t r, uintlen_t c) noexcept {
  return r * af_cols_v + c;
}
inline constexpr uintlen_t af_h_id(uintlen_t r, uintlen_t c) noexcept {
  return r * 3 + c; // c in 0..2
}
inline constexpr uintlen_t af_v_id(uintlen_t r, uintlen_t c) noexcept {
  return 12 + r * 4 + c; // r in 0..2
}
inline constexpr bool af_is_strait(uintlen_t h_id) noexcept {
  return h_id == af_h_id(1, 0) || h_id == af_h_id(2, 2);
}
inline constexpr uintlen_t af_h_fare(uintlen_t h_id) noexcept {
  return af_is_strait(h_id) ? 2u : 1u;
}
// charter slots : 0..8 down-right ( r 0..2 , c 0..2 ) ;
// 9..17 down-left ( r 0..2 , c 1..3 )
inline constexpr uintlen_t af_dr_slot(uintlen_t r, uintlen_t c) noexcept {
  return r * 3 + c;
}
inline constexpr uintlen_t af_dl_slot(uintlen_t r, uintlen_t c) noexcept {
  return 9 + r * 3 + (c - 1);
}

struct af_state_t {
  uintlen_t r{1}, c{1}; // the folio cursor
  uintlen_t tide{0};    // 0..9
  uint32_t fixed_open{0xFFFFFFu};
  uint32_t charters{0}; // 18-bit mask
  bool overlay{false};  // the MST overlay
  bool quit{};
  uintlen_t tick{};
  std::string msg{"the folio opens : sixteen islands , the tide is calm"};
};

inline void af_load(af_state_t &st) noexcept {
  st.r = 1;
  st.c = 1;
  st.tide = 0;
  st.fixed_open = 0xFFFFFFu;
  st.charters = 0;
  st.overlay = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "the folio opens : sixteen islands , the tide is calm";
}

// one live line ( open fixed line or drawn charter )
struct af_line_t {
  uintlen_t a, b; // island ids
  uintlen_t fare;
  uintlen_t fixed_id; // 0..23 for fixed lines , 0xFFFFFF for charters
  uintlen_t slot;     // charter slot id for charters
};

inline std::vector<af_line_t> af_live_lines(const af_state_t &st) {
  std::vector<af_line_t> lines;
  for (uintlen_t r = 0; r < af_rows_v; r++)
    for (uintlen_t c = 0; c + 1 < af_cols_v; c++) {
      const uintlen_t id = af_h_id(r, c);
      if (st.fixed_open & (uint32_t(1) << id))
        lines.push_back(
            af_line_t{af_node(r, c), af_node(r, c + 1), af_h_fare(id), id, 0});
    }
  for (uintlen_t r = 0; r + 1 < af_rows_v; r++)
    for (uintlen_t c = 0; c < af_cols_v; c++) {
      const uintlen_t id = af_v_id(r, c);
      if (st.fixed_open & (uint32_t(1) << id))
        lines.push_back(af_line_t{af_node(r, c), af_node(r + 1, c),
                                  af_v_base_fare_v + st.tide, id, 0});
    }
  for (uintlen_t r = 0; r + 1 < af_rows_v; r++)
    for (uintlen_t c = 0; c + 1 < af_cols_v; c++)
      if (st.charters & (uint32_t(1) << af_dr_slot(r, c)))
        lines.push_back(af_line_t{af_node(r, c), af_node(r + 1, c + 1),
                                  af_charter_fare_v, 0xFFFFFF,
                                  af_dr_slot(r, c)});
  for (uintlen_t r = 0; r + 1 < af_rows_v; r++)
    for (uintlen_t c = 1; c < af_cols_v; c++)
      if (st.charters & (uint32_t(1) << af_dl_slot(r, c)))
        lines.push_back(af_line_t{af_node(r, c), af_node(r + 1, c - 1),
                                  af_charter_fare_v, 0xFFFFFF,
                                  af_dl_slot(r, c)});
  return lines;
}

/* the live recompute : the CSR over the live lines ( both directions ,
   the arc order deterministic ) + the MST trio . */
struct af_view_t {
  uintlen_t total_k{}, total_p{}, total_b{};
  uintlen_t comps{};
  uintlen_t mst_edges{};
  uint32_t mst_fixed{};   // the chosen fixed lines ( overlay )
  uint32_t mst_charter{}; // the chosen charters ( overlay )
  char outcome{'p'};
};

inline void af_recompute(const af_state_t &st, af_view_t &v) {
  v = af_view_t{};
  const std::vector<af_line_t> lines = af_live_lines(st);
  std::vector<std::vector<uintlen_t>> rows(af_islands_v);
  uintlen_t pair_line[af_islands_v][af_islands_v];
  for (uintlen_t a = 0; a < af_islands_v; a++)
    for (uintlen_t b = 0; b < af_islands_v; b++)
      pair_line[a][b] = uintlen_t(-1);
  for (const af_line_t &ln : lines) {
    rows[ln.a].push_back(ln.b);
    rows[ln.b].push_back(ln.a);
    pair_line[ln.a][ln.b] = uintlen_t(&ln - lines.data());
    pair_line[ln.b][ln.a] = uintlen_t(&ln - lines.data());
  }
  std::vector<uint32_t> flat;
  for (uintlen_t u = 0; u < af_islands_v; u++)
    for (const uintlen_t w : rows[u])
      flat.push_back(uint32_t(lines[pair_line[u][w]].fare));
  const traversal_result_t<> net = make_basic_forest(rows);
  const auto rk = calculate_minimum_spanning_forest_kruskal(net, flat);
  const auto rp = calculate_minimum_spanning_forest_prim(net, flat);
  const auto rb = calculate_minimum_spanning_forest_boruvka(net, flat);
  v.total_k = uintlen_t(rk.total);
  v.total_p = uintlen_t(rp.total);
  v.total_b = uintlen_t(rb.total);
  v.mst_edges = rk.edges.size();
  v.comps = af_islands_v > v.mst_edges ? af_islands_v - v.mst_edges : 0;
  for (const uintlen_t arc : rk.edges) {
    // the arc endpoints from the CSR order
    uintlen_t u = 0, off = arc;
    while (off >= rows[u].size()) {
      off -= rows[u].size();
      ++u;
    }
    const uintlen_t w = rows[u][off];
    const af_line_t &ln = lines[pair_line[u][w]];
    if (ln.fixed_id == 0xFFFFFF)
      v.mst_charter |= uint32_t(1) << ln.slot;
    else
      v.mst_fixed |= uint32_t(1) << ln.fixed_id;
  }
  if (v.comps == 1 && v.total_k <= af_contract_cap_v)
    v.outcome = 'W';
  else if (v.comps > 1)
    v.outcome = 'S';
}

inline std::string af_digest(const af_state_t &st) noexcept {
  af_view_t v;
  af_recompute(st, v);
  char buf[96];
  std::snprintf(buf, sizeof buf,
                "[F] c%llu,%llu h%06llx d%05llx t%llu k%llu"
                " n%llu o%u O %c",
                (unsigned long long)st.r, (unsigned long long)st.c,
                (unsigned long long)(st.fixed_open & 0xFFFFFFu),
                (unsigned long long)(st.charters & 0x3FFFFu),
                (unsigned long long)st.tide, (unsigned long long)v.total_k,
                (unsigned long long)v.comps, unsigned(st.overlay ? 1u : 0u),
                v.outcome);
  return std::string(buf);
}

inline void af_apply_key(af_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    af_load(st);
    st.msg = "the folio resets -- the tide calms , the web whole";
    return;
  }
  if (key == 'm') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "the ferryweb overlay on -- the spanning tree"
                        : "the ferryweb overlay off";
    return;
  }
  if (key == 't') {
    st.tide = (st.tide + 1) % 10;
    st.msg = st.tide ? std::string("the tide rises -- the open-sea verticals "
                                   "now cost ") +
                           std::to_string(af_v_base_fare_v + st.tide)
                     : "the tide falls back to calm";
    return;
  }
  if (key == 'h' || key == 'a' || key == '4') {
    if (st.c == 0) {
      st.msg = "the folio 's west edge -- no further west";
      return;
    }
    --st.c;
    st.msg = "the cursor pans west";
    return;
  }
  if (key == 'l' || key == 'd' || key == '6') {
    if (st.c + 1 >= af_cols_v) {
      st.msg = "the folio 's east edge -- no further east";
      return;
    }
    ++st.c;
    st.msg = "the cursor pans east";
    return;
  }
  if (key == 'k' || key == 'w' || key == '8') {
    if (st.r == 0) {
      st.msg = "the folio 's north edge -- no further north";
      return;
    }
    --st.r;
    st.msg = "the cursor pans north";
    return;
  }
  if (key == 'j' || key == 's' || key == '2') {
    if (st.r + 1 >= af_rows_v) {
      st.msg = "the folio 's south edge -- no further south";
      return;
    }
    ++st.r;
    st.msg = "the cursor pans south";
    return;
  }
  if (key == 'x') { // mothball / restore the east line at the cursor
    if (st.c + 1 >= af_cols_v) {
      st.msg = "no east line at the folio 's east edge";
      return;
    }
    const uint32_t bit = uint32_t(1) << af_h_id(st.r, st.c);
    st.fixed_open ^= bit;
    st.msg = std::string("the east line off island ") +
             std::to_string(unsigned(af_node(st.r, st.c))) +
             (st.fixed_open & bit ? " reopens" : " is mothballed");
    return;
  }
  if (key == 'c') { // mothball / restore the south line at the cursor
    if (st.r + 1 >= af_rows_v) {
      st.msg = "no south line at the folio 's south edge";
      return;
    }
    const uint32_t bit = uint32_t(1) << af_v_id(st.r, st.c);
    st.fixed_open ^= bit;
    st.msg = std::string("the south line off island ") +
             std::to_string(unsigned(af_node(st.r, st.c))) +
             (st.fixed_open & bit ? " reopens" : " is mothballed");
    return;
  }
  if (key == 'g') { // charter / cancel the down-right diagonal at the cursor
    if (st.r + 1 >= af_rows_v || st.c + 1 >= af_cols_v) {
      st.msg = "no down-right charter from this folio corner";
      return;
    }
    const uint32_t bit = uint32_t(1) << af_dr_slot(st.r, st.c);
    st.charters ^= bit;
    st.msg = st.charters & bit
                 ? std::string("a charter drawn : island ") +
                       std::to_string(unsigned(af_node(st.r, st.c))) + " -> " +
                       std::to_string(unsigned(af_node(st.r + 1, st.c + 1)))
                 : "the down-right charter is cancelled";
    return;
  }
  if (key == 'b') { // charter / cancel the down-left diagonal at the cursor
    if (st.r + 1 >= af_rows_v || st.c == 0) {
      st.msg = "no down-left charter from this folio corner";
      return;
    }
    const uint32_t bit = uint32_t(1) << af_dl_slot(st.r, st.c);
    st.charters ^= bit;
    st.msg = st.charters & bit
                 ? std::string("a charter drawn : island ") +
                       std::to_string(unsigned(af_node(st.r, st.c))) + " -> " +
                       std::to_string(unsigned(af_node(st.r + 1, st.c - 1)))
                 : "the down-left charter is cancelled";
    return;
  }
  // unknown keys are ignored ( no state , no flash )
}

/* ------------------------------------------------------------------ the
   independent brute : a hand-rolled Kruskal ( the arcs sorted by
   ( fare , arc order ) , a plain union-find accept ) -- no shared code
   with the lib 's kernels */
struct af_brute_t {
  uintlen_t total{};
  uintlen_t edges{};
};

inline af_brute_t af_brute_mst(const af_state_t &st) noexcept {
  af_brute_t ret{};
  const std::vector<af_line_t> lines = af_live_lines(st);
  std::vector<std::vector<uintlen_t>> rows(af_islands_v);
  uintlen_t pair_line[af_islands_v][af_islands_v];
  for (uintlen_t a = 0; a < af_islands_v; a++)
    for (uintlen_t b = 0; b < af_islands_v; b++)
      pair_line[a][b] = uintlen_t(-1);
  for (const af_line_t &ln : lines) {
    rows[ln.a].push_back(ln.b);
    rows[ln.b].push_back(ln.a);
    pair_line[ln.a][ln.b] = uintlen_t(&ln - lines.data());
    pair_line[ln.b][ln.a] = uintlen_t(&ln - lines.data());
  }
  struct arc_t {
    uintlen_t id, u, v, fare;
  };
  std::vector<arc_t> arcs;
  for (uintlen_t u = 0; u < af_islands_v; u++)
    for (const uintlen_t w : rows[u])
      arcs.push_back(
          arc_t{uintlen_t(arcs.size()), u, w, lines[pair_line[u][w]].fare});
  std::vector<uintlen_t> parent(af_islands_v);
  for (uintlen_t i = 0; i < af_islands_v; i++)
    parent[i] = i;
  auto find = [&parent](uintlen_t x) noexcept {
    while (parent[x] != x) {
      parent[x] = parent[parent[x]];
      x = parent[x];
    }
    return x;
  };
  std::vector<uint32_t> order;
  for (uint32_t i = 0; i < arcs.size(); i++)
    order.push_back(i);
  std::stable_sort(order.begin(), order.end(), [&arcs](uint32_t x, uint32_t y) {
    return arcs[x].fare < arcs[y].fare;
  });
  for (const uint32_t idx : order) {
    const arc_t &arc = arcs[idx];
    const uintlen_t ra = find(arc.u), rb = find(arc.v);
    if (ra == rb)
      continue;
    parent[ra] = rb;
    ret.total += arc.fare;
    ++ret.edges;
  }
  return ret;
}

/* ------------------------------------------------------------------ the
   render : 24 rows x 80 columns , recomputed per step */
inline void af_render(const af_state_t &st, std::string &out) {
  out.clear();
  out += "\x1b[2J\x1b[H";
  char buf[96];
  std::snprintf(buf, sizeof buf, "ATLASFOLIO -- the ferryweb desk -- tick %llu",
                (unsigned long long)st.tick);
  dlv_row(out, buf);
  dlv_row(out, "keys: hjkl pan  x east line  c south line  g/b charters  t"
               " tide  m overlay  r reset  q quit");
  dlv_row(out, std::string(" >> ") + st.msg.substr(0, 72));
  af_view_t v;
  af_recompute(st, v);
  for (uintlen_t r = 0; r < af_rows_v; r++) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < af_cols_v; c++) {
      line += char(r == st.r && c == st.c ? '[' : ' ');
      line += "0123456789ABCDEF"[af_node(r, c)];
      line += char(r == st.r && c == st.c ? ']' : ' ');
      if (c + 1 < af_cols_v) {
        const uint32_t bit = uint32_t(1) << af_h_id(r, c);
        const bool open = st.fixed_open & bit;
        const bool chosen = v.mst_fixed & bit;
        line += open ? char(st.overlay && chosen ? '=' : '-') : char('x');
      }
    }
    dlv_row(out, line);
    if (r + 1 < af_rows_v) {
      std::string vert = "  ";
      for (uintlen_t c = 0; c < af_cols_v; c++) {
        const uint32_t bit = uint32_t(1) << af_v_id(r, c);
        const bool open = st.fixed_open & bit;
        const bool chosen = v.mst_fixed & bit;
        vert += open ? char(st.overlay && chosen ? '!' : '|') : '.';
        vert += "   ";
      }
      dlv_row(out, vert);
    }
  }
  dlv_row(out, "");
  std::snprintf(buf, sizeof buf,
                "contract : total <= %llu with the web whole -- now k=%llu"
                " p=%llu b=%llu comps=%llu tide=%llu",
                (unsigned long long)af_contract_cap_v,
                (unsigned long long)v.total_k, (unsigned long long)v.total_p,
                (unsigned long long)v.total_b, (unsigned long long)v.comps,
                (unsigned long long)st.tide);
  dlv_row(out, buf);
  dlv_row(out, v.outcome == 'W'
                   ? "THE FOLIO BALANCES -- the charterweb is the minimum"
               : v.outcome == 'S'
                   ? "the folio is SPLIT -- islands beyond the ferries"
                   : "the folio is whole -- the total is above the cap");
  dlv_bar(out, "the fare ledger ( total )", v.total_k, 40, '#');
  dlv_row(out, "fares: - east 1 | straits 2 | charters 3 | verticals 4+tide");
  {
    std::string cl = " charters:";
    uintlen_t drawn = 0;
    for (uintlen_t r = 0; r + 1 < af_rows_v; r++)
      for (uintlen_t c = 0; c < af_cols_v; c++) {
        if (c + 1 < af_cols_v &&
            (st.charters & (uint32_t(1) << af_dr_slot(r, c)))) {
          cl += " dr";
          cl += char('0' + int(r));
          cl += char('0' + int(c));
          ++drawn;
        }
        if (c >= 1 && (st.charters & (uint32_t(1) << af_dl_slot(r, c)))) {
          cl += " dl";
          cl += char('0' + int(r));
          cl += char('0' + int(c));
          ++drawn;
        }
      }
    if (!drawn)
      cl += " none";
    dlv_row(out, cl);
  }
  dlv_row(out, af_digest(st));
  while (std::ranges::count(out, '\n') < int(dlv_frame_rows_v))
    dlv_row(out, "");
}

} // namespace af_detail

/* the app face : the closure 's captures ARE the state . */
inline tui_app_t make_atlasfolio_app() noexcept {
  af_detail::af_state_t st{};
  af_detail::af_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      af_detail::af_apply_key(st, key);
    ++st.tick;
    af_detail::af_render(st, io);
    if (st.quit) {
      const std::string bye =
          "ATLASFOLIO closed -- the charters keep their fares";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

/* ------------------------------------------------------------------ the
   suite : the pinned facts + the self-fuzz + the frame audit */
inline int run_atlasfolio() {
  using namespace af_detail;
  dlv_facts_t facts{"atlasfolio"};
  const af_state_t base = [] {
    af_state_t st{};
    af_load(st);
    return st;
  }();
  af_view_t v;
  af_recompute(base, v);
  const af_brute_t brute = af_brute_mst(base);

  facts.check_val("the baseline ferryweb toll is the pinned 26", v.total_k, 26);
  facts.check("THE CRITERION : kruskal / prim / boruvka price ONE toll",
              v.total_k == v.total_p && v.total_p == v.total_b);
  facts.check("the brute Kruskal agrees with the lib toll",
              brute.total == v.total_k);
  facts.check_val("the spanning tree holds fifteen lines", v.mst_edges, 15);
  facts.check_val("the web is whole ( one component )", v.comps, 1);
  facts.check("the forest law : 16 - 15 = one component",
              af_islands_v - v.mst_edges == v.comps);
  facts.check("the baseline digest is pinned",
              af_digest(base) ==
                  std::string("[F] c1,1 hffffff d00000 t0 k26 n1 o0 O p"));

  /* the strait census : the two fare-2 straits sit on the pinned ids */
  facts.check_val("strait one is the (1,0)-(1,1) crossing",
                  af_h_fare(af_h_id(1, 0)), 2);
  facts.check_val("strait two is the (2,2)-(2,3) crossing",
                  af_h_fare(af_h_id(2, 2)), 2);
  facts.check_val("the (0,0)-(0,1) crossing rides fare 1",
                  af_h_fare(af_h_id(0, 0)), 1);

  /* the interactive gates */
  const char *why = "";
  {
    std::string fa{}, fb{}, fc{}, fd{}, fe{};
    tui_app_t a = make_atlasfolio_app();
    tui_app_t b = make_atlasfolio_app();
    tui_app_t c = make_atlasfolio_app();
    tui_app_t d = make_atlasfolio_app();
    tui_app_t e = make_atlasfolio_app();
    tui_host_t::run_scripted(a, "g", 2, fa);
    tui_host_t::run_scripted(b, "x", 2, fb);
    tui_host_t::run_scripted(c, "t", 2, fc);
    tui_host_t::run_scripted(d, "b", 2, fd);
    tui_host_t::run_scripted(e, "m", 2, fe);
    facts.check("script 'g' vs 'x' answer different frame streams", fa != fb);
    facts.check("script 'g' vs 't' answer different frame streams", fa != fc);
    facts.check("script 'x' vs 'b' answer different frame streams", fb != fd);
    facts.check("script 't' vs 'm' answer different frame streams", fc != fe);
    facts.check("script 'g' audits as 3 clean 24x80 frames",
                dlv_audit_frames(fa, 3, why));
    facts.check("'g' charters the down-right diagonal ( toll 26 -> 25 )",
                dlv_last_digest(fa, "F") ==
                    std::string("[F] c1,1 hffffff d00010 t0 k25 n1 o0 O p"));
    facts.check("'x' mothballs the east line off island 5 ( toll rises )",
                dlv_last_digest(fb, "F") ==
                    std::string("[F] c1,1 hffffef d00000 t0 k29 n1 o0 O p"));
    facts.check("'t' raises the tide one notch ( toll rises )",
                dlv_last_digest(fc, "F") ==
                    std::string("[F] c1,1 hffffff d00000 t1 k29 n1 o0 O p"));
    facts.check("'b' charters the down-left diagonal ( toll 26 -> 25 )",
                dlv_last_digest(fd, "F") ==
                    std::string("[F] c1,1 hffffff d01000 t0 k25 n1 o0 O p"));
    facts.check("'m' flips the overlay bit alone",
                dlv_last_digest(fe, "F") ==
                    std::string("[F] c1,1 hffffff d00000 t0 k26 n1 o1 O p"));
  }
  {
    /* one charter ( fare 3 ) replaces an open-sea vertical ( 4 ) : the
       toll drops 26 -> 25 */
    af_state_t st = base;
    st.charters = uint32_t(1) << af_dr_slot(0, 0);
    af_view_t vc;
    af_recompute(st, vc);
    facts.check_val("one down-right charter drops the toll to 25", vc.total_k,
                    25);
    facts.check("the trio agrees on the charter web",
                vc.total_k == vc.total_p && vc.total_p == vc.total_b);
    facts.check("the brute agrees on the charter web",
                af_brute_mst(st).total == 25);
  }
  {
    /* the diagonal chain : three charters ride the four rows -- the
       toll hits the 23 cap and THE FOLIO BALANCES */
    af_state_t st = base;
    st.charters = (uint32_t(1) << af_dr_slot(0, 0)) |
                  (uint32_t(1) << af_dr_slot(1, 1)) |
                  (uint32_t(1) << af_dr_slot(2, 2));
    af_view_t vw;
    af_recompute(st, vw);
    facts.check_val("the diagonal chain prices the web at 23", vw.total_k, 23);
    facts.check("THE FOLIO BALANCES on the diagonal chain", vw.outcome == 'W');
    facts.check("the brute agrees on the balanced web",
                af_brute_mst(st).total == 23);
  }
  {
    /* the tide raises the open-sea verticals : 26 -> 29 */
    af_state_t st = base;
    st.tide = 1;
    af_view_t vt;
    af_recompute(st, vt);
    facts.check_val("one tide notch raises the toll to 29", vt.total_k, 29);
    facts.check("the trio agrees on the rough sea",
                vt.total_k == vt.total_p && vt.total_p == vt.total_b);
  }
  {
    /* mothballing a needed crossing forces the detour : the toll rises */
    af_state_t st = base;
    st.fixed_open &= ~(uint32_t(1) << af_h_id(0, 0));
    af_view_t vm;
    af_recompute(st, vm);
    facts.check("mothballing the (0,0) crossing raises the toll",
                vm.total_k > 26);
    facts.check("the trio agrees on the mothballed web",
                vm.total_k == vm.total_p && vm.total_p == vm.total_b);
    facts.check("the brute agrees on the mothballed web",
                af_brute_mst(st).total == vm.total_k);
  }
  {
    /* a split folio : all verticals mothballed and no charters */
    af_state_t st = base;
    for (uintlen_t r = 0; r + 1 < af_rows_v; r++)
      for (uintlen_t c = 0; c < af_cols_v; c++)
        st.fixed_open &= ~(uint32_t(1) << af_v_id(r, c));
    af_view_t vs;
    af_recompute(st, vs);
    facts.check_val("no verticals and no charters : the folio splits", vs.comps,
                    4);
    facts.check("the split outcome shows 'S'", vs.outcome == 'S');
  }
  {
    std::string fr{};
    tui_app_t a = make_atlasfolio_app();
    tui_host_t::run_scripted(a, "gkhgjjllg", 3, fr);
    facts.check("the charter-chain game audits as 12 clean frames",
                dlv_audit_frames(fr, 12, why));
    facts.check("playing 'gkhgjjllg' wins the contract ( THE FOLIO BALANCES )",
                dlv_last_digest(fr, "F") ==
                    std::string("[F] c2,2 hffffff d00111 t0 k23 n1 o0 O W"));
    af_state_t m = base;
    m.charters = (uint32_t(1) << af_dr_slot(0, 0)) |
                 (uint32_t(1) << af_dr_slot(1, 1)) |
                 (uint32_t(1) << af_dr_slot(2, 2));
    af_view_t vfinal;
    af_recompute(m, vfinal);
    facts.check("the hand-built chain agrees with the played one",
                vfinal.outcome == 'W' && vfinal.total_k == 23);
  }
  {
    std::string fz{};
    tui_app_t a = make_atlasfolio_app();
    tui_host_t::run_scripted(a, "zyz19", 1, fz);
    af_view_t vidle;
    af_recompute(base, vidle);
    facts.check("unknown keys leave the toll alone",
                dlv_last_digest(fz, "F") == af_digest(base));
  }
  {
    std::string fq{};
    tui_app_t a = make_atlasfolio_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    facts.check("'q' quits on its own step ( steps == 0 )", steps == 0);
    facts.check("the quitting step streams no frame", fq.empty());
  }
  {
    std::string fe{};
    tui_app_t a = make_atlasfolio_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    facts.check("three idle ticks render three clean frames",
                dlv_audit_frames(fe, 3, why));
    facts.check("idle ticks keep the baseline digest",
                dlv_last_digest(fe, "F") == af_digest(base));
  }
  {
    std::string fr{};
    tui_app_t a = make_atlasfolio_app();
    tui_host_t::run_scripted(a, "xcgbtllhjmrr", 1, fr);
    facts.check("reset after a twelve-key scramble answers the baseline",
                dlv_last_digest(fr, "F") == af_digest(base));
  }
  {
    tui_app_t a = make_atlasfolio_app();
    tui_host_t host{};
    std::string cap{};
    host.run_piped(a, "g", 12, cap);
    facts.check("the piped capture holds whole frames only",
                cap.size() % dlv_frame_bytes_v == 0);
    facts.check("the piped capture starts with the clear-screen escape",
                cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    facts.check("the piped capture holds >= 3 frames",
                cap.size() / dlv_frame_bytes_v >= 3);
    facts.check("the piped last frame lands the charter or the pre-race "
                "baseline",
                dlv_last_digest(cap, "F") == af_digest([] {
                  af_state_t st{};
                  af_load(st);
                  st.charters = uint32_t(1) << af_dr_slot(1, 1);
                  return st;
                }()) ||
                    dlv_last_digest(cap, "F") == af_digest(base));
  }

  /* the self-fuzz : random webs ( mothballed lines , charters , tides )
     -- the trio vs the brute Kruskal + the forest law + whole random
     key scripts replayed app-vs-model */
  {
    dlv_fuzz_t fuzz;
    dlv_rng_t rng;
    const char pool[14] = {'h', 'j', 'k', 'l', 'x', 'c', 'g',
                           'b', 't', 'm', 'r', 'z', 'y', 'w'};
    for (uintlen_t trial = 0; trial < 320; ++trial) {
      af_state_t st{};
      af_load(st);
      st.r = rng.pick(af_rows_v);
      st.c = rng.pick(af_cols_v);
      st.tide = rng.pick(10);
      st.fixed_open = uint32_t(rng.next() & 0xFFFFFFu);
      st.charters = uint32_t(rng.next() & 0x3FFFFu);
      af_view_t v2;
      af_recompute(st, v2);
      const af_brute_t b2 = af_brute_mst(st);
      fuzz.note(v2.total_k == v2.total_p && v2.total_p == v2.total_b);
      fuzz.note(v2.total_k == b2.total);
      fuzz.note(v2.mst_edges == b2.edges);
      fuzz.note(af_islands_v - v2.mst_edges == v2.comps);
      fuzz.note((v2.outcome == 'W') ==
                (v2.comps == 1 && v2.total_k <= af_contract_cap_v));
      fuzz.note((v2.outcome == 'S') == (v2.comps > 1));
      /* the app-vs-model replay */
      if ((trial & 3u) == 0u) {
        std::string script{};
        const uintlen_t len = uintlen_t(1 + rng.pick(18));
        for (uintlen_t i = 0; i < len; i++)
          script += pool[rng.pick(14)];
        tui_app_t app = make_atlasfolio_app();
        std::string frames{};
        tui_host_t::run_scripted(app, script, 1, frames);
        af_state_t m{};
        af_load(m);
        for (const char k : script) {
          if (k == 'r')
            af_load(m);
          else if (k == 'q')
            m.quit = true;
          else if (k == 't')
            m.tide = (m.tide + 1) % 10;
          else if (k == 'm')
            m.overlay = !m.overlay;
          else if (k == 'h' || k == 'a' || k == '4') {
            if (m.c)
              --m.c;
          } else if (k == 'l' || k == 'd' || k == '6') {
            if (m.c + 1 < af_cols_v)
              ++m.c;
          } else if (k == 'k' || k == 'w' || k == '8') {
            if (m.r)
              --m.r;
          } else if (k == 'j' || k == 's' || k == '2') {
            if (m.r + 1 < af_rows_v)
              ++m.r;
          } else if (k == 'x') {
            if (m.c + 1 < af_cols_v)
              m.fixed_open ^= uint32_t(1) << af_h_id(m.r, m.c);
          } else if (k == 'c') {
            if (m.r + 1 < af_rows_v)
              m.fixed_open ^= uint32_t(1) << af_v_id(m.r, m.c);
          } else if (k == 'g') {
            if (m.r + 1 < af_rows_v && m.c + 1 < af_cols_v)
              m.charters ^= uint32_t(1) << af_dr_slot(m.r, m.c);
          } else if (k == 'b') {
            if (m.r + 1 < af_rows_v && m.c)
              m.charters ^= uint32_t(1) << af_dl_slot(m.r, m.c);
          }
        }
        fuzz.note(dlv_last_digest(frames, "F") == af_digest(m));
        fuzz.note(frames.size() % dlv_frame_bytes_v == 0);
      }
    }
    fuzz.finish("atlasfolio");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_d_usage_atlasfolio(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_atlasfolio();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_AGENT_D_ATLASFOLIO_FILE_
