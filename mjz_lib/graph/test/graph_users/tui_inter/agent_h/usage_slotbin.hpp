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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_slotbin_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_slotbin_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../fold.hpp"
#include "../../../tui_host.hpp"

// OPERATIONS DECK project 3 -- SLOTBIN ( agent_h , the fold face ) :
// a warehouse slot planner . the keyboard IS the floor : keys rebin an
// item ( cycle its zone , cycle its weight class , flip its fragile flag )
// , walk the cursor , and switch the whole BINNING MODE -- and EVERY
// action re-runs the lib ' s equal-expression fold from scratch
// ( calculate_equal_expression_gropus : the arbitrary total-preorder
// comparator , the sort by ( comparator , id ) , the run-walk BEGINs-only
// group CSR ) so the whole bin roster rebuilds live under the keys .
// the same shelf under a different mode folds into a different CSR --
// that IS the grouping question answered again . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace slotbin_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t slotbin_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t slotbin_items = 16;
inline constexpr uintlen_t slotbin_modes = 4;
inline constexpr uintlen_t slotbin_max_bins = 9;

// the opening shelf : ( zone A/B/C , weight 1..3 , fragile )
inline constexpr uintlen_t slotbin_open_zone[slotbin_items] = {
    0, 0, 1, 1, 1, 2, 2, 2, 0, 1, 2, 0, 0, 1, 2, 0};
inline constexpr uintlen_t slotbin_open_weight[slotbin_items] = {
    1, 2, 1, 2, 3, 1, 2, 3, 3, 1, 1, 2, 3, 2, 3, 1};
inline constexpr uintlen_t slotbin_open_fragile[slotbin_items] = {
    0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0};
inline constexpr const char *slotbin_mode_name[slotbin_modes] = {
    "bin by zone then weight", "bin by weight then zone", "bin by zone only",
    "bin fragile apart from zone"};
inline constexpr const char *slotbin_zone_letter = "ABC";

inline void slotbin_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string slotbin_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct slotbin_state_t {
  std::array<uintlen_t, slotbin_items> zone{};
  std::array<uintlen_t, slotbin_items> weight{};
  std::array<uintlen_t, slotbin_items> fragile{};
  uintlen_t cursor{0};
  uintlen_t mode{0};
  std::string msg{"the floor is racked -- every key re-folds the bins"};
  bool quit{};
  uintlen_t tick{};
};

inline void slotbin_load(slotbin_state_t &st) noexcept {
  for (uintlen_t item = 0; item < slotbin_items; ++item) {
    st.zone[item] = slotbin_open_zone[item];
    st.weight[item] = slotbin_open_weight[item];
    st.fragile[item] = slotbin_open_fragile[item];
  }
  st.cursor = 0;
  st.mode = 0;
  st.msg = "the floor is racked -- every key re-folds the bins";
  st.quit = false;
}

// the mode 's rank tuple compare : a <=> b over ( zone , weight ) or the
// mode 's own spelling ( the fold ' s comparator decides rank + equivalence )
inline std::strong_ordering slotbin_cmp_item(const slotbin_state_t &st,
                                             uintlen_t lhs,
                                             uintlen_t rhs) noexcept {
  const uintlen_t lz = st.zone[lhs];
  const uintlen_t rz = st.zone[rhs];
  const uintlen_t lw = st.weight[lhs];
  const uintlen_t rw = st.weight[rhs];
  const uintlen_t lf = st.fragile[lhs];
  const uintlen_t rf = st.fragile[rhs];
  if (st.mode == 0) {
    if (lz != rz)
      return lz < rz ? std::strong_ordering::less
                     : std::strong_ordering::greater;
    if (lw != rw)
      return lw < rw ? std::strong_ordering::less
                     : std::strong_ordering::greater;
    return std::strong_ordering::equivalent;
  }
  if (st.mode == 1) {
    if (lw != rw)
      return lw < rw ? std::strong_ordering::less
                     : std::strong_ordering::greater;
    if (lz != rz)
      return lz < rz ? std::strong_ordering::less
                     : std::strong_ordering::greater;
    return std::strong_ordering::equivalent;
  }
  if (st.mode == 2) {
    if (lz != rz)
      return lz < rz ? std::strong_ordering::less
                     : std::strong_ordering::greater;
    return std::strong_ordering::equivalent;
  }
  if (lf != rf)
    return lf < rf ? std::strong_ordering::less : std::strong_ordering::greater;
  if (lz != rz)
    return lz < rz ? std::strong_ordering::less : std::strong_ordering::greater;
  return std::strong_ordering::equivalent;
}

