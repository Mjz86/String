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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_pairbay_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_pairbay_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/matching.hpp"
#include "../../../tui_host.hpp"

// OPERATIONS DECK project 4 -- PAIRBAY ( agent_h , the matching face ) :
// a maintenance rotation . the keyboard IS the shop floor : 't' ages every
// unit one shift ( a worn unit needs a senior tech ) , 's' services the
// cursor unit , 'd' decommissions it , 'v' sends the cursor tech on leave --
// and EVERY action re-runs the lib ' s kuhn maximum bipartite matching
// from scratch over the live eligibility relation
// ( calculate_maximum_bipartite_matching_kuhn , the hopcroft-karp twin for
// the cross-check , konig ' s minimum vertex cover for the on-call roster )
// so the pairs re-team live under the keys . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace pairbay_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t pairbay_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t pairbay_units = 8;
inline constexpr uintlen_t pairbay_techs = 6;
inline constexpr uintlen_t pairbay_wear_senior = 3;
inline constexpr uintlen_t pairbay_tech_level[pairbay_techs] = {1, 2, 1,
                                                                2, 1, 2};
inline constexpr uintlen_t pairbay_open_wear[pairbay_units] = {0, 1, 2, 0,
                                                               3, 1, 2, 0};

inline void pairbay_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string pairbay_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct pairbay_state_t {
  std::array<uintlen_t, pairbay_units> wear{};
  std::array<unsigned char, pairbay_units> down{};
  std::array<unsigned char, pairbay_techs> leave{};
  uintlen_t clock{};
  uintlen_t ucursor{0};
  uintlen_t tcursor{0};
  bool engines_view{false};
  bool cover_view{false};
  std::string msg{"the rotation is on -- every key re-pairs the crews"};
  bool quit{};
  uintlen_t tick{};
};

inline void pairbay_load(pairbay_state_t &st) noexcept {
  for (uintlen_t unit = 0; unit < pairbay_units; ++unit) {
    st.wear[unit] = pairbay_open_wear[unit];
    st.down[unit] = 0;
  }
  for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
    st.leave[tech] = 0;
  st.clock = 0;
  st.ucursor = 0;
  st.tcursor = 0;
  st.engines_view = false;
  st.cover_view = false;
  st.msg = "the rotation is on -- every key re-pairs the crews";
  st.quit = false;
}

inline uintlen_t pairbay_need(const pairbay_state_t &st,
                              uintlen_t unit) noexcept {
  return uintlen_t(1) + (st.wear[unit] >= pairbay_wear_senior ? 1u : 0u);
}

inline bool pairbay_eligible(const pairbay_state_t &st, uintlen_t unit,
                             uintlen_t tech) noexcept {
  return !st.down[unit] && !st.leave[tech] &&
         pairbay_tech_level[tech] >= pairbay_need(st, unit);
}

// the live recompute : the lib kuhn matching + the hopcroft-karp twin +
// konig 's cover over the CURRENT eligibility . pure function of the
// state ( no mutation ) .
struct pairbay_view_t {
  std::vector<uintlen_t> pair_of_unit{};
  std::vector<uintlen_t> unit_of_tech{};
  uintlen_t pairs{};
  uintlen_t hk_pairs{};
  uintlen_t agree{};
  uintlen_t events{};
  std::vector<char> cover{};
  uintlen_t cover_units{};
  uintlen_t cover_techs{};
  uintlen_t down_count{};
  uintlen_t leave_count{};
  uintlen_t wear_sum{};
};

