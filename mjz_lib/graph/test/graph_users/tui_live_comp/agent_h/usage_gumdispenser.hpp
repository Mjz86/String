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
// usage_gumdispenser.hpp -- THE GUM DISPENSER : exhibit 4 of the museum of
// small machines , a brass vending automaton with three coin tubes and a
// greedy change-maker -- the coin keys mutate the credit and the tubes , the
// crank keys effect the vend , the flap shows the goods ( the law ) .
#ifndef MJZ_TUI_LIVE_agent_h_gumdispenser_FILE_
#define MJZ_TUI_LIVE_agent_h_gumdispenser_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr int vd_items = 4;
inline constexpr int vd_tubes = 3;
inline constexpr int vd_prices_[vd_items] = {15, 25, 40, 60};
inline constexpr const char *const vd_names_[vd_items] = {"GUM", "MINT",
                                                          "NUT BAR", "TOFFEE"};
inline constexpr int vd_coinval_[vd_tubes] = {5, 10, 25};
inline constexpr int vd_stock_[vd_tubes] = {8, 6, 4};

struct vd_state_t {
  int credit{};
  int bank[vd_tubes]{8, 6, 4};
  int sel{1};
  int flap[vd_items]{};
  uint64_t vends{};
  uint64_t clunks{};
  uint64_t coins_in{};
  uint64_t cents_in{};
  uint64_t cents_out{};
  uint64_t drained{};
  uint64_t refilled{};
  int iou{};
  int crank{};
  uint64_t tick{};
  bool quit{};
  uint64_t lcg{0x94d049bb133111ebull};
  char msg[64]{"the automaton waits for a coin"};
  int last_q{}, last_d{}, last_n{}, last_left{};
};

// the greedy change-maker : quarters , then dimes , then nickels , from the
// tubes actually in the bank -- whatever it can not make is IOU .
inline void vd_change_(int amt, const int bank[vd_tubes], int &q, int &d,
                       int &n, int &left) noexcept {
  q = d = n = 0;
  left = amt;
  int take = amt / 25;
  if (take > bank[2])
    take = bank[2];
  q = take;
  amt -= 25 * q;
  take = amt / 10;
  if (take > bank[1])
    take = bank[1];
  d = take;
  amt -= 10 * d;
  take = amt / 5;
  if (take > bank[0])
    take = bank[0];
  n = take;
  amt -= 5 * n;
  left = amt;
}

inline void vd_msg_(vd_state_t &st, const char *fmt, const char *arg) noexcept {
  std::snprintf(st.msg, sizeof st.msg, fmt, arg);
}