// the live recompute : the lib fold over the CURRENT shelf and mode .
// pure function of the state ( no mutation ) .
struct slotbin_view_t {
  std::vector<uintlen_t> members{}; // edges : the sorted member ids
  std::vector<uintlen_t> begins{};  // nodes_index : the per-bin BEGINs
  uintlen_t bins{};
  uintlen_t largest{};
  uintlen_t checksum{};
};

inline void slotbin_recompute(const slotbin_state_t &st,
                              slotbin_view_t &v) noexcept {
  auto folded = calculate_equal_expression_gropus(
      slotbin_items, [&st](uintlen_t lhs, uintlen_t rhs) noexcept {
        return slotbin_cmp_item(st, lhs, rhs);
      });
  v.members = std::move(folded.edges);
  v.begins = std::move(folded.nodes_index);
  v.bins = uintlen_t(v.begins.size());
  v.largest = 0;
  for (uintlen_t bin = 0; bin < v.bins; ++bin) {
    const uintlen_t end = bin + uintlen_t(1) < v.bins
                              ? v.begins[bin + uintlen_t(1)]
                              : uintlen_t(v.members.size());
    if (end - v.begins[bin] > v.largest)
      v.largest = end - v.begins[bin];
  }
  v.checksum = 0;
  for (uintlen_t pos = 0; pos < v.members.size(); ++pos)
    v.checksum += (v.members[pos] + uintlen_t(1)) * (pos + uintlen_t(1));
}

inline std::string slotbin_bin_label(const slotbin_state_t &st, uintlen_t bin,
                                     const slotbin_view_t &v) noexcept {
  const uintlen_t head = v.members[v.begins[bin]];
  std::string label;
  if (st.mode == 0 || st.mode == 2) {
    label += slotbin_zone_letter[st.zone[head]];
    if (st.mode == 0)
      label += char('0' + st.weight[head]);
    return label;
  }
  if (st.mode == 1) {
    label += char('0' + st.weight[head]);
    label += slotbin_zone_letter[st.zone[head]];
    return label;
  }
  label += st.fragile[head] ? 'f' : 'n';
  label += slotbin_zone_letter[st.zone[head]];
  return label;
}

inline std::string slotbin_digest(const slotbin_state_t &st,
                                  const slotbin_view_t &v) noexcept {
  std::string out = "[D] g";
  out += std::to_string(unsigned(v.bins));
  out += " l";
  out += std::to_string(unsigned(v.largest));
  out += " x";
  out += std::to_string(unsigned(v.checksum));
  out += " k";
  out += std::to_string(unsigned(st.cursor));
  out += " m";
  out += std::to_string(unsigned(st.mode));
  return out;
}