inline void pairbay_recompute(const pairbay_state_t &st,
                              pairbay_view_t &v) noexcept {
  std::vector<std::vector<uintlen_t>> rows(pairbay_units);
  for (uintlen_t unit = 0; unit < pairbay_units; ++unit) {
    for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
      if (pairbay_eligible(st, unit, tech))
        rows[unit].push_back(tech);
  }
  const auto kuhn =
      calculate_maximum_bipartite_matching_kuhn(rows, pairbay_techs);
  const auto hk = calculate_maximum_bipartite_matching(rows, pairbay_techs);
  v.pair_of_unit = kuhn.right_of_left;
  v.unit_of_tech = kuhn.left_of_right;
  v.pairs = kuhn.size;
  v.hk_pairs = hk.size;
  v.agree = kuhn.size == hk.size ? 1u : 0u;
  v.cover = calculate_bipartite_minimum_vertex_cover(rows, pairbay_techs, kuhn);
  v.cover_units = 0;
  v.cover_techs = 0;
  for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
    v.cover_units += v.cover[unit] ? 1u : 0u;
  for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
    v.cover_techs += v.cover[pairbay_units + tech] ? 1u : 0u;
  v.down_count = 0;
  v.leave_count = 0;
  v.wear_sum = 0;
  for (uintlen_t unit = 0; unit < pairbay_units; ++unit) {
    v.down_count += st.down[unit] ? 1u : 0u;
    v.wear_sum += st.wear[unit];
  }
  for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
    v.leave_count += st.leave[tech] ? 1u : 0u;
  // the events count : one on_augment per re-paired crew ( the kuhn walk )
  v.events = 0;
  calculate_maximum_bipartite_matching_kuhn_events(
      pairbay_units, pairbay_techs,
      [&rows](uintlen_t unit, uintlen_t slot) noexcept {
        return rows[unit][slot];
      },
      [&rows](uintlen_t unit) noexcept { return uintlen_t(rows[unit].size()); },
      [&v](uintlen_t, uintlen_t) noexcept { ++v.events; });
}

inline std::string pairbay_digest(const pairbay_state_t &st,
                                  const pairbay_view_t &v) noexcept {
  std::string out = "[D] p";
  out += std::to_string(unsigned(v.pairs));
  out += " q";
  out += std::to_string(unsigned(v.agree));
  out += " w";
  out += std::to_string(unsigned(v.wear_sum));
  out += " d";
  out += std::to_string(unsigned(v.down_count));
  out += " e";
  out += std::to_string(unsigned(v.leave_count));
  out += " u";
  out += std::to_string(unsigned(st.ucursor));
  out += " t";
  out += std::to_string(unsigned(st.tcursor));
  out += " x";
  out += std::to_string(unsigned(st.engines_view ? 1u : 0u));
  out += " c";
  out += std::to_string(unsigned(st.cover_view ? 1u : 0u));
  return out;
}

inline void pairbay_apply_key(pairbay_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 't') {
    ++st.clock;
    for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
      if (!st.down[unit])
        ++st.wear[unit];
    st.msg = "the clock turns -- shift " + std::to_string(unsigned(st.clock)) +
             " ages the fleet";
    return;
  }
  if (key == 'j') {
    st.ucursor = (st.ucursor + uintlen_t(1)) % pairbay_units;
    st.msg = "unit cursor -> U" + std::to_string(unsigned(st.ucursor));
    return;
  }
  if (key == 'k') {
    st.ucursor = (st.ucursor + pairbay_units - uintlen_t(1)) % pairbay_units;
    st.msg = "unit cursor -> U" + std::to_string(unsigned(st.ucursor));
    return;
  }
  if (key == 'l') {
    st.tcursor = (st.tcursor + uintlen_t(1)) % pairbay_techs;
    st.msg = "tech cursor -> T" + std::to_string(unsigned(st.tcursor));
    return;
  }
  if (key == 'h') {
    st.tcursor = (st.tcursor + pairbay_techs - uintlen_t(1)) % pairbay_techs;
    st.msg = "tech cursor -> T" + std::to_string(unsigned(st.tcursor));
    return;
  }
  if (key == 's') {
    st.wear[st.ucursor] = 0;
    st.msg = "U" + std::to_string(unsigned(st.ucursor)) +
             " is serviced -- wear resets to 0";
    return;
  }
  if (key == 'd') {
    st.down[st.ucursor] = st.down[st.ucursor] ? 0 : 1;
    st.msg = st.down[st.ucursor]
                 ? "U" + std::to_string(unsigned(st.ucursor)) +
                       " is decommissioned -- it leaves the pool"
                 : "U" + std::to_string(unsigned(st.ucursor)) +
                       " returns to the pool";
    return;
  }
  if (key == 'v') {
    st.leave[st.tcursor] = st.leave[st.tcursor] ? 0 : 1;
    st.msg = st.leave[st.tcursor] ? "T" + std::to_string(unsigned(st.tcursor)) +
                                        " goes on leave -- off the roster"
                                  : "T" + std::to_string(unsigned(st.tcursor)) +
                                        " is back from leave";
    return;
  }
  if (key == 'x') {
    st.engines_view = !st.engines_view;
    st.msg = st.engines_view ? "the engine cross-check -- kuhn vs hopcroft-karp"
                             : "the engine view is off";
    return;
  }
  if (key == 'c') {
    st.cover_view = !st.cover_view;
    st.msg = st.cover_view ? "konig cover view -- the must-watch roster"
                           : "the cover view is off";
    return;
  }
  if (key == 'r') {
    pairbay_load(st);
    st.msg = "the shop resets -- the opening rotation";
    return;
  }
}