inline void vd_key_(vd_state_t &st, char k) noexcept {
  switch (k) {
  case 'a':
    st.credit += 5;
    st.bank[0] += 1;
    ++st.coins_in;
    st.cents_in += 5;
    vd_msg_(st, "+5c : a nickel drops into the tube", "");
    return;
  case 's':
    st.credit += 10;
    st.bank[1] += 1;
    ++st.coins_in;
    st.cents_in += 10;
    vd_msg_(st, "+10c : a dime drops into the tube", "");
    return;
  case 'd':
    st.credit += 25;
    st.bank[2] += 1;
    ++st.coins_in;
    st.cents_in += 25;
    vd_msg_(st, "+25c : a quarter drops into the tube", "");
    return;
  case '1':
  case '2':
  case '3':
  case '4':
    st.sel = int(k - '1');
    vd_msg_(st, "the brass arm points at the %s", vd_names_[st.sel]);
    return;
  case 'k': {
    st.crank = 3;
    const int price = vd_prices_[st.sel];
    if (st.credit >= price) {
      const int pay = st.credit - price;
      ++st.vends;
      st.flap[st.sel] += 1;
      st.credit = 0;
      int q{}, d{}, n{}, left{};
      vd_change_(pay, st.bank, q, d, n, left);
      st.bank[2] -= q;
      st.bank[1] -= d;
      st.bank[0] -= n;
      st.last_q = q;
      st.last_d = d;
      st.last_n = n;
      st.last_left = left;
      st.cents_out += uint64_t(25 * q + 10 * d + 5 * n);
      st.iou += left;
      vd_msg_(st, "VEND : the %s drops , change follows", vd_names_[st.sel]);
    } else {
      ++st.clunks;
      vd_msg_(st, "CLUNK : insert coin ( the price is 15 25 40 60 )", "");
    }
    return;
  }
  case 'r': {
    const int pay = st.credit;
    st.credit = 0;
    int q{}, d{}, n{}, left{};
    vd_change_(pay, st.bank, q, d, n, left);
    st.bank[2] -= q;
    st.bank[1] -= d;
    st.bank[0] -= n;
    st.last_q = q;
    st.last_d = d;
    st.last_n = n;
    st.last_left = left;
    st.cents_out += uint64_t(25 * q + 10 * d + 5 * n);
    st.iou += left;
    vd_msg_(st, "the coin return opens , the brass rattles", "");
    return;
  }
  case 'e':
    st.drained += uint64_t(10 * st.bank[1]);
    st.bank[1] = 0;
    vd_msg_(st, "the curator drains the DIME tube ( watch the change )", "");
    return;
  case 'w':
    st.drained += uint64_t(5 * st.bank[0]);
    st.bank[0] = 0;
    vd_msg_(st, "the curator drains the NICKEL tube ( watch the change )", "");
    return;
  case 'f': {
    int added = 0;
    for (int i = 0; i < vd_tubes; ++i) {
      if (st.bank[i] < vd_stock_[i]) {
        added += vd_coinval_[i] * (vd_stock_[i] - st.bank[i]);
        st.bank[i] = vd_stock_[i];
      }
    }
    st.refilled += uint64_t(added);
    vd_msg_(st, "the tubes refill to the museum stock", "");
    return;
  }
  case 'q':
    st.quit = true;
    return;
  default:
    return;
  }
}

inline void vd_tick_(vd_state_t &st) noexcept {
  ++st.tick;
  if (st.crank > 0)
    --st.crank;
}

// ------------------------------------------------------------- the lattice
inline constexpr uintlen_t vd_parts = 8;

inline std::vector<std::vector<uintlen_t>> vd_rows_() noexcept {
  return {{}, {0}, {1}, {1}, {2}, {3}, {5, 2}, {}};
}

inline std::array<const char *, vd_parts> vd_names_full_() noexcept {
  return {"COIN_SLOT the fire", "CREDIT_CMP rail",   "PRICE_CMP rail chain",
          "NICKEL_GATE add",    "DIME_GATE chooser", "CHANGE_GEAR gear",
          "CHANGE_RELAY gate",  "WEIGHT brass 5c"};
}

using vd_draft_t = def_linear_analysis_result_t<version_t{}>;
using vd_def_t = vd_draft_t::def_t;
using vd_op_t = vd_draft_t::op_flag_e;

inline std::vector<vd_def_t> vd_seeds_() noexcept {
  return {
      vd_def_t::make_impure(),
      vd_def_t::make_value_alias(0),
      vd_def_t::make_value_alias(1),
      vd_def_t::make_def(vd_def_t::invalid_target, vd_op_t::args_only_added_op),
      vd_def_t::make_def(vd_def_t::invalid_target, vd_op_t::select_merge_op),
      vd_def_t::make_def(vd_def_t::invalid_target,
                         vd_op_t::args_mult_by_consts_op),
      vd_def_t::make_def(vd_def_t::invalid_target, vd_op_t::args_only_added_op),
      vd_def_t::make_const(5),
  };
}

inline vd_draft_t vd_light_() noexcept {
  return vd_draft_t::make(make_basic_forest<version_t{}>(vd_rows_()),
                          vd_seeds_());
}

inline const char *vd_op_name_(uintlen_t op) noexcept {
  static constexpr const char *const names[8] = {
      "CONST", "ADD", "MULC", "LIN", "ALIAS", "SELECT", "POLY", "PURE"};
  return names[op & 7];
}