inline void slotbin_apply_key(slotbin_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'j') {
    st.cursor = (st.cursor + uintlen_t(1)) % slotbin_items;
    st.msg = "cursor -> i" + std::to_string(unsigned(st.cursor));
    return;
  }
  if (key == 'k') {
    st.cursor = (st.cursor + slotbin_items - uintlen_t(1)) % slotbin_items;
    st.msg = "cursor -> i" + std::to_string(unsigned(st.cursor));
    return;
  }
  if (key == 'z') {
    st.zone[st.cursor] = (st.zone[st.cursor] + uintlen_t(1)) % uintlen_t(3);
    st.msg = "i" + std::to_string(unsigned(st.cursor)) + " rebins to zone " +
             std::string(1, slotbin_zone_letter[st.zone[st.cursor]]);
    return;
  }
  if (key == 'w') {
    st.weight[st.cursor] = st.weight[st.cursor] % uintlen_t(3) + uintlen_t(1);
    st.msg = "i" + std::to_string(unsigned(st.cursor)) +
             " takes weight class " +
             std::to_string(unsigned(st.weight[st.cursor]));
    return;
  }
  if (key == 'f') {
    st.fragile[st.cursor] = st.fragile[st.cursor] ? 0 : 1;
    st.msg = st.fragile[st.cursor]
                 ? "i" + std::to_string(unsigned(st.cursor)) + " is now fragile"
                 : "i" + std::to_string(unsigned(st.cursor)) +
                       " is stowed sturdy again";
    return;
  }
  if (key == 'm') {
    st.mode = (st.mode + uintlen_t(1)) % slotbin_modes;
    st.msg = "mode : " + std::string(slotbin_mode_name[st.mode]);
    return;
  }
  if (key == 'r') {
    slotbin_load(st);
    st.msg = "the shelf resets -- the opening rack";
    return;
  }
}

inline void slotbin_render(const slotbin_state_t &st,
                           std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "SLOTBIN -- warehouse rebinning, the fold re-answers ";
  title += pulse[st.tick % 4];
  slotbin_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title),
              out);
  slotbin_pad(" keys: j/k=cursor z=zone w=weight f=fragile m=mode r=reset "
              "q=quit",
              out);
  slotbin_view_t v;
  slotbin_recompute(st, v);
  std::string hud = slotbin_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, " bins {}  largest {}  items {}  mode {}">(),
      unsigned(v.bins), unsigned(v.largest), unsigned(slotbin_items),
      unsigned(st.mode)));
  slotbin_pad(" " + hud, out);
  slotbin_pad(std::string(" >> ") + st.msg, out);
  // the bin roster : up to 9 rows , one per bin of the live fold
  for (uintlen_t row = 0; row < slotbin_max_bins; ++row) {
    if (row >= v.bins) {
      slotbin_pad("", out);
      continue;
    }
    const uintlen_t end = row + uintlen_t(1) < v.bins
                              ? v.begins[row + uintlen_t(1)]
                              : uintlen_t(v.members.size());
    std::string line = " BIN ";
    line += slotbin_bin_label(st, row, v);
    line += " [";
    line += std::to_string(unsigned(end - v.begins[row]));
    line += "] ->";
    for (uintlen_t idx = v.begins[row]; idx < end; ++idx) {
      line += " i" + std::to_string(unsigned(v.members[idx]));
      if (st.fragile[v.members[idx]])
        line += "'";
    }
    slotbin_pad(line, out);
  }
  slotbin_pad(" shelf ( ' marks fragile , > the cursor ) :", out);
  for (uintlen_t row = 0; row < uintlen_t(4); ++row) {
    std::string line = " ";
    for (uintlen_t col = 0; col < uintlen_t(4); ++col) {
      const uintlen_t item = row * uintlen_t(4) + col;
      line += item == st.cursor ? '>' : ' ';
      line += slotbin_zone_letter[st.zone[item]];
      line += char('0' + st.weight[item]);
      line += st.fragile[item] ? '\'' : ' ';
    }
    slotbin_pad(line, out);
  }
  {
    uintlen_t zone_count[3] = {0, 0, 0};
    uintlen_t fragile_count = 0;
    for (uintlen_t item = 0; item < slotbin_items; ++item) {
      ++zone_count[st.zone[item]];
      fragile_count += st.fragile[item] ? 1u : 0u;
    }
    slotbin_pad(" zones: A" + std::to_string(unsigned(zone_count[0])) + " B" +
                    std::to_string(unsigned(zone_count[1])) + " C" +
                    std::to_string(unsigned(zone_count[2])) + "  fragile " +
                    std::to_string(unsigned(fragile_count)),
                out);
  }
  slotbin_pad(" mode " + std::to_string(unsigned(st.mode)) + " : " +
                  slotbin_mode_name[st.mode],
              out);
  slotbin_pad(" legend: BIN row = one fold class , i# = item id , ' = "
              "fragile",
              out);
  slotbin_pad(" ops: 'z'/'w'/'f' rebin the cursor item , 'm' re-folds the "
              "whole floor",
              out);
  slotbin_pad(" " + slotbin_digest(st, v), out);
  while (out.size() < slotbin_frame_bytes)
    slotbin_pad("", out);
  out.resize(slotbin_frame_bytes);
}

} // namespace slotbin_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_slotbin_app() noexcept {
  slotbin_detail::slotbin_state_t st{};
  slotbin_detail::slotbin_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      slotbin_detail::slotbin_apply_key(st, key);
    ++st.tick;
    slotbin_detail::slotbin_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "SLOTBIN closed -- the floor keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace slotbin_detail {

