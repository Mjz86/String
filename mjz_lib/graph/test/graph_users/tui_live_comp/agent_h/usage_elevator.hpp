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
// usage_elevator.hpp -- THE BRIDGEHOUSE ELEVATOR : exhibit 2 of the museum
// of small machines , a relay brain driving a six-floor car with the SCAN
// shuttle policy -- the hall-call keys mutate the call lattice , the brain
// routes the car , the shaft renders the effect ( the cause-and-effect law ) .
#ifndef MJZ_TUI_LIVE_agent_h_elevator_FILE_
#define MJZ_TUI_LIVE_agent_h_elevator_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr int el_floors = 6;
inline constexpr int el_cap = 4;
inline constexpr int el_door_ticks = 2;

struct el_state_t {
  int car{0};
  int dir{};
  int door{};
  std::vector<int> car_dests{};
  std::vector<int> hall[el_floors]{};
  uint64_t tick{};
  uint64_t served{};
  uint64_t boarded{};
  bool paused{};
  bool quit{};
  uint64_t lcg{0x2545f4914f6dd7c1ull};
  std::string ev[6]{};
  uintlen_t ev_n{};
  int board_log[32]{};
  uintlen_t board_n{};
};

inline uint64_t el_next_(el_state_t &st) noexcept {
  st.lcg = st.lcg * 6364136223846793005ull + 1442695040888963407ull;
  return st.lcg >> 33;
}

inline void el_event_(el_state_t &st, const std::string &msg) noexcept {
  st.ev[st.ev_n % 6] = msg;
  ++st.ev_n;
}

inline std::string el_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
  return std::string(buf);
}

inline uintlen_t el_calls_at_(const el_state_t &st, int f) noexcept {
  uintlen_t n = st.hall[f].size();
  for (const int d : st.car_dests)
    n += uintlen_t(d == f);
  return n;
}

inline bool el_stop_here_(const el_state_t &st) noexcept {
  bool stop = false;
  for (const int d : st.car_dests)
    if (d == st.car)
      stop = true;
  if (!st.hall[st.car].empty() && int(st.car_dests.size()) < el_cap)
    stop = true;
  return stop;
}

// the relay brain : SCAN -- sweep the calls in the running direction , then
// reverse like a loom shuttle ; stop , open the doors , board and deliver .
inline void el_work_(el_state_t &st) noexcept {
  if (st.door > 0) {
    --st.door;
    return;
  }
  if (el_stop_here_(st)) {
    st.door = el_door_ticks;
    uintlen_t dropped{};
    size_t w{};
    for (size_t i = 0; i < st.car_dests.size(); ++i) {
      if (st.car_dests[i] == st.car)
        ++dropped;
      else
        st.car_dests[w++] = st.car_dests[i];
    }
    st.car_dests.resize(w);
    st.served += dropped;
    if (dropped)
      el_event_(st, "t" + el_num_(st.tick) + " DROP@" +
                        el_num_(uintlen_t(st.car)) + " x" + el_num_(dropped));
    uintlen_t boarded{};
    while (!st.hall[st.car].empty() && int(st.car_dests.size()) < el_cap) {
      st.car_dests.push_back(st.hall[st.car].front());
      st.hall[st.car].erase(st.hall[st.car].begin());
      ++boarded;
    }
    st.boarded += boarded;
    if (boarded) {
      if (st.board_n < 32)
        st.board_log[st.board_n++] = st.car;
      el_event_(st, "t" + el_num_(st.tick) + " STOP@" +
                        el_num_(uintlen_t(st.car)) +
                        " BOARD:" + el_num_(boarded));
    }
    return;
  }
  bool any = !st.car_dests.empty();
  for (int f = 0; f < el_floors; ++f)
    any = any || !st.hall[f].empty();
  if (!any) {
    st.dir = 0;
    return;
  }
  if (st.dir == 0) {
    // aboard first : the car serves its riders , then hunts the halls .
    int bf = -1, bd = 99;
    if (!st.car_dests.empty()) {
      for (const int d : st.car_dests) {
        const int dd = (d > st.car ? d - st.car : st.car - d);
        if (dd < bd || (dd == bd && d > bf)) {
          bd = dd;
          bf = d;
        }
      }
    } else {
      for (int f = 0; f < el_floors; ++f) {
        if (st.hall[f].empty())
          continue;
        const int d = (f > st.car ? f - st.car : st.car - f);
        if (d < bd || (d == bd && f > bf)) {
          bd = d;
          bf = f;
        }
      }
    }
    if (bf == st.car || bf < 0)
      return; // the net : a full car held at a called floor
    st.dir = (bf > st.car) ? 1 : -1;
  }
  bool ahead = false;
  for (int f = 0; f < el_floors; ++f)
    if ((f - st.car) * st.dir > 0 && el_calls_at_(st, f) > 0)
      ahead = true;
  if (ahead) {
    st.car += st.dir;
    return;
  }
  el_event_(st, "t" + el_num_(st.tick) + " REVERSE the shuttle flips");
  st.dir = -st.dir;
}