// the conservation law : bank + out + drained == stock + in + refilled --
// the physical cents ( the credit is a claim , the IOU a liability backed
// by cents still sitting in the tubes -- neither is a physical cent , so
// neither enters the law ; the automaton never creates or eats one ) .
inline int vd_residual_(const vd_state_t &st) noexcept {
  const int bank_value = 5 * st.bank[0] + 10 * st.bank[1] + 25 * st.bank[2];
  const int left = bank_value + int(st.cents_out) + int(st.drained);
  const int right = 200 + int(st.cents_in) + int(st.refilled);
  return left - right;
}

inline void vd_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("gumdispenser: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline std::string vd_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
  return std::string(buf);
}

// the brute : an independent replay of the automaton on its own registers .
struct vd_brute_t_ {
  int cr{};
  int bk[vd_tubes]{8, 6, 4};
  int fl[vd_items]{};
  int sel{1};
  int io{};
  int vn{};
  int ck{};
  uint64_t out{};
  uint64_t in_c{};
  uint64_t dr{};
  uint64_t rf{};

  void op(char k) noexcept {
    if (k == 'a') {
      cr += 5;
      bk[0] += 1;
      in_c += 5;
    } else if (k == 's') {
      cr += 10;
      bk[1] += 1;
      in_c += 10;
    } else if (k == 'd') {
      cr += 25;
      bk[2] += 1;
      in_c += 25;
    } else if (k >= '1' && k <= '4') {
      sel = int(k - '1');
    } else if (k == 'k') {
      if (cr >= vd_prices_[sel]) {
        int pay = cr - vd_prices_[sel];
        vn++;
        fl[sel]++;
        cr = 0;
        int q = 0;
        while (q < bk[2] && 25 * (q + 1) <= pay)
          ++q;
        pay -= 25 * q;
        bk[2] -= q;
        int dd = 0;
        while (dd < bk[1] && 10 * (dd + 1) <= pay)
          ++dd;
        pay -= 10 * dd;
        bk[1] -= dd;
        int nn = 0;
        while (nn < bk[0] && 5 * (nn + 1) <= pay)
          ++nn;
        pay -= 5 * nn;
        bk[0] -= nn;
        out += uint64_t(25 * q + 10 * dd + 5 * nn);
        io += pay;
      } else {
        ck++;
      }
    } else if (k == 'r') {
      int pay = cr;
      cr = 0;
      int q = 0;
      while (q < bk[2] && 25 * (q + 1) <= pay)
        ++q;
      pay -= 25 * q;
      bk[2] -= q;
      int dd = 0;
      while (dd < bk[1] && 10 * (dd + 1) <= pay)
        ++dd;
      pay -= 10 * dd;
      bk[1] -= dd;
      int nn = 0;
      while (nn < bk[0] && 5 * (nn + 1) <= pay)
        ++nn;
      pay -= 5 * nn;
      bk[0] -= nn;
      out += uint64_t(25 * q + 10 * dd + 5 * nn);
      io += pay;
    } else if (k == 'e') {
      dr += uint64_t(10 * bk[1]);
      bk[1] = 0;
    } else if (k == 'w') {
      dr += uint64_t(5 * bk[0]);
      bk[0] = 0;
    } else if (k == 'f') {
      int added = 0;
      for (int i = 0; i < vd_tubes; ++i)
        if (bk[i] < vd_stock_[i]) {
          added += vd_coinval_[i] * (vd_stock_[i] - bk[i]);
          bk[i] = vd_stock_[i];
        }
      rf += uint64_t(added);
    }
  }
};