inline bool slotbin_audit_frames(const std::string &frames,
                                 uintlen_t expect_count,
                                 const char *&why) noexcept {
  why = "";
  if (frames.size() % slotbin_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / slotbin_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * slotbin_frame_bytes, slotbin_frame_bytes);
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

inline std::string slotbin_last_digest(const std::string &frames) noexcept {
  if (frames.size() < slotbin_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - slotbin_frame_bytes, slotbin_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t slotbin_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent fold oracle : a stable sort + a hand-rolled run walk ,
// no shared code with the lib ' s calculate_equal_expression_gropus .
// answers the member vector and the per-bin BEGINs ( the same CSR ) .
struct slotbin_oracle_t {
  std::vector<uintlen_t> members{};
  std::vector<uintlen_t> begins{};
};

inline slotbin_oracle_t
slotbin_oracle_fold(uintlen_t count, uintlen_t mode,
                    const std::vector<uintlen_t> &zone,
                    const std::vector<uintlen_t> &weight,
                    const std::vector<uintlen_t> &fragile) noexcept {
  slotbin_oracle_t res{};
  res.members.resize(count);
  for (uintlen_t idx = 0; idx < count; ++idx)
    res.members[idx] = idx;
  auto key_rank = [&](uintlen_t item) noexcept {
    uintlen_t rank = 0;
    if (mode == 0)
      rank = zone[item] * uintlen_t(8) + weight[item];
    else if (mode == 1)
      rank = weight[item] * uintlen_t(8) + zone[item];
    else if (mode == 2)
      rank = zone[item];
    else
      rank = fragile[item] * uintlen_t(4) + zone[item];
    return rank;
  };
  std::stable_sort(res.members.begin(), res.members.end(),
                   [&](uintlen_t lhs, uintlen_t rhs) noexcept {
                     return key_rank(lhs) < key_rank(rhs);
                   });
  res.begins.clear();
  for (uintlen_t idx = 0; idx < count; ++idx) {
    if (!idx || key_rank(res.members[idx]) != key_rank(res.members[idx - 1]))
      res.begins.push_back(idx);
  }
  return res;
}

// the independent replay model : mirrors the app 's state machine but
// folds with the stable-sort oracle above .
struct slotbin_model_t {
  std::array<uintlen_t, slotbin_items> zone{};
  std::array<uintlen_t, slotbin_items> weight{};
  std::array<uintlen_t, slotbin_items> fragile{};
  uintlen_t cursor{0};
  uintlen_t mode{0};

  void load() {
    for (uintlen_t item = 0; item < slotbin_items; ++item) {
      zone[item] = slotbin_open_zone[item];
      weight[item] = slotbin_open_weight[item];
      fragile[item] = slotbin_open_fragile[item];
    }
    cursor = 0;
    mode = 0;
  }
  void key(char k) {
    if (k == 'j') {
      cursor = (cursor + uintlen_t(1)) % slotbin_items;
      return;
    }
    if (k == 'k') {
      cursor = (cursor + slotbin_items - uintlen_t(1)) % slotbin_items;
      return;
    }
    if (k == 'z') {
      zone[cursor] = (zone[cursor] + uintlen_t(1)) % uintlen_t(3);
      return;
    }
    if (k == 'w') {
      weight[cursor] = weight[cursor] % uintlen_t(3) + uintlen_t(1);
      return;
    }
    if (k == 'f') {
      fragile[cursor] = fragile[cursor] ? 0 : 1;
      return;
    }
    if (k == 'm') {
      mode = (mode + uintlen_t(1)) % slotbin_modes;
      return;
    }
    if (k == 'r') {
      load();
      return;
    }
  }
  std::string digest() const {
    std::vector<uintlen_t> zv, wv, fv;
    for (uintlen_t item = 0; item < slotbin_items; ++item) {
      zv.push_back(zone[item]);
      wv.push_back(weight[item]);
      fv.push_back(fragile[item]);
    }
    const slotbin_oracle_t o =
        slotbin_oracle_fold(slotbin_items, mode, zv, wv, fv);
    uintlen_t largest = 0;
    for (uintlen_t bin = 0; bin < o.begins.size(); ++bin) {
      const uintlen_t end = bin + uintlen_t(1) < o.begins.size()
                                ? o.begins[bin + uintlen_t(1)]
                                : uintlen_t(o.members.size());
      if (end - o.begins[bin] > largest)
        largest = end - o.begins[bin];
    }
    uintlen_t checksum = 0;
    for (uintlen_t pos = 0; pos < o.members.size(); ++pos)
      checksum += (o.members[pos] + uintlen_t(1)) * (pos + uintlen_t(1));
    std::string out = "[D] g";
    out += std::to_string(unsigned(o.begins.size()));
    out += " l";
    out += std::to_string(unsigned(largest));
    out += " x";
    out += std::to_string(unsigned(checksum));
    out += " k";
    out += std::to_string(unsigned(cursor));
    out += " m";
    out += std::to_string(unsigned(mode));
    return out;
  }
};

} // namespace slotbin_detail

// >= 1000 deterministic seeded checks : the lib fold vs the stable-sort
// oracle over random shelves and modes ( with the degenerate shapes ) ,
// plus random key scripts replayed through the real app and the model .
inline int run_slotbin_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace slotbin_detail;
  uint64_t state = seed ? seed : 0x736c6f743148ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 300;
  // arm A : random shelves -- the lib fold vs the stable-sort oracle
  for (uintlen_t round = 0; round < rounds; ++round) {
    uintlen_t count = uintlen_t(slotbin_next(state) % 41u);
    if (round % 10u == 0u)
      count = round % 30u; // the degenerate shapes : 0 , 1 , 2 , ...
    const uintlen_t mode = uintlen_t(slotbin_next(state) % slotbin_modes);
    std::vector<uintlen_t> zone(count), weight(count), fragile(count);
    for (uintlen_t item = 0; item < count; ++item) {
      zone[item] = uintlen_t(slotbin_next(state) % 3u);
      weight[item] = uintlen_t(slotbin_next(state) % 4u);
      fragile[item] = uintlen_t(slotbin_next(state) % 2u);
    }
    auto folded = calculate_equal_expression_gropus(
        count, [&](uintlen_t lhs, uintlen_t rhs) noexcept {
          if (mode == 0) {
            if (zone[lhs] != zone[rhs])
              return zone[lhs] < zone[rhs] ? std::strong_ordering::less
                                           : std::strong_ordering::greater;
            if (weight[lhs] != weight[rhs])
              return weight[lhs] < weight[rhs] ? std::strong_ordering::less
                                               : std::strong_ordering::greater;
            return std::strong_ordering::equivalent;
          }
          if (mode == 1) {
            if (weight[lhs] != weight[rhs])
              return weight[lhs] < weight[rhs] ? std::strong_ordering::less
                                               : std::strong_ordering::greater;
            if (zone[lhs] != zone[rhs])
              return zone[lhs] < zone[rhs] ? std::strong_ordering::less
                                           : std::strong_ordering::greater;
            return std::strong_ordering::equivalent;
          }
          if (mode == 2) {
            if (zone[lhs] != zone[rhs])
              return zone[lhs] < zone[rhs] ? std::strong_ordering::less
                                           : std::strong_ordering::greater;
            return std::strong_ordering::equivalent;
          }
          if (fragile[lhs] != fragile[rhs])
            return fragile[lhs] < fragile[rhs] ? std::strong_ordering::less
                                               : std::strong_ordering::greater;
          if (zone[lhs] != zone[rhs])
            return zone[lhs] < zone[rhs] ? std::strong_ordering::less
                                         : std::strong_ordering::greater;
          return std::strong_ordering::equivalent;
        });
    const slotbin_oracle_t got =
        slotbin_oracle_fold(count, mode, zone, weight, fragile);
    ++checks;
    if (folded.edges != got.members)
      ++fails;
    ++checks;
    if (folded.nodes_index != got.begins)
      ++fails;
    ++checks;
    if (uintlen_t(folded.edges.size()) != count ||
        uintlen_t(folded.nodes_index.size()) > count)
      ++fails;
    // the members ascending inside every row
    bool ascending = true;
    for (uintlen_t bin = 0; bin + uintlen_t(1) < folded.nodes_index.size();
         ++bin)
      if (folded.nodes_index[bin] > folded.nodes_index[bin + uintlen_t(1)])
        ascending = false;
    ++checks;
    if (!ascending)
      ++fails;
  }
  // arm B : random key scripts through the real app vs the model
  const std::string key_bag = "jkwzfmr";
  for (uintlen_t round = 0; round < rounds; ++round) {
    slotbin_model_t model;
    model.load();
    std::string script;
    const uintlen_t len = uintlen_t(6 + slotbin_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(slotbin_next(state) % key_bag.size())];
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.key(k);
    ++checks;
    if (slotbin_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!slotbin_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("slotbin self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

// 20+ hand-pinned deterministic facts : the lib fold 's answers , the
// input-driven transitions , the frame discipline .
inline bool run_slotbin_facts() noexcept {
  using namespace slotbin_detail;
  int total = 0;
  int failed = 0;
  auto fact = [&](bool ok, const char *desc) {
    ++total;
    failed += !ok;
    std::printf("slotbin: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  };

  // the opening shelf under the fold
  {
    slotbin_state_t st;
    slotbin_load(st);
    slotbin_view_t v;
    slotbin_recompute(st, v);
    fact(v.bins == 9 && v.largest == 2 && v.begins.size() == 9 &&
             v.members.size() == 16,
         "the opening shelf folds into 9 bins , the largest holding 2");
    std::string roster;
    for (uintlen_t bin = 0; bin < v.bins; ++bin) {
      roster += slotbin_bin_label(st, bin, v);
      roster += ":";
      const uintlen_t end = bin + uintlen_t(1) < v.bins
                                ? v.begins[bin + uintlen_t(1)]
                                : uintlen_t(v.members.size());
      for (uintlen_t idx = v.begins[bin]; idx < end; ++idx)
        roster += "i" + std::to_string(unsigned(v.members[idx]));
      if (bin + uintlen_t(1) < v.bins)
        roster += " ";
    }
    fact(roster == "A1:i0i15 A2:i1i11 A3:i8i12 B1:i2i9 B2:i3i13 B3:i4 C1:i5i10 "
                   "C2:i6 C3:i7i14",
         "the opening roster reads bin by bin , members ascending");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "", 1, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l2 x1215 k0 m0",
         "the opening digest : 9 bins , 2-largest , checksum 1215");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "j", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l2 x1215 k1 m0",
         "a single 'j' : the cursor walks to i1 , the fold holds");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "z", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l3 x1168 k0 m0",
         "a single 'z' : i0 rebins to zone B and joins the B1 bin ( l3 )");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "w", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l3 x1200 k0 m0",
         "a single 'w' : i0 takes weight class 2 and merges with i1/i11");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "f", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l2 x1215 k0 m0",
         "a single 'f' : mode 0 ignores fragile , the fold holds");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "m", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l2 x1248 k0 m1",
         "a single 'm' : the weight-first mode re-folds the same shelf");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mm", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g3 l6 x1273 k0 m2",
         "two 'm' : the zone-only mode folds the shelf into 3 bins ( l6 )");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mmm", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g6 l4 x1246 k0 m3",
         "three 'm' : the fragile-apart mode folds 6 bins");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "mmmm", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l2 x1215 k0 m0",
         "four 'm' : the mode wheel wraps back to the opening fold");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jjjjjjjjjjjjjjjjjjjjk", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l2 x1215 k3 m0",
         "twenty 'j' and a 'k' : the cursor lands on i3");
  }
  {
    // the rebin chain : move i0 all the way to zone C weight 3
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "zzwww", 0, frames);
    fact(slotbin_last_digest(frames) == "[D] g9 l3 x1137 k0 m0",
         "'zzwww' : i0 lands in C3 beside i7 and i14 ( l3 )");
  }
  {
    // the reset key
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "zzwwwmmm", 0, frames);
    std::string frames2;
    tui_host_t::run_scripted(app, "r", 0, frames2);
    fact(slotbin_last_digest(frames2) == "[D] g9 l2 x1215 k0 m0",
         "'r' after eight actions restores the opening fold");
  }
  {
    // the oracle agrees with the lib on the opening shelf and a scripted one
    slotbin_model_t model;
    model.load();
    fact(model.digest() == "[D] g9 l2 x1215 k0 m0",
         "the independent stable-sort fold answers the opening 9/2/1215");
    tui_app_t app = make_slotbin_app();
    std::string frames;
    tui_host_t::run_scripted(app, "jzwmfkm", 0, frames);
    slotbin_model_t model2;
    model2.load();
    model2.key('j');
    model2.key('z');
    model2.key('w');
    model2.key('m');
    model2.key('f');
    model2.key('k');
    model2.key('m');
    fact(slotbin_last_digest(frames) == model2.digest(),
         "the oracle model reproduces the scripted digest");
  }
  {
    // the lib 's direct contract on degenerate domains
    auto all_same = calculate_equal_expression_gropus(
        uintlen_t(5), [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    fact(all_same.nodes_index.size() == 1 && all_same.edges.size() == 5 &&
             all_same.edges[0] == 0 && all_same.edges[4] == 4,
         "the all-equivalent fold of 5 answers ONE row , members ascending");
    auto lone = calculate_equal_expression_gropus(
        uintlen_t(1), [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    fact(lone.nodes_index.size() == 1 && lone.edges.size() == 1,
         "the lone-expression fold answers one row of one member");
    auto none = calculate_equal_expression_gropus(
        uintlen_t(0), [](uintlen_t, uintlen_t) noexcept {
          return std::strong_ordering::equivalent;
        });
    fact(none.nodes_index.empty() && none.edges.empty(),
         "the empty domain answers the empty fold ( no row , no member )");
    auto all_distinct = calculate_equal_expression_gropus(
        uintlen_t(4), [](uintlen_t lhs, uintlen_t rhs) noexcept {
          return lhs < rhs ? std::strong_ordering::less
                           : (lhs > rhs ? std::strong_ordering::greater
                                        : std::strong_ordering::equivalent);
        });
    fact(all_distinct.nodes_index.size() == 4 && all_distinct.edges.size() == 4,
         "the all-distinct fold answers n rows of one member each");
  }
  {
    // three DIFFERENT scripts render DIFFERENT frames
    tui_app_t app_a = make_slotbin_app();
    tui_app_t app_b = make_slotbin_app();
    tui_app_t app_c = make_slotbin_app();
    std::string fa, fb, fc;
    tui_host_t::run_scripted(app_a, "z", 2, fa);
    tui_host_t::run_scripted(app_b, "m", 2, fb);
    tui_host_t::run_scripted(app_c, "w", 2, fc);
    fact(fa != fb && fb != fc && fa != fc,
         "scripts z / m / w render three different frame streams");
    tui_app_t app_d = make_slotbin_app();
    tui_app_t app_e = make_slotbin_app();
    std::string fd, fe;
    tui_host_t::run_scripted(app_d, "f", 2, fd);
    tui_host_t::run_scripted(app_e, "j", 2, fe);
    fact(fd != fe, "script f vs script j differ ( flag vs cursor )");
    tui_app_t app_f = make_slotbin_app();
    tui_app_t app_g = make_slotbin_app();
    std::string ff, fg;
    tui_host_t::run_scripted(app_f, "k", 2, ff);
    tui_host_t::run_scripted(app_g, "mmmmmmm", 2, fg);
    fact(ff != fg, "script k vs script mmmmmmm differ ( cursor vs modes )");
  }
  {
    // determinism : the same script twice renders byte-identical frames
    tui_app_t app_a = make_slotbin_app();
    tui_app_t app_b = make_slotbin_app();
    std::string frames_a, frames_b;
    tui_host_t::run_scripted(app_a, "zwmfjkm", 4, frames_a);
    tui_host_t::run_scripted(app_b, "zwmfjkm", 4, frames_b);
    fact(frames_a == frames_b,
         "the same script twice renders byte-identical frame streams");
    const char *why = "";
    fact(slotbin_audit_frames(frames_a, 11, why),
         "the 11-frame stream audits clean (24x80 , CSI-clean , prefix)");
  }
  {
    // the idle frames : empty input still renders a settled frame
    tui_app_t app = make_slotbin_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
    fact(steps == 5 && frames.size() == 5 * slotbin_frame_bytes,
         "an empty script with settle 5 renders 5 idle frames");
    const std::string first = frames.substr(0, slotbin_frame_bytes);
    fact(first != frames.substr(3 * slotbin_frame_bytes) &&
             slotbin_last_digest(frames) == slotbin_last_digest(first),
         "idle frames animate ( the pulse turns ) but the digest holds");
  }
  {
    // the end-to-end piped face : the capture ends in the goodbye frame
    tui_host_t host_a;
    tui_app_t app = make_slotbin_app();
    std::string capture;
    host_a.run_piped(app, "mq", 2, capture);
    const bool whole = capture.size() >= slotbin_frame_bytes;
    fact(whole && capture.substr(capture.size() - slotbin_frame_bytes)
                          .compare(0, 7, "\x1b[2J\x1b[H") == 0,
         "the piped capture ends in a whole frame ( both queues live )");
    const std::string tail =
        whole ? capture.substr(capture.size() - slotbin_frame_bytes)
              : std::string();
    fact(whole && tail.find("SLOTBIN closed") != std::string::npos,
         "the piped capture ends in the SLOTBIN goodbye frame");
    fact(whole &&
             tail.find("mode 1 : bin by weight then zone") != std::string::npos,
         "the piped 'm' ride shows the weight-first mode line");
  }
  {
    tui_app_t app = make_slotbin_app();
    std::string frames;
    const uintlen_t steps = tui_host_t::run_scripted(app, "zq", 0, frames);
    fact(steps == 1,
         "'q' quits on the first step ( the goodbye frame is the last )");
  }
  std::printf("slotbin: %d facts, %d failed\n", total, failed);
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
inline int run_test_graph_users_tui_inter_agent_h_usage_slotbin(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_slotbin_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_h_slotbin_FILE_