inline void el_tick_(el_state_t &st) noexcept {
  ++st.tick;
  if (!st.paused)
    el_work_(st);
}

inline void el_key_(el_state_t &st, char k) noexcept {
  if (k >= '0' && k <= char('0' + el_floors - 1)) {
    const int f = int(k - '0');
    int dest = int(el_next_(st) % uint64_t(el_floors));
    if (dest == f)
      dest = (f + 1) % el_floors;
    st.hall[f].push_back(dest);
    el_event_(st, "t" + el_num_(st.tick) + " CALL@" + el_num_(uintlen_t(f)) +
                      " ->" + el_num_(uintlen_t(dest)));
    return;
  }
  switch (k) {
  case 'p':
    st.paused = !st.paused;
    el_event_(st, st.paused ? "the brain is PAUSED" : "the brain RESUMES");
    return;
  case 'x':
    for (int f = 0; f < el_floors; ++f)
      st.hall[f].clear();
    st.car_dests.clear();
    el_event_(st, "t" + el_num_(st.tick) + " DRILL : the hall empties");
    return;
  case ' ':
    if (st.paused)
      el_work_(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    return;
  }
}

// ------------------------------------------------------------- the lattice
inline constexpr uintlen_t el_parts = 10;

inline std::vector<std::vector<uintlen_t>> el_rows_() noexcept {
  return {{}, {0}, {1}, {1}, {2}, {3}, {5, 2}, {}, {6}, {1, 2}};
}

inline std::array<const char *, el_parts> el_names_() noexcept {
  return {"HALL_BTN the fire",    "FLOOR_CMP rail",     "DIR_CMP rail chain",
          "UP_RELAY adding gate", "DOWN_RELAY chooser", "MOTOR gear",
          "DOOR_RELAY gate",      "DEAD wire ( dead )", "BRAKE iron spring",
          "CAR_TAPE the tally"};
}

using el_draft_t = def_linear_analysis_result_t<version_t{}>;
using el_def_t = el_draft_t::def_t;
using el_op_t = el_draft_t::op_flag_e;

inline std::vector<el_def_t> el_seeds_() noexcept {
  return {
      el_def_t::make_impure(),
      el_def_t::make_value_alias(0),
      el_def_t::make_value_alias(1),
      el_def_t::make_def(el_def_t::invalid_target, el_op_t::args_only_added_op),
      el_def_t::make_def(el_def_t::invalid_target, el_op_t::select_merge_op),
      el_def_t::make_def(el_def_t::invalid_target,
                         el_op_t::args_mult_by_consts_op),
      el_def_t::make_def(el_def_t::invalid_target, el_op_t::args_only_added_op),
      el_def_t::make_uninitialized(),
      el_def_t::make_def(el_def_t::invalid_target, el_op_t::mul_by_nonconst_op),
      el_def_t::make_def(el_def_t::invalid_target, el_op_t::select_merge_op),
  };
}

inline el_draft_t el_light_() noexcept {
  return el_draft_t::make(make_basic_forest<version_t{}>(el_rows_()),
                          el_seeds_());
}

inline const char *el_op_name_(uintlen_t op) noexcept {
  static constexpr const char *const names[8] = {
      "CONST", "ADD", "MULC", "LIN", "ALIAS", "SELECT", "POLY", "PURE"};
  return names[op & 7];
}

inline void el_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("elevator: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

// the brute : a hand-cranked replay of the same SCAN policy on flat arrays .
struct el_brute_t_ {
  int hall[el_floors][8]{};
  int hn[el_floors]{};
  int carg[8]{};
  int cn{};
  int car{}, dir{}, door{};
  uint64_t tick{}, served{}, boarded{};
  int blog[32]{};
  uintlen_t bn{};

  void load(const el_state_t &st) noexcept {
    for (int f = 0; f < el_floors; ++f) {
      hn[f] = int(st.hall[f].size());
      for (size_t i = 0; i < st.hall[f].size(); ++i)
        hall[f][i] = st.hall[f][i];
    }
    cn = int(st.car_dests.size());
    for (int i = 0; i < cn; ++i)
      carg[i] = st.car_dests[size_t(i)];
    car = st.car;
    dir = st.dir;
    door = st.door;
    tick = st.tick;
    served = st.served;
    boarded = st.boarded;
    bn = 0;
  }

  int calls(int f) const noexcept {
    int n = hn[f];
    for (int i = 0; i < cn; ++i)
      n += (carg[i] == f) ? 1 : 0;
    return n;
  }

  void step() noexcept {
    tick++;
    if (door > 0) {
      door--;
      return;
    }
    bool stop = false;
    for (int i = 0; i < cn; ++i)
      if (carg[i] == car)
        stop = true;
    if (hn[car] > 0 && cn < el_cap)
      stop = true;
    if (stop) {
      door = el_door_ticks;
      int w = 0, dropped = 0;
      for (int i = 0; i < cn; ++i) {
        if (carg[i] == car)
          dropped++;
        else
          carg[w++] = carg[i];
      }
      cn = w;
      served += uint64_t(dropped);
      int bcount = 0;
      while (hn[car] > 0 && cn < el_cap) {
        carg[cn++] = hall[car][0];
        for (int j = 0; j + 1 < hn[car]; ++j)
          hall[car][j] = hall[car][j + 1];
        hn[car]--;
        bcount++;
      }
      boarded += uint64_t(bcount);
      if (bcount && bn < 32)
        blog[bn++] = car;
      return;
    }
    bool any = cn > 0;
    for (int f = 0; f < el_floors; ++f)
      any = any || (hn[f] > 0);
    if (!any) {
      dir = 0;
      return;
    }
    if (dir == 0) {
      // aboard first , then the halls ( the mirror of the engine ) .
      int bf = -1, bd = 99;
      if (cn > 0) {
        for (int i = 0; i < cn; ++i) {
          int d = carg[i] - car;
          if (d < 0)
            d = -d;
          if (d < bd || (d == bd && carg[i] > bf)) {
            bd = d;
            bf = carg[i];
          }
        }
      } else {
        for (int f = 0; f < el_floors; ++f) {
          if (hn[f] == 0)
            continue;
          int d = f - car;
          if (d < 0)
            d = -d;
          if (d < bd || (d == bd && f > bf)) {
            bd = d;
            bf = f;
          }
        }
      }
      if (bf == car || bf < 0)
        return;
      dir = (bf > car) ? 1 : -1;
    }
    bool ahead = false;
    for (int f = 0; f < el_floors; ++f)
      if ((f - car) * dir > 0 && calls(f) > 0)
        ahead = true;
    if (ahead) {
      car += dir;
      return;
    }
    dir = -dir;
  }
};

// ------------------------------------------------------------- the frame
inline void el_frame_(const el_state_t &st, std::string &out) noexcept {
  std::string rows[24];
  rows[0] = "THE BRIDGEHOUSE ELEVATOR -- exhibit 2 of the small machines";
  rows[1] =
      "keys: 0-5 hall call  p pause  x clear  sp crank ( paused )  q quit";
  {
    std::string s = "tick ";
    s += el_num_(st.tick);
    s += "  car F";
    s += el_num_(uintlen_t(st.car));
    s += "  dir ";
    s += st.dir > 0 ? "UP" : st.dir < 0 ? "DOWN" : "IDLE";
    s += "  door ";
    s += st.door > 0 ? "OPEN " : "SHUT";
    s += " served ";
    s += el_num_(st.served);
    s += "  aboard ";
    s += el_num_(st.car_dests.size());
    uintlen_t waiting{};
    for (int f = 0; f < el_floors; ++f)
      waiting += st.hall[f].size();
    s += "  waiting ";
    s += el_num_(waiting);
    s += st.paused ? "  [PAUSED]" : "  [RUNNING]";
    rows[2] = s;
  }
  rows[3] = "+------ THE SHAFT ( 6 floors , the car of four ) ------";
  for (int i = 0; i < el_floors; ++i) {
    const int f = el_floors - 1 - i;
    std::string ln = " F";
    ln += el_num_(uintlen_t(f));
    ln += " |";
    const uintlen_t hn = st.hall[f].size();
    for (uintlen_t p = 0; p < 8; ++p)
      ln += (p < hn) ? 'o' : '.';
    ln += "  ";
    if (st.car == f) {
      ln += "[";
      for (uintlen_t p = 0; p < uintlen_t(el_cap); ++p)
        ln += (p < st.car_dests.size()) ? '#' : ' ';
      ln += "]";
      if (st.dir > 0)
        ln += " ^";
      else if (st.dir < 0)
        ln += " v";
    } else {
      ln += "    ";
    }
    rows[4 + i] = ln;
  }
  rows[10] = "+------ THE RELAY LADDER ( def-use words ) ------";
  const el_draft_t r = el_light_();
  {
    uintlen_t waiting{};
    for (int f = 0; f < el_floors; ++f)
      waiting += st.hall[f].size();
    const char *relays[6] = {"HALL_BTN the fire", "FLOOR_CMP rail",
                             "UP_RELAY add gate", "DOWN_RELAY chooser",
                             "MOTOR gear",        "DOOR_RELAY gate"};
    const uintlen_t idxs[6] = {0, 1, 3, 4, 5, 6};
    const bool live[6] = {
        waiting > 0, true, st.dir > 0, st.dir < 0, !st.paused && st.dir != 0,
        st.door > 0};
    for (uintlen_t k = 0; k < 6; ++k) {
      std::string ln = " ";
      ln += relays[k];
      while (ln.size() < 24)
        ln += ' ';
      const el_def_t w = r.analysis_of_def[idxs[k]];
      std::string word;
      if (w.is_uninitialized())
        word = "UNINIT";
      else if (w.is_impure())
        word = "fire";
      else {
        word = el_op_name_(uintlen_t(w.op()));
        if (w.is_alias() && w.has_target())
          word += "->d" + el_num_(w.target());
        else if (w.has_target())
          word += " in d" + el_num_(w.target());
      }
      while (word.size() < 14)
        word += ' ';
      ln += "[";
      ln += word;
      ln += "] live:";
      ln += live[k] ? "ON " : "-- ";
      ln += live[k] ? "latched" : "quiet";
      rows[11 + k] = ln;
    }
  }
  rows[17] = "+------ THE BRAIN 'S LOG ------";
  for (uintlen_t k = 0; k < 3; ++k) {
    const uintlen_t back = st.ev_n - 1 - k;
    std::string ln = "  ";
    ln +=
        (st.ev_n > k) ? st.ev[back % 6] : std::string("( the hall is quiet )");
    rows[18 + k] = ln;
  }
  rows[21] = "the brain is SCAN : it sweeps up then down , like a loom shuttle";
  rows[22] = "the lattice : sweep == oracle == brute ( one image , pinned )";
  rows[23] = "plaque 2 : THE BRIDGEHOUSE ELEVATOR -- [ tick " +
             el_num_(st.tick) + " ]";

  out = "\x1b[2J";
  for (const auto &raw : rows) {
    std::string ln = raw;
    if (ln.size() >= 80)
      ln.resize(80);
    else
      ln.append(80 - ln.size(), ' ');
    out += ln;
    out += '\n';
  }
}

inline tui_app_t make_elevator_app() noexcept {
  auto st = std::make_shared<el_state_t>();
  st->hall[5].push_back(0);
  st->hall[1].push_back(4);
  tui_app_t app{};
  app.step = [st](std::string &io) -> bool {
    const std::string chunk = io;
    for (const char c : chunk)
      el_key_(*st, c);
    el_tick_(*st);
    io.clear();
    el_frame_(*st, io);
    return !st->quit;
  };
  return app;
}

inline int run_elevator() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const el_draft_t r = el_light_();

  // the lattice : the join is a true join .
  {
    uintlen_t bad = 0;
    for (uintlen_t a = 0; a < 8; ++a)
      for (uintlen_t b = 0; b < 8; ++b)
        for (uintlen_t c = 0; c < 8; ++c) {
          const el_op_t ab = el_def_t::join_op(el_op_t(a), el_op_t(b));
          const el_op_t bc = el_def_t::join_op(el_op_t(b), el_op_t(c));
          if (el_def_t::join_op(ab, el_op_t(c)) !=
              el_def_t::join_op(el_op_t(a), bc))
            ++bad;
        }
    el_fact_("the lattice join is associative over all 512 triples", bad == 0,
             pass, fail);
  }

  // the ladder : pure copies retarget to the hall button through the chain .
  el_fact_("FLOOR_CMP rides the fire ( alias word , target the fire )",
           r.analysis_of_def[1].is_alias() &&
               r.analysis_of_def[1].target() == 0,
           pass, fail);
  el_fact_("DIR_CMP retargets through FLOOR_CMP to the ROOTED fire",
           r.analysis_of_def[2].is_alias() &&
               r.analysis_of_def[2].target() == 0 && r.get_def_alias(2) == 0,
           pass, fail);
  el_fact_("UP_RELAY keeps its ADD word ( calls pile additively )",
           r.analysis_of_def[3].op() == el_op_t::args_only_added_op, pass,
           fail);
  el_fact_("DOWN_RELAY keeps its SELECT word ( the direction chooses )",
           r.analysis_of_def[4].op() == el_op_t::select_merge_op, pass, fail);
  el_fact_("MOTOR stays MUL-in-UP_RELAY ( the arg RIDES the target )",
           r.analysis_of_def[5].op() == el_op_t::args_mult_by_consts_op &&
               r.analysis_of_def[5].target() == 3,
           pass, fail);
  el_fact_("DOOR_RELAY folds ADD x MULC into the LINEAR word",
           r.analysis_of_def[6].op() == el_op_t::linear_transformation_op, pass,
           fail);
  el_fact_("the DEAD wire answers the UNINIT barrier ( the museum 's cut )",
           r.analysis_of_def[7].is_uninitialized(), pass, fail);
  el_fact_("BRAKE keeps its POLY word over the linear run",
           r.analysis_of_def[8].op() == el_op_t::mul_by_nonconst_op &&
               r.analysis_of_def[8].target() == 6,
           pass, fail);
  el_fact_("CAR_TAPE over two rails keeps its SELECT word",
           r.analysis_of_def[9].op() == el_op_t::select_merge_op, pass, fail);
  el_fact_("the fire and the dead wire : ten parts carry the count",
           r.total_nonconst_count == 10, pass, fail);

  {
    const auto args = make_basic_forest<version_t{}>(el_rows_());
    el_fact_("the criterion : make == make_oracle on the whole ladder",
             el_draft_t::make_oracle(args, el_seeds_()).analysis_of_def ==
                 r.analysis_of_def,
             pass, fail);
    el_draft_t staged = el_draft_t::make_copy_targets(args, el_seeds_());
    const std::vector<el_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    el_draft_t staged2 = el_draft_t::make_copy_targets(args, el_seeds_());
    const uintlen_t oc = staged2.update_operation_oracle();
    uintlen_t diff = 0;
    for (uintlen_t d = 0; d < el_parts; ++d)
      diff += uintlen_t(staged.analysis_of_def[d].op() != pre[d].op());
    el_fact_("the counts : sweep == oracle == the re-dyed relays",
             sc == oc && sc == diff, pass, fail);
    el_draft_t again = r;
    el_fact_("the valves : a second pass over the lit ladder moves nothing",
             !again.update_operations() && !again.update_operation_oracle(),
             pass, fail);
  }

  // the brain : SCAN serves 3 then 5 then reverses to 1 .
  {
    el_state_t st{};
    st.car = 2;
    st.hall[3].push_back(0);
    st.hall[5].push_back(0);
    st.hall[1].push_back(4);
    for (uintlen_t i = 0; i < 60; ++i)
      el_tick_(st);
    const bool order = st.board_n >= 3 && st.board_log[0] == 3 &&
                       st.board_log[1] == 5 && st.board_log[2] == 1;
    bool quiet = true;
    for (int f = 0; f < el_floors; ++f)
      quiet = quiet && st.hall[f].empty();
    el_fact_("SCAN from F2 : boards at 3 , 5 , then reverses to 1",
             order && quiet && st.car_dests.empty() && st.served == 3, pass,
             fail);
  }
  // the capacity : six waiting , four board , the rest ride the next sweep .
  {
    el_state_t st{};
    const int dests[6] = {0, 1, 5, 4, 3, 0};
    for (const int d : dests)
      st.hall[2].push_back(d);
    for (uintlen_t i = 0; i < 120; ++i)
      el_tick_(st);
    bool quiet = true;
    for (int f = 0; f < el_floors; ++f)
      quiet = quiet && st.hall[f].empty();
    el_fact_("the car of four : six waiting ride in two sweeps , all served",
             st.board_n >= 2 && st.board_log[0] == 2 && st.served == 6 && quiet,
             pass, fail);
  }
  // the pause : frozen brain , the space bar cranks it by hand .
  {
    el_state_t st{};
    st.hall[5].push_back(0);
    st.paused = true;
    for (uintlen_t i = 0; i < 20; ++i)
      el_tick_(st);
    const int frozen = st.car;
    el_key_(st, ' ');
    el_fact_("paused : twenty ticks freeze the car , one crank moves it",
             frozen == 0 && st.car == 1 && st.tick == 20, pass, fail);
  }
  // the quit : 'q' ends the scripted run after the good steps .
  {
    tui_app_t app = make_elevator_app();
    std::string fr;
    const uintlen_t steps = tui_host_t::run_scripted(app, "0q", 0, fr);
    el_fact_("the q key quits the scripted face", steps == 1, pass, fail);
  }
  // the frames : 12 frames , 24 x 80 , CSI-clean , distinct , key-sensitive .
  {
    tui_app_t app = make_elevator_app();
    std::string fr;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "531245031245", 0, fr);
    bool dims = steps == 12 && fr.size() == 12 * 1948;
    bool csi = true, distinct = true;
    std::string seen[12];
    for (uintlen_t k = 0; k < 12 && dims; ++k) {
      const std::string f = fr.substr(k * 1948, 1948);
      if (f.compare(0, 4, "\x1b[2J") != 0)
        csi = false;
      uintlen_t nl = 0, esc = 0;
      for (char c : f) {
        nl += uintlen_t(c == '\n');
        esc += uintlen_t(c == '\x1b');
      }
      if (nl != 24 || esc != 1)
        csi = false;
      seen[k] = f;
      for (uintlen_t j = 0; j < k; ++j)
        if (seen[j] == f)
          distinct = false;
    }
    el_fact_("the 12 scripted frames are 24x80 CSI-clean and all distinct",
             dims && csi && distinct, pass, fail);
    tui_app_t app2 = make_elevator_app();
    std::string fr2;
    tui_host_t::run_scripted(app2, "111111111111", 0, fr2);
    el_fact_("a different key script streams a different frame reel", fr2 != fr,
             pass, fail);
    tui_app_t app3 = make_elevator_app();
    std::string fr3;
    tui_host_t::run_scripted(app3, "", 8, fr3);
    bool allmove = fr3.size() == 8 * 1948;
    for (uintlen_t k = 1; k < 8; ++k)
      if (fr3.substr(k * 1948, 1948) == fr3.substr((k - 1) * 1948, 1948))
        allmove = false;
    el_fact_("with no keys at all the pre-set calls keep the car moving",
             allmove, pass, fail);
  }
  // the piped smoke : the end-to-end face drains whole frames .
  {
    tui_app_t app = make_elevator_app();
    tui_host_t host{};
    std::string cap;
    host.run_piped(app, "35", 4, cap);
    el_fact_(
        "the piped face ( both queues , both threads ) drains whole frames",
        !cap.empty() && cap.size() % 1948 == 0 &&
            cap.compare(0, 4, "\x1b[2J") == 0,
        pass, fail);
  }

  // the self-fuzz : LCG halls , engine vs the hand-cranked brute replay .
  {
    std::uint64_t st64 = 0x85a308d3243f6a88ull;
    const auto nxt = [&st64]() noexcept {
      st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
      return st64 >> 33;
    };
    for (uintlen_t round = 0; round < 300; ++round) {
      el_state_t st{};
      const uintlen_t calls = 1 + uintlen_t(nxt() % 8);
      uintlen_t pax = 0;
      for (uintlen_t c = 0; c < calls; ++c) {
        const int f = int(nxt() % uint64_t(el_floors));
        int d = int(nxt() % uint64_t(el_floors));
        if (d == f)
          d = (f + 1) % el_floors;
        st.hall[f].push_back(d);
        ++pax;
      }
      el_brute_t_ br;
      br.load(st);
      bool same = true;
      bool inrange = true;
      for (uintlen_t t = 0; t < 200; ++t) {
        el_tick_(st);
        br.step();
        if (st.car != br.car || st.dir != br.dir || st.door != br.door ||
            st.served != br.served || st.boarded != br.boarded ||
            st.car_dests.size() != size_t(br.cn))
          same = false;
        if (st.car < 0 || st.car >= el_floors)
          inrange = false;
      }
      ++fz;
      if (!same)
        ++fz_fail;
      bool quiet = true;
      for (int f = 0; f < el_floors; ++f)
        quiet = quiet && st.hall[f].empty();
      if (st.car_dests.empty() != quiet)
        same = false;
      ++fz;
      if (!same || !inrange || st.served != pax)
        ++fz_fail;
      // the key path : digit keys add one rider each , engine == digit count .
      el_state_t st2{};
      std::string keys{};
      uintlen_t want[el_floors]{};
      for (uintlen_t i = 0; i < 24; ++i) {
        const char k = char('0' + int(nxt() % uint64_t(el_floors)));
        keys += k;
        ++want[int(k - '0')];
      }
      for (const char k : keys)
        el_key_(st2, k);
      bool halls = true;
      for (int f = 0; f < el_floors; ++f)
        halls = halls && st2.hall[f].size() == want[f];
      ++fz;
      if (!halls)
        ++fz_fail;
      // the log : brute board log == engine board log for the same hall .
      ++fz;
      if (st.board_n != br.bn)
        ++fz_fail;
      else {
        for (uintlen_t i = 0; i < st.board_n; ++i)
          if (st.board_log[i] != br.blog[i])
            ++fz_fail;
      }
    }
    std::printf("elevator: self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)fz, (unsigned long long)fz_fail);
    if (fz_fail)
      ++fail;
  }

  std::printf("elevator: %llu facts, %llu failed\n",
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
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
run_test_graph_users_tui_live_comp_agent_h_usage_elevator(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_elevator();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_h_elevator_FILE_