inline void pairbay_render(const pairbay_state_t &st,
                           std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "PAIRBAY -- maintenance rotation, the matching re-pairs ";
  title += pulse[st.tick % 4];
  pairbay_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title),
              out);
  pairbay_pad(" keys: j/k=unit h/l=tech t=age s=fix d=down v=leave x=eng "
              "c=cover r=reset q=quit",
              out);
  pairbay_view_t v;
  pairbay_recompute(st, v);
  std::string hud = pairbay_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " pairs {}/{} techs  on-call {}  cover {}  clock {}  wear {}">(),
      unsigned(v.pairs), unsigned(pairbay_techs),
      unsigned(pairbay_techs - v.leave_count),
      unsigned(v.cover_units + v.cover_techs), unsigned(st.clock),
      unsigned(v.wear_sum)));
  pairbay_pad(" " + hud, out);
  pairbay_pad(std::string(" >> ") + st.msg, out);
  // the unit roster : 8 rows
  for (uintlen_t unit = 0; unit < pairbay_units; ++unit) {
    const uintlen_t bar = st.wear[unit] < 8 ? st.wear[unit] : 8;
    std::string line = " ";
    line += unit == st.ucursor ? '>' : ' ';
    line += "U" + std::to_string(unsigned(unit)) + " wear ";
    line += std::string(bar, '#') + std::string(8 - bar, '.');
    line += " (" + std::to_string(unsigned(st.wear[unit])) + ") need " +
            std::to_string(unsigned(pairbay_need(st, unit)));
    if (st.down[unit])
      line += "  DOWN";
    else if (v.pair_of_unit[unit] == none_v)
      line += "  FREE";
    else
      line += "  PAIR T" + std::to_string(unsigned(v.pair_of_unit[unit]));
    pairbay_pad(line, out);
  }
  {
    std::string line = " techs:";
    for (uintlen_t tech = 0; tech < pairbay_techs; ++tech) {
      line += " ";
      line += tech == st.tcursor ? '>' : ' ';
      line += "T" + std::to_string(unsigned(tech)) + "L" +
              std::to_string(unsigned(pairbay_tech_level[tech]));
      if (st.leave[tech])
        line += 'V';
      else if (v.cover[pairbay_units + tech])
        line += '*';
      else
        line += ' ';
    }
    pairbay_pad(line, out);
  }
  // the eligibility grid : two units per row , four rows
  for (uintlen_t row = 0; row < uintlen_t(4); ++row) {
    std::string line = " ";
    for (uintlen_t half = 0; half < uintlen_t(2); ++half) {
      const uintlen_t unit = half * uintlen_t(4) + row;
      if (half)
        line += "   ";
      line += "U" + std::to_string(unsigned(unit)) + ":";
      for (uintlen_t tech = 0; tech < pairbay_techs; ++tech) {
        if (st.down[unit])
          line += '-';
        else if (!pairbay_eligible(st, unit, tech))
          line += st.leave[tech] ? 'v' : '.';
        else if (v.pair_of_unit[unit] == tech)
          line += '*';
        else
          line += 'o';
      }
    }
    pairbay_pad(line, out);
  }
  {
    std::string line = " cover (must-watch):";
    if (!st.cover_view) {
      line = " cover: 'c' lights konig 's minimum vertex cover (the "
             "on-call roster)";
    } else {
      for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
        if (v.cover[unit])
          line += " U" + std::to_string(unsigned(unit));
      for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
        if (v.cover[pairbay_units + tech])
          line += " T" + std::to_string(unsigned(tech));
    }
    pairbay_pad(line, out);
  }
  {
    std::string line = " engines:";
    if (!st.engines_view) {
      line += " 'x' cross-checks kuhn against hopcroft-karp";
    } else {
      line += " kuhn " + std::to_string(unsigned(v.pairs)) + " vs hk " +
              std::to_string(unsigned(v.hk_pairs)) + " -- " +
              (v.agree ? "AGREE" : "DIVERGE");
    }
    pairbay_pad(line, out);
  }
  pairbay_pad(" clock " + std::to_string(unsigned(st.clock)) +
                  " shifts -- wear >= 3 needs a senior ( L2 ) tech",
              out);
  pairbay_pad(" ops: 't' ages every unit one shift , 's' services the "
              "cursor unit",
              out);
  pairbay_pad(" legend: o eligible * the pair V leave v tech away - unit "
              "down",
              out);
  pairbay_pad("", out);
  pairbay_pad(" " + pairbay_digest(st, v), out);
  while (out.size() < pairbay_frame_bytes)
    pairbay_pad("", out);
  out.resize(pairbay_frame_bytes);
}

} // namespace pairbay_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_pairbay_app() noexcept {
  pairbay_detail::pairbay_state_t st{};
  pairbay_detail::pairbay_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      pairbay_detail::pairbay_apply_key(st, key);
    ++st.tick;
    pairbay_detail::pairbay_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "PAIRBAY closed -- the shop keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace pairbay_detail {