// ------------------------------------------------------------- the frame
inline void vd_frame_(const vd_state_t &st, std::string &out) noexcept {
  std::string rows[24];
  rows[0] = "THE GUM DISPENSER -- exhibit 4 of the small machines";
  rows[1] =
      "keys: a nickel  s dime  d quarter  1-4 select  k crank  r coin-ret";
  rows[2] = "      e drain dimes  w drain nickels  f refill  q quit";
  {
    std::string s = "tick ";
    s += vd_num_(st.tick);
    s += "  CREDIT ";
    s += vd_num_(uintlen_t(st.credit));
    s += "c  sel ";
    s += vd_num_(uintlen_t(st.sel + 1));
    s += ' ';
    s += vd_names_[st.sel];
    s += ' ';
    s += vd_num_(uintlen_t(vd_prices_[st.sel]));
    s += "c  bank ";
    s += vd_num_(uintlen_t(st.bank[0]));
    s += '/';
    s += vd_num_(uintlen_t(st.bank[1]));
    s += '/';
    s += vd_num_(uintlen_t(st.bank[2]));
    s += "  IOU ";
    s += vd_num_(uintlen_t(st.iou));
    s += "c";
    rows[3] = s;
  }
  rows[4] = "+------ THE FRONT PANEL ------+";
  for (uintlen_t i = 0; i < vd_items; ++i) {
    std::string ln = "[";
    ln += vd_num_(i + 1);
    ln += "] ";
    ln += vd_names_[i];
    while (ln.size() < 16)
      ln += ' ';
    ln += vd_num_(uintlen_t(vd_prices_[i]));
    ln += "c   sold: ";
    ln += vd_num_(uintlen_t(st.flap[i]));
    if (int(i) == st.sel)
      ln += " <== the arm";
    rows[5 + i] = ln;
  }
  rows[9] = "the brass arm points at [" + vd_num_(uintlen_t(st.sel + 1)) +
            "] " + vd_names_[st.sel];
  rows[10] = "+------ THE COIN TUBES ( nickel / dime / quarter ) ------";
  {
    const char *const tn[vd_tubes] = {"nickel  ", "dime    ", "quarter "};
    for (uintlen_t i = 0; i < vd_tubes; ++i) {
      std::string ln = " ";
      ln += tn[i];
      ln += vd_num_(uintlen_t(vd_coinval_[i]));
      ln += "c |";
      const int lvl = st.bank[i] < 20 ? st.bank[i] : 20;
      for (int p = 0; p < 20; ++p)
        ln += (p < lvl) ? '|' : '.';
      ln += "| ";
      ln += vd_num_(uintlen_t(st.bank[i]));
      rows[11 + i] = ln;
    }
  }
  rows[14] = "+------ THE FLAP AND THE CRANK ------";
  {
    std::string ln = "the tray:";
    for (uintlen_t i = 0; i < vd_items; ++i) {
      ln += ' ';
      ln += vd_names_[i];
      ln += " x";
      ln += vd_num_(uintlen_t(st.flap[i]));
    }
    rows[15] = ln;
  }
  rows[16] = st.crank > 0 ? "crank: <<<< TURNING >>>> the gears bite"
                          : "crank: resting at the stop";
  rows[17] = "last: " + std::string(st.msg);
  {
    std::string ln = "vends ";
    ln += vd_num_(st.vends);
    ln += "  clunks ";
    ln += vd_num_(st.clunks);
    ln += "  dropped ";
    ln += vd_num_(st.cents_out);
    ln += "c  taken in ";
    ln += vd_num_(st.cents_in);
    ln += "c";
    rows[18] = ln;
  }
  rows[19] = "+------ THE CHANGE GATES ( def-use words ) ------";
  {
    const vd_draft_t r = vd_light_();
    const char *shorts[vd_parts] = {"COIN_SLOT", "CREDIT", "PRICE", "NICKEL_G",
                                    "DIME_G",    "GEAR",   "RELAY", "WEIGHT"};
    for (uintlen_t half = 0; half < 2; ++half) {
      std::string ln = " ";
      for (uintlen_t i = half * 4; i < half * 4 + 4; ++i) {
        const vd_def_t w = r.analysis_of_def[i];
        std::string word = w.is_uninitialized() ? std::string("UNINIT")
                           : w.is_impure()
                               ? std::string("fire")
                               : std::string(vd_op_name_(uintlen_t(w.op())));
        if (w.is_alias() && w.has_target())
          word += "->" + vd_num_(w.target());
        else if (w.has_target() && !w.is_constlike())
          word += " d" + vd_num_(w.target());
        while (word.size() < 9)
          word += ' ';
        std::string nm = shorts[i];
        while (nm.size() < 10)
          nm += ' ';
        ln += nm;
        ln += word;
        ln += ' ';
      }
      rows[20 + half] = ln;
    }
  }
  rows[22] = "the law: greedy change is the fewest coins ( pinned + fuzzed )";
  rows[23] =
      "plaque 4 : THE GUM DISPENSER -- [ tick " + vd_num_(st.tick) + " ]";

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

inline tui_app_t make_gumdispenser_app() noexcept {
  auto st = std::make_shared<vd_state_t>();
  tui_app_t app{};
  app.step = [st](std::string &io) -> bool {
    const std::string chunk = io;
    for (const char c : chunk)
      vd_key_(*st, c);
    vd_tick_(*st);
    io.clear();
    vd_frame_(*st, io);
    return !st->quit;
  };
  return app;
}

inline int run_gumdispenser() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const vd_draft_t r = vd_light_();

  // the lattice : the alias word is the join identity , the fire the bottom .
  {
    bool alias_id = true, fire_bot = true;
    for (uintlen_t x = 0; x < 8; ++x) {
      alias_id =
          alias_id &&
          vd_def_t::join_op(vd_op_t(x), vd_op_t::value_alias_op) == vd_op_t(x);
      if (x == uintlen_t(vd_op_t::value_alias_op))
        continue;
      fire_bot = fire_bot &&
                 vd_def_t::join_op(
                     vd_op_t(x), vd_op_t::impure_or_constlike_op) == vd_op_t(x);
    }
    vd_fact_("the alias word is the join identity , the fire the bottom",
             alias_id && fire_bot, pass, fail);
  }

  // the gates : the change-gate words , read off the one sweep .
  vd_fact_("CREDIT rides the fire ( alias word , target the fire )",
           r.analysis_of_def[1].is_alias() &&
               r.analysis_of_def[1].target() == 0,
           pass, fail);
  vd_fact_("PRICE retargets through CREDIT to the ROOTED fire",
           r.analysis_of_def[2].is_alias() &&
               r.analysis_of_def[2].target() == 0 && r.get_def_alias(2) == 0,
           pass, fail);
  vd_fact_("NICKEL_GATE keeps its ADD word ( nickels pile additively )",
           r.analysis_of_def[3].op() == vd_op_t::args_only_added_op, pass,
           fail);
  vd_fact_("DIME_GATE keeps its SELECT word ( the tube chooses )",
           r.analysis_of_def[4].op() == vd_op_t::select_merge_op, pass, fail);
  vd_fact_("CHANGE_GEAR stays MUL-in-NICKEL_GATE ( the arg RIDES the target )",
           r.analysis_of_def[5].op() == vd_op_t::args_mult_by_consts_op &&
               r.analysis_of_def[5].target() == 3,
           pass, fail);
  vd_fact_("CHANGE_RELAY folds ADD x MULC into the LINEAR word",
           r.analysis_of_def[6].op() == vd_op_t::linear_transformation_op, pass,
           fail);
  vd_fact_("the WEIGHT stays a CONST ( the museum 's 5c brass )",
           r.analysis_of_def[7].is_const() &&
               r.analysis_of_def[7].target() == 5,
           pass, fail);
  vd_fact_("the fire and the weight : seven parts carry the count",
           r.total_nonconst_count == 7, pass, fail);
  {
    const auto args = make_basic_forest<version_t{}>(vd_rows_());
    vd_fact_("the criterion : make == make_oracle on the whole gate bank",
             vd_draft_t::make_oracle(args, vd_seeds_()).analysis_of_def ==
                 r.analysis_of_def,
             pass, fail);
    vd_draft_t staged = vd_draft_t::make_copy_targets(args, vd_seeds_());
    const std::vector<vd_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    vd_draft_t staged2 = vd_draft_t::make_copy_targets(args, vd_seeds_());
    const uintlen_t oc = staged2.update_operation_oracle();
    uintlen_t diff = 0;
    for (uintlen_t d = 0; d < vd_parts; ++d)
      diff += uintlen_t(staged.analysis_of_def[d].op() != pre[d].op());
    vd_fact_("the counts : sweep == oracle == the re-dyed gates",
             sc == oc && sc == diff, pass, fail);
    vd_draft_t again = r;
    vd_fact_("the valves : a second pass over the lit gates moves nothing",
             !again.update_operations() && !again.update_operation_oracle(),
             pass, fail);
  }

  // the automaton : the empty crank clunks , the fed crank vends .
  {
    vd_state_t st{};
    vd_key_(st, 'k');
    vd_fact_("an empty crank clunks : nothing vends",
             st.clunks == 1 && st.vends == 0 && st.flap[0] == 0, pass, fail);
  }
  {
    vd_state_t st{};
    vd_key_(st, 's');
    vd_key_(st, 's');
    vd_key_(st, '1');
    vd_key_(st, 'k');
    vd_fact_("two dimes crank a GUM : vended , change one nickel",
             st.vends == 1 && st.flap[0] == 1 && st.credit == 0 &&
                 st.last_n == 1 && st.last_d == 0 && st.last_q == 0 &&
                 st.iou == 0,
             pass, fail);
  }
  {
    vd_state_t st{};
    vd_key_(st, 'e');
    vd_key_(st, 'a');
    vd_key_(st, 'd');
    vd_key_(st, '1');
    vd_key_(st, 'k');
    vd_fact_("dimes drained : the 15c change falls as three nickels",
             st.vends == 1 && st.last_n == 3 && st.last_d == 0 &&
                 st.last_q == 0 && st.iou == 0,
             pass, fail);
  }
  {
    vd_state_t st{};
    vd_key_(st, 'a');
    vd_key_(st, 'd');
    vd_key_(st, 'w');
    vd_key_(st, '1');
    vd_key_(st, 'k');
    vd_fact_("nickels drained : the IOU appears ( 5c owed )",
             st.iou == 5 && st.last_d == 1 && st.last_left == 5 &&
                 st.vends == 1,
             pass, fail);
  }
  {
    vd_state_t st{};
    vd_key_(st, 's');
    vd_key_(st, 's');
    vd_key_(st, 'r');
    vd_fact_("the coin return drops exactly the credit ( two dimes )",
             st.credit == 0 && st.last_d == 2 && st.last_q == 0 &&
                 st.last_n == 0 && st.iou == 0,
             pass, fail);
  }
  // the law : the conservation holds over a scripted op string .
  {
    vd_state_t st{};
    const char ops[26] = "assd34kkrreawkfssdk12krwf";
    for (const char c : std::string(ops, 24))
      vd_key_(st, c);
    vd_fact_("the cents conservation law holds over 24 mixed ops ( 0 )",
             vd_residual_(st) == 0, pass, fail);
  }
  // the quit : 'q' ends the scripted run after the good steps .
  {
    tui_app_t app = make_gumdispenser_app();
    std::string fr;
    const uintlen_t steps = tui_host_t::run_scripted(app, "aq", 0, fr);
    vd_fact_("the q key quits the scripted face", steps == 1, pass, fail);
  }
  // the frames : 12 frames , 24 x 80 , CSI-clean , distinct , key-sensitive .
  {
    tui_app_t app = make_gumdispenser_app();
    std::string fr;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "aassdd1k2k3k", 0, fr);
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
    vd_fact_("the 12 scripted frames are 24x80 CSI-clean and all distinct",
             dims && csi && distinct, pass, fail);
    tui_app_t app2 = make_gumdispenser_app();
    std::string fr2;
    tui_host_t::run_scripted(app2, "111111111111", 0, fr2);
    vd_fact_("a different key script streams a different frame reel", fr2 != fr,
             pass, fail);
    tui_app_t app3 = make_gumdispenser_app();
    std::string fr3;
    tui_host_t::run_scripted(app3, "", 8, fr3);
    bool allmove = fr3.size() == 8 * 1948;
    for (uintlen_t k = 1; k < 8; ++k)
      if (fr3.substr(k * 1948, 1948) == fr3.substr((k - 1) * 1948, 1948))
        allmove = false;
    vd_fact_("with no keys the crank settles and the frames still turn",
             allmove, pass, fail);
  }
  // the piped smoke : the end-to-end face drains whole frames .
  {
    tui_app_t app = make_gumdispenser_app();
    tui_host_t host{};
    std::string cap;
    host.run_piped(app, "ask", 4, cap);
    vd_fact_(
        "the piped face ( both queues , both threads ) drains whole frames",
        !cap.empty() && cap.size() % 1948 == 0 &&
            cap.compare(0, 4, "\x1b[2J") == 0,
        pass, fail);
  }

  // the self-fuzz : LCG prices and key strings , greedy vs DP , engine vs
  // brute , and the conservation invariant after every op .
  {
    std::uint64_t st64 = 0x85a308d3243f6a88ull;
    const auto nxt = [&st64]() noexcept {
      st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
      return st64 >> 33;
    };
    for (uintlen_t round = 0; round < 300; ++round) {
      // (a) greedy == DP over the coin system { 5 , 10 , 25 } .
      const int amt = 5 * int(1 + nxt() % 80);
      int q{}, d{}, n{}, left{};
      const int bank_full[vd_tubes] = {1 << 20, 1 << 20, 1 << 20};
      vd_change_(amt, bank_full, q, d, n, left);
      uintlen_t greedy = uintlen_t(q + d + n);
      ++fz;
      if (25 * q + 10 * d + 5 * n != amt || left != 0)
        ++fz_fail;
      int dp[404]{};
      for (int i = 1; i <= amt; ++i)
        dp[i] = 1 << 29;
      for (int i = 5; i <= amt; ++i) {
        const int a = dp[i - 5] + 1;
        if (a < dp[i])
          dp[i] = a;
        const int b = i >= 10 ? dp[i - 10] + 1 : 1 << 29;
        if (b < dp[i])
          dp[i] = b;
        const int c = i >= 25 ? dp[i - 25] + 1 : 1 << 29;
        if (c < dp[i])
          dp[i] = c;
      }
      ++fz;
      if (dp[amt] == 1 << 29 || greedy != uintlen_t(dp[amt]))
        ++fz_fail;
      // (b) random op strings : engine vs the brute replay .
      vd_state_t st{};
      vd_brute_t_ br{};
      std::string keys{};
      for (uintlen_t i = 0; i < 30; ++i) {
        const char k = "asdd1234krewf"[nxt() % 13];
        keys += k;
      }
      bool cons = true;
      for (const char k : keys) {
        vd_key_(st, k);
        br.op(k);
        if (vd_residual_(st) != 0)
          cons = false;
      }
      ++fz;
      if (!cons)
        ++fz_fail;
      ++fz;
      if (st.credit != br.cr || st.bank[0] != br.bk[0] ||
          st.bank[1] != br.bk[1] || st.bank[2] != br.bk[2] || st.iou != br.io ||
          st.vends != uint64_t(br.vn) || st.clunks != uint64_t(br.ck) ||
          st.flap[0] != br.fl[0] || st.flap[1] != br.fl[1] ||
          st.flap[2] != br.fl[2] || st.flap[3] != br.fl[3])
        ++fz_fail;
      // (c) the accounting : the meters agree with the brute 's meters .
      ++fz;
      if (st.cents_in != br.in_c || st.cents_out != br.out ||
          st.drained != br.dr || st.refilled != br.rf)
        ++fz_fail;
    }
    std::printf("gumdispenser: self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)fz, (unsigned long long)fz_fail);
    if (fz_fail)
      ++fail;
  }

  std::printf("gumdispenser: %llu facts, %llu failed\n",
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
run_test_graph_users_tui_live_comp_agent_h_usage_gumdispenser(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_gumdispenser();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_h_gumdispenser_FILE_