inline bool pairbay_audit_frames(const std::string &frames,
                                 uintlen_t expect_count,
                                 const char *&why) noexcept {
  why = "";
  if (frames.size() % pairbay_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / pairbay_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * pairbay_frame_bytes, pairbay_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape sequence inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row) {
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
    }
  }
  return true;
}

inline std::string pairbay_last_digest(const std::string &frames) noexcept {
  if (frames.size() < pairbay_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pairbay_frame_bytes, pairbay_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t pairbay_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent matching oracle : an exact bitmask dynamic program
// over the tech roster ( at most 6 techs -> 64 masks ) , no shared code
// with the lib ' s kuhn / hopcroft-karp walks .
inline uintlen_t pairbay_bitmask_max_pairs(
    uintlen_t unit_count, uintlen_t tech_count,
    const std::vector<std::vector<char>> &eligible) noexcept {
  const uintlen_t masks = uintlen_t(1) << tech_count;
  std::vector<std::vector<uintlen_t>> table(unit_count + uintlen_t(1),
                                            std::vector<uintlen_t>(masks, 0));
  for (uintlen_t unit = unit_count; unit-- > 0;) {
    for (uintlen_t mask = 0; mask < masks; ++mask) {
      uintlen_t best_here = table[unit + uintlen_t(1)][mask];
      for (uintlen_t tech = 0; tech < tech_count; ++tech) {
        if (!eligible[unit][tech] || (mask & (uintlen_t(1) << tech)))
          continue;
        const uintlen_t cand =
            uintlen_t(1) +
            table[unit + uintlen_t(1)][mask | (uintlen_t(1) << tech)];
        if (cand > best_here)
          best_here = cand;
      }
      table[unit][mask] = best_here;
    }
  }
  return table[0][0];
}

// the independent replay model : mirrors the app 's state machine but
// computes the pairs with the bitmask oracle above .
struct pairbay_model_t {
  std::array<uintlen_t, pairbay_units> wear{};
  std::array<unsigned char, pairbay_units> down{};
  std::array<unsigned char, pairbay_techs> leave{};
  uintlen_t clock{};
  uintlen_t ucursor{0};
  uintlen_t tcursor{0};
  bool engines_view{false};
  bool cover_view{false};

  void load() {
    for (uintlen_t unit = 0; unit < pairbay_units; ++unit) {
      wear[unit] = pairbay_open_wear[unit];
      down[unit] = 0;
    }
    for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
      leave[tech] = 0;
    clock = 0;
    ucursor = 0;
    tcursor = 0;
    engines_view = false;
    cover_view = false;
  }
  uintlen_t need(uintlen_t unit) const {
    return uintlen_t(1) + (wear[unit] >= pairbay_wear_senior ? 1u : 0u);
  }
  uintlen_t pairs() const {
    std::vector<std::vector<char>> eligible(
        pairbay_units, std::vector<char>(pairbay_techs, 0));
    for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
      for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
        eligible[unit][tech] = (!down[unit] && !leave[tech] &&
                                pairbay_tech_level[tech] >= need(unit))
                                   ? 1
                                   : 0;
    return pairbay_bitmask_max_pairs(pairbay_units, pairbay_techs, eligible);
  }
  void key(char k) {
    if (k == 't') {
      ++clock;
      for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
        if (!down[unit])
          ++wear[unit];
      return;
    }
    if (k == 'j') {
      ucursor = (ucursor + uintlen_t(1)) % pairbay_units;
      return;
    }
    if (k == 'k') {
      ucursor = (ucursor + pairbay_units - uintlen_t(1)) % pairbay_units;
      return;
    }
    if (k == 'l') {
      tcursor = (tcursor + uintlen_t(1)) % pairbay_techs;
      return;
    }
    if (k == 'h') {
      tcursor = (tcursor + pairbay_techs - uintlen_t(1)) % pairbay_techs;
      return;
    }
    if (k == 's') {
      wear[ucursor] = 0;
      return;
    }
    if (k == 'd') {
      down[ucursor] = down[ucursor] ? 0 : 1;
      return;
    }
    if (k == 'v') {
      leave[tcursor] = leave[tcursor] ? 0 : 1;
      return;
    }
    if (k == 'x') {
      engines_view = !engines_view;
      return;
    }
    if (k == 'c') {
      cover_view = !cover_view;
      return;
    }
    if (k == 'r') {
      load();
      return;
    }
  }
  std::string digest() const {
    uintlen_t wear_sum = 0;
    uintlen_t down_count = 0;
    uintlen_t leave_count = 0;
    for (uintlen_t unit = 0; unit < pairbay_units; ++unit) {
      wear_sum += wear[unit];
      down_count += down[unit] ? 1u : 0u;
    }
    for (uintlen_t tech = 0; tech < pairbay_techs; ++tech)
      leave_count += leave[tech] ? 1u : 0u;
    std::string out = "[D] p";
    out += std::to_string(unsigned(pairs()));
    out += " q1 w";
    out += std::to_string(unsigned(wear_sum));
    out += " d";
    out += std::to_string(unsigned(down_count));
    out += " e";
    out += std::to_string(unsigned(leave_count));
    out += " u";
    out += std::to_string(unsigned(ucursor));
    out += " t";
    out += std::to_string(unsigned(tcursor));
    out += " x";
    out += std::to_string(unsigned(engines_view ? 1u : 0u));
    out += " c";
    out += std::to_string(unsigned(cover_view ? 1u : 0u));
    return out;
  }
};

} // namespace pairbay_detail

// >= 1000 deterministic seeded checks : the lib kuhn + hopcroft-karp vs the
// bitmask oracle over random eligibility matrices ( with the cover duality
// and the augment-event validity ) , plus random key scripts replayed
// through the real app and the independent model .
inline int run_pairbay_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace pairbay_detail;
  uint64_t state = seed ? seed : 0x706169723148ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  // arm A : random eligibility matrices -- kuhn vs hk vs the bitmask oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    const uintlen_t unit_count = uintlen_t(
        pairbay_next(state) % uintlen_t(pairbay_units + uintlen_t(1)));
    const uintlen_t tech_count =
        uintlen_t(1 + pairbay_next(state) % pairbay_techs);
    std::vector<std::vector<char>> eligible(unit_count,
                                            std::vector<char>(tech_count, 0));
    std::vector<std::vector<uintlen_t>> rows(unit_count);
    for (uintlen_t unit = 0; unit < unit_count; ++unit)
      for (uintlen_t tech = 0; tech < tech_count; ++tech) {
        eligible[unit][tech] =
            static_cast<char>(pairbay_next(state) % 3u ? 0 : 1);
        if (eligible[unit][tech])
          rows[unit].push_back(tech);
      }
    const auto kuhn =
        calculate_maximum_bipartite_matching_kuhn(rows, tech_count);
    const auto hk = calculate_maximum_bipartite_matching(rows, tech_count);
    const uintlen_t exact =
        pairbay_bitmask_max_pairs(unit_count, tech_count, eligible);
    ++checks;
    if (kuhn.size != exact || hk.size != exact)
      ++fails;
    ++checks;
    if (kuhn.size != hk.size)
      ++fails;
    // the pairing validity : every pair is a real edge , no tech twice
    bool valid = true;
    std::vector<unsigned char> seen(tech_count, 0);
    for (uintlen_t unit = 0; unit < unit_count; ++unit) {
      if (kuhn.right_of_left[unit] == none_v)
        continue;
      if (kuhn.right_of_left[unit] >= tech_count)
        valid = false;
      else {
        valid = valid && eligible[unit][kuhn.right_of_left[unit]];
        if (seen[kuhn.right_of_left[unit]])
          valid = false;
        seen[kuhn.right_of_left[unit]] = 1;
      }
    }
    ++checks;
    if (!valid)
      ++fails;
    // the cover duality : | cover | == | matching |
    const auto cover =
        calculate_bipartite_minimum_vertex_cover(rows, tech_count, kuhn);
    uintlen_t cover_size = 0;
    for (uintlen_t idx = 0; idx < cover.size(); ++idx)
      cover_size += cover[idx] ? 1u : 0u;
    ++checks;
    if (cover_size != kuhn.size)
      ++fails;
    // the events face : one on_augment per re-paired crew , and the pairs
    // it streams are real edges
    uintlen_t events = 0;
    bool events_valid = true;
    const auto kuhn2 = calculate_maximum_bipartite_matching_kuhn_events(
        unit_count, tech_count,
        [&rows](uintlen_t unit, uintlen_t slot) noexcept {
          return rows[unit][slot];
        },
        [&rows](uintlen_t unit) noexcept {
          return uintlen_t(rows[unit].size());
        },
        [&](uintlen_t unit, uintlen_t tech) noexcept {
          ++events;
          if (!eligible[unit][tech])
            events_valid = false;
        });
    // every streamed pair is a real edge and the plain twin agrees ;
    // the events fire per trail re-pair so the count rides >= the size
    ++checks;
    if (events < kuhn.size || !events_valid || kuhn2.size != kuhn.size)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "tjkhlsdvxcr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    pairbay_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + pairbay_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(pairbay_next(state) % key_bag.size())];
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (pairbay_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!pairbay_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("pairbay self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib matching 's answers , the
// input-driven transitions , the frame discipline .
inline bool run_pairbay_facts() noexcept {
  using namespace pairbay_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("pairbay: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  // the opening rotation : the lib kuhn 's pinned answer
  {
    pairbay_state_t st;
    pairbay_load(st);
    pairbay_view_t v;
    pairbay_recompute(st, v);
    fact(v.pairs == 6 && v.hk_pairs == 6 && v.agree,
         "the opening rotation pairs 6 crews ( kuhn agrees with hk )");
    fact(v.events == 21,
         "the kuhn events fire per trail re-pair : 21 events land the 6 pairs");
    fact(v.cover_units + v.cover_techs == v.pairs,
         "konig duality : | cover | == | matching | ( 6 )");
    uintlen_t free_units = 0;
    for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
      free_units += v.pair_of_unit[unit] == none_v ? 1u : 0u;
    fact(free_units == 2, "two units sit FREE ( 8 units , 6 techs )");
    bool sound = true;
    for (uintlen_t unit = 0; unit < pairbay_units; ++unit)
      if (v.pair_of_unit[unit] != none_v &&
          !pairbay_eligible(st, unit, v.pair_of_unit[unit]))
        sound = false;
    fact(sound, "every pinned pair rides a real eligibility edge");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d0 e0 u0 t0 x0 c0",
         "the opening digest : 6 pairs over wear-sum 9");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "t", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w17 d0 e0 u0 t0 x0 c0",
         "one 't' : every unit ages a shift ( wear 9 -> 17 ) , pairs hold");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tt", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w25 d0 e0 u0 t0 x0 c0",
         "two 't' : U2 crosses the senior line ( wear 2 -> 4 ) , pairs hold");
  }
  {
    // the wear cliff : keep aging until the juniors can not cover
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tttt", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p3 q1 w41 d0 e0 u0 t0 x0 c0",
         "four 't' : only the seniors L2 stay eligible -- 3 pairs");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "s", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d0 e0 u0 t0 x0 c0",
         "an 's' on the fresh U0 keeps the opening digest");
  }
  {
    // service the worn unit U4 ( cursor j x4 then s )
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjjjs", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w6 d0 e0 u4 t0 x0 c0",
         "'jjjjs' : U4 is serviced , the wear-sum falls to 6");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "d", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d1 e0 u0 t0 x0 c0",
         "a 'd' decommissions U0 -- 6 techs still cover the rest");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "v", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p5 q1 w9 d0 e1 u0 t0 x0 c0",
         "a 'v' : T0 goes on leave , a crew drops to 5 pairs");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "lv", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p5 q1 w9 d0 e1 u0 t1 x0 c0",
         "'lv' : the senior T1 goes on leave -- 5 pairs");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "x", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d0 e0 u0 t0 x1 c0",
         "a single 'x' flips the engines view ( x1 )");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "c", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d0 e0 u0 t0 x0 c1",
         "a single 'c' flips the cover view ( c1 )");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjjjjjjjjjjjjjjjk", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d0 e0 u7 t0 x0 c0",
         "sixteen 'j' and a 'k' : the unit cursor wraps to U7");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "llllllh", 0, frames);
    fact(pairbay_last_digest(frames) == "[D] p6 q1 w9 d0 e0 u0 t5 x0 c0",
         "six 'l' and an 'h' : the tech cursor wraps to T5");
  }
  {
    // the reset key restores the opening digest
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "ttlvdc", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(pairbay_last_digest(frames2) == "[D] p6 q1 w9 d0 e0 u0 t0 x0 c0",
         "'r' after six actions restores the opening digest");
  }
  {
    // the oracle agrees with the lib on the opening rotation and a script
    pairbay_model_t model;
    model.load();
    fact(model.digest() == "[D] p6 q1 w9 d0 e0 u0 t0 x0 c0",
         "the independent bitmask oracle answers the opening 6 pairs");
    tui_app_t app = make_pairbay_app();
    std::string frames;
    tui_host_t::run_scripted(app, "tjlvsdxcr", 0, frames);
    pairbay_model_t model2;
    model2.load();
    model2.key('t');
    model2.key('j');
    model2.key('l');
    model2.key('v');
    model2.key('s');
    model2.key('d');
    model2.key('x');
    model2.key('c');
    model2.key('r');
    fact(pairbay_last_digest(frames) == model2.digest(),
         "the oracle model reproduces the scripted digest");
  }
  {
    // the lib 's direct contract on a scratch rotation
    std::vector<std::vector<uintlen_t>> rows{{0}, {0, 1}, {2}, {1}};
    const auto res =
        calculate_maximum_bipartite_matching_kuhn(rows, uintlen_t(3));
    fact(res.size == 3 && res.right_of_left[0] == 0 &&
             res.right_of_left[1] == 1 && res.right_of_left[2] == 2 &&
             res.right_of_left[3] == none_v,
         "the scratch rotation pairs 3 of 4 units ( U3 loses the race )");
    const auto cover =
        calculate_bipartite_minimum_vertex_cover(rows, uintlen_t(3), res);
    uintlen_t cover_size = 0;
    for (uintlen_t idx = 0; idx < cover.size(); ++idx)
      cover_size += cover[idx] ? 1u : 0u;
    fact(cover_size == res.size,
         "the scratch cover duality : | cover | == | matching | ( 3 )");
    const auto none_rows = std::vector<std::vector<uintlen_t>>(2);
    const auto empty =
        calculate_maximum_bipartite_matching_kuhn(none_rows, uintlen_t(0));
    fact(empty.size == 0 && empty.right_of_left.size() == 2,
         "the tech-less rotation answers zero pairs over 2 free units");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_pairbay_app();
    tui_app_t app_b = make_pairbay_app();
    tui_app_t app_c = make_pairbay_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "t", 2, fa);
    tui_host_t::run_scripted(app_b, "v", 2, fb);
    tui_host_t::run_scripted(app_c, "d", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts t / v / d render three different frame streams");
    tui_app_t app_d = make_pairbay_app();
    tui_app_t app_e = make_pairbay_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "x", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script x vs script j differ ( engines vs cursor )");
    tui_app_t app_f = make_pairbay_app();
    tui_app_t app_g = make_pairbay_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "c", 2, ff);
    tui_host_t::run_scripted(app_g, "l", 2, fg);
    fact(ff != fg, "script c vs script l differ ( cover vs tech cursor )");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_pairbay_app();
    tui_app_t app_b = make_pairbay_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "tjvlsxcd", 4, frames_a);
    tui_host_t::run_scripted(app_b, "tjvlsxcd", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(pairbay_audit_frames(frames_a, 12, why),
         "the 12-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_pairbay_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * pairbay_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, pairbay_frame_bytes);
    fact(first != frames.substr(3 * pairbay_frame_bytes) &&
             pairbay_last_digest(frames) == pairbay_last_digest(first),
         "idle frames animate ( the pulse turns ) but the digest holds");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_pairbay_app();
    std::string capture;
    host_a.run_piped(app, "vq", 2, capture);
    const bool whole = capture.size() >= pairbay_frame_bytes;
    fact(whole && capture.substr(capture.size() - pairbay_frame_bytes)
                          .compare(0, 7, "\x1b[2J\x1b[H") == 0,
         "the piped capture ends in a whole frame ( both queues live )");
    const std::string tail =
        whole ? capture.substr(capture.size() - pairbay_frame_bytes)
              : std::string();
    fact(whole && tail.find("PAIRBAY closed") != std::string::npos,
         "the piped capture ends in the PAIRBAY goodbye frame");
    fact(whole && tail.find("pairs 5/6") != std::string::npos,
         "the piped 'v' ride shows the 5-pair leave state in the HUD");
  }
  {
    tui_app_t app = make_pairbay_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "xq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step ( the goodbye frame is the last )");
  }
  std::printf("pairbay: %d facts, %d failed\n", total, failed);
  return failed == 0;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_h_usage_pairbay(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_pairbay_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_pairbay_FILE_
