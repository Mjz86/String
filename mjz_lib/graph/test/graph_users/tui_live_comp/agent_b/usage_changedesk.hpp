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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.*/
// usage_changedesk.hpp -- THE ABSURD ARITHMETIC BAZAAR stall 3 -- THE
// GREEDY CHANGE DESK . the cashier is all smiles : for any price he
// grabs the LARGEST coin that fits , again and again ( the greedy
// payout , one coin per keypress ) . in the back room the INSPECTOR
// runs the dynamic-programming optimum . when the two disagree ( coins
// {1,3,4} , price 6 : greedy pays 4+1+1 = 3 coins , the optimum is
// 3+3 = 2 ) the manager storms the desk -- THE DISCOUNT SCANDAL . the
// lattice ( ssa_linear_analysis ) reads BOTH receipts as pure
// args_only_added chains over the coin atoms : the desk cannot tell
// them apart -- the economy is not in the algebra , only the coin
// COUNT differs . keys : j/k price -/+1 , h/l price -/+10 , digits
// 1-9 and p/P toggle the drawer 's coins , space drops one greedy
// coin , a pays the whole greedy way , o the inspector , r resets .
#ifndef MJZ_SRC_TUI_LIVE_agent_b_changedesk_FILE_
#define MJZ_SRC_TUI_LIVE_agent_b_changedesk_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_b_live_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace changedesk_ns {

using namespace mjz;
using cd_draft_t = def_linear_analysis_result_t<version_t{}>;
using cd_def_t = cd_draft_t::def_t;
using cd_op_t = cd_def_t::op_flag_e;

inline constexpr uintlen_t cd_price_min_v = 1;
inline constexpr uintlen_t cd_price_max_v = 99;
inline constexpr uintlen_t cd_dp_impossible_v = uintlen_t(-1);

// the drawer 's coin universe : 1..9 , 25 , 50
inline std::vector<uintlen_t> cd_coin_universe() {
  return {1, 2, 3, 4, 5, 6, 7, 8, 9, 25, 50};
}

// the greedy count by the one-coin-at-a-time walk ( the app engine )
inline std::vector<uintlen_t> cd_greedy_pay(uintlen_t price,
                                            const std::vector<uintlen_t> &coins,
                                            bool &stuck) {
  std::vector<uintlen_t> paid{};
  uintlen_t remaining = price;
  stuck = false;
  while (remaining > 0) {
    uintlen_t best = 0;
    for (uintlen_t c : coins)
      if (c <= remaining && c > best)
        best = c;
    if (!best) {
      stuck = true;
      break;
    }
    paid.push_back(best);
    remaining -= best;
  }
  return paid;
}

// the iterative bottom-up DP ( the inspector )
inline uintlen_t cd_dp_count(uintlen_t price,
                             const std::vector<uintlen_t> &coins) {
  if (!price)
    return 0;
  std::vector<uintlen_t> best(price + 1, cd_dp_impossible_v);
  best[0] = 0;
  for (uintlen_t x = 1; x <= price; ++x)
    for (uintlen_t c : coins)
      if (c <= x && best[x - c] != cd_dp_impossible_v &&
          best[x - c] + 1 < best[x])
        best[x] = best[x - c] + 1;
  return best[price];
}

inline std::vector<uintlen_t>
cd_dp_receipt(uintlen_t price, const std::vector<uintlen_t> &coins) {
  const uintlen_t n = cd_dp_count(price, coins);
  std::vector<uintlen_t> receipt{};
  if (n == cd_dp_impossible_v)
    return receipt;
  uintlen_t x = price;
  while (x > 0) {
    bool took = false;
    for (uintlen_t c : coins)
      if (c <= x && cd_dp_count(x - c, coins) != cd_dp_impossible_v &&
          cd_dp_count(x - c, coins) + 1 == cd_dp_count(x, coins)) {
        receipt.push_back(c);
        x -= c;
        took = true;
        break;
      }
    if (!took)
      return receipt; // ( never on valid input )
  }
  return receipt;
}

// ---------------------------------------------------------------------
// the desk state
struct cd_state_t {
  uintlen_t price{6};
  std::array<bool, 11> drawer{}; // the coin universe flags
  std::vector<uintlen_t> paid{}; // the greedy coins already dropped
  bool inspector{true};
  std::string msg{"price 6 , drawer 1 3 4 -- press space to pay"};
  uintlen_t tick{};
  bool quit{};

  cd_state_t() {
    drawer[0] = true; // 1
    drawer[2] = true; // 3
    drawer[3] = true; // 4
  }
  std::vector<uintlen_t> coins() const {
    std::vector<uintlen_t> c{};
    const std::vector<uintlen_t> u = cd_coin_universe();
    for (uintlen_t i = 0; i < u.size(); ++i)
      if (drawer[i])
        c.push_back(u[i]);
    return c;
  }
  uintlen_t remaining() const {
    uintlen_t paid_total = 0;
    for (uintlen_t c : paid)
      paid_total += c;
    return price > paid_total ? price - paid_total : 0;
  }
  void clear_payout() noexcept { paid.clear(); }
};

inline void cd_apply_key(cd_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    st.msg = "the change desk closes -- the drawer rattles shut";
    return;
  }
  if (key == 'j' || key == 'k' || key == 'h' || key == 'l') {
    const bool down = (key == 'j' || key == 'h');
    const uintlen_t by = (key == 'j' || key == 'k') ? 1u : 10u;
    if (down && st.price <= (key == 'j' ? cd_price_min_v : uintlen_t(11))) {
      st.msg = (key == 'j') ? "the price bottoms out at 1"
                            : "ten under the floor -- no debt that small";
      return;
    }
    if (!down && st.price + by > cd_price_max_v) {
      st.msg = "the price caps at 99 -- the till is only so deep";
      return;
    }
    st.price = down ? st.price - by : st.price + by;
    st.clear_payout();
    st.msg = std::string("the demand moves to ") + lv_num(st.price) +
             " -- the greedy plan starts over";
    return;
  }
  if (key >= '1' && key <= '9') {
    const uintlen_t idx = uintlen_t(key - '1');
    st.drawer[idx] = !st.drawer[idx];
    st.clear_payout();
    st.msg = std::string("coin ") + lv_num(idx + 1) +
             (st.drawer[idx] ? " joins the drawer" : " leaves the drawer");
    return;
  }
  if (key == 'p' || key == 'P') {
    const uintlen_t idx = (key == 'p') ? 9u : 10u;
    st.drawer[idx] = !st.drawer[idx];
    st.clear_payout();
    st.msg =
        std::string("the quarter/50 ") + (st.drawer[idx] ? "joins" : "leaves");
    return;
  }
  if (key == ' ' || key == '\n') {
    if (st.remaining() == 0) {
      st.msg = "the greedy receipt is closed -- nothing left to pay";
      return;
    }
    const std::vector<uintlen_t> coins = st.coins();
    uintlen_t best = 0;
    for (uintlen_t c : coins)
      if (c <= st.remaining() && c > best)
        best = c;
    if (!best) {
      st.msg = "the drawer cannot make this change -- call the manager";
      return;
    }
    st.paid.push_back(best);
    st.msg = std::string("drops a ") + lv_num(best) +
             " -- the largest that "
             "fits";
    return;
  }
  if (key == 'a') {
    st.clear_payout();
    bool stuck = false;
    st.paid = cd_greedy_pay(st.price, st.coins(), stuck);
    if (stuck)
      st.msg = "the greedy way jams -- no coin fits the rest";
    else
      st.msg = "the greedy receipt lands whole";
    return;
  }
  if (key == 'o') {
    st.inspector = !st.inspector;
    st.msg = st.inspector ? "the inspector steps in -- the optimum shows"
                          : "the inspector leaves -- only the count stays";
    return;
  }
  if (key == 'r') {
    st.price = 6;
    st.drawer = cd_state_t{}.drawer;
    st.inspector = true;
    st.clear_payout();
    st.msg = "the desk resets : price 6 , drawer 1 3 4";
    return;
  }
}

// ---------------------------------------------------------------------
// the lattice ride : BOTH receipts as additive chains over the coin
// atoms . node 0..k-1 : the coins ( impure atoms ) ; then the greedy
// partial sums t_i ( args { t_{i-1} , coin } ) ; then the optimal
// partial sums u_i ( args { u_{i-1} , coin } ) -- the whole board is
// args_only_added .
struct cd_board_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<cd_def_t> seeds{};
};

inline cd_board_t cd_build_board(uintlen_t price,
                                 const std::vector<uintlen_t> &coins) {
  cd_board_t B{};
  const uintlen_t k = uintlen_t(coins.size());
  for (uintlen_t i = 0; i < k; ++i) {
    B.rows.push_back({});
    B.seeds.push_back(cd_def_t::make_impure());
  }
  bool stuck = false;
  const std::vector<uintlen_t> greedy = cd_greedy_pay(price, coins, stuck);
  uintlen_t node = k; // the next free node
  auto chain = [&](const std::vector<uintlen_t> &receipt) {
    uintlen_t prev = uintlen_t(-1);
    for (uintlen_t i = 0; i < receipt.size(); ++i) {
      const uintlen_t coin_node = uintlen_t(
          std::find(coins.begin(), coins.end(), receipt[i]) - coins.begin());
      if (prev == uintlen_t(-1))
        B.rows.push_back({coin_node});
      else
        B.rows.push_back({prev, coin_node});
      B.seeds.push_back(cd_def_t::make_args_only_added());
      prev = node++;
    }
  };
  chain(greedy);
  chain(cd_dp_receipt(price, coins));
  return B;
}

inline std::string cd_digest(const cd_state_t &st) {
  const std::vector<uintlen_t> coins = st.coins();
  const uintlen_t dp = cd_dp_count(st.price, coins);
  std::string out = "[D] n";
  out += lv_num(st.price);
  out += " c";
  for (uintlen_t i = 0; i < coins.size(); ++i) {
    if (i)
      out += ",";
    out += lv_num(coins[i]);
  }
  out += " g";
  out += lv_num(st.paid.size());
  out += " r";
  out += lv_num(st.remaining());
  out += " p";
  out += (dp == cd_dp_impossible_v) ? std::string("x") : lv_num(dp);
  out += " i";
  out += lv_num(st.inspector ? 1u : 0u);
  return out;
}

inline void cd_render(const cd_state_t &st, std::string &out) noexcept {
  const std::vector<uintlen_t> coins = st.coins();
  const uintlen_t dp = cd_dp_count(st.price, coins);
  const std::vector<uintlen_t> optimal = cd_dp_receipt(st.price, coins);
  bool stuck = false;
  const std::vector<uintlen_t> greedy_full =
      cd_greedy_pay(st.price, coins, stuck);
  std::vector<std::string> lines{};
  const char pulse[4] = {'|', '/', '-', '\\'};
  lines.push_back(
      lv_center(std::string("THE GREEDY CHANGE DESK -- the smiling cashier ") +
                    pulse[st.tick % 4],
                80));
  lines.push_back(" j/k=price-/+1 h/l=price-10/+10 1-9,p,P=coins space=pay"
                  " a=all o=insp r=reset q=quit");
  lines.push_back(" " + st.msg);
  std::string drawer = " the drawer :";
  for (uintlen_t c : coins)
    drawer += " " + lv_num(c);
  if (coins.empty())
    drawer += " ( empty )";
  lines.push_back(drawer);
  lines.push_back(std::string(" the demand : price ") + lv_num(st.price) +
                  "   paid " + lv_num(st.paid.size()) + " coins   remaining " +
                  lv_num(st.remaining()));
  {
    std::string rec = " the greedy receipt : ";
    if (st.paid.empty())
      rec += "( nothing dropped yet )";
    for (uintlen_t i = 0; i < st.paid.size(); ++i) {
      if (i)
        rec += " + ";
      rec += lv_num(st.paid[i]);
    }
    if (st.remaining() == 0 && !st.paid.empty())
      rec += "  == " + lv_num(st.price);
    lines.push_back(rec);
  }
  if (st.inspector) {
    std::string rec = " the inspector 's optimum : ";
    if (dp == cd_dp_impossible_v)
      rec += "NO CHANGE CAN BE MADE";
    else {
      rec += lv_num(dp) + " coins : ";
      for (uintlen_t i = 0; i < optimal.size(); ++i) {
        if (i)
          rec += " + ";
        rec += lv_num(optimal[i]);
      }
    }
    lines.push_back(rec);
    if (dp != cd_dp_impossible_v && !stuck && !greedy_full.empty() &&
        st.remaining() == 0) {
      lines.push_back(greedy_full.size() > dp
                          ? std::string(" *** THE DISCOUNT SCANDAL : the "
                                        "greedy way burns ") +
                                lv_num(greedy_full.size() - dp) +
                                " extra coin(s) ***"
                          : std::string(" the greedy way matches the optimum"
                                        " -- no scandal today"));
    } else if (dp != cd_dp_impossible_v && !stuck && !greedy_full.empty()) {
      lines.push_back(std::string(" ( mid-payment -- 'a' finishes the "
                                  "greedy way )"));
    }
  } else {
    lines.push_back(" ( the inspector is out -- press 'o' to summon )");
  }
  lines.push_back(" the lattice reads BOTH receipts as args_only_added");
  lines.push_back(" chains over the coin atoms -- the desk cannot tell");
  lines.push_back(" them apart ; only the coin COUNT differs . the");
  lines.push_back(" economy is not in the algebra .");
  lines.push_back(" " + cd_digest(st));
  lv_render(out, lines);
}

} // namespace changedesk_ns

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_changedesk_app() noexcept {
  changedesk_ns::cd_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      changedesk_ns::cd_apply_key(st, key);
    ++st.tick;
    changedesk_ns::cd_render(st, io);
    return !st.quit;
  };
  return app;
}

namespace changedesk_ns {

// ---------------------------------------------------------------------
// the independent replay model ( the fuzz oracle ) : the greedy way by
// BATCH division ( floor ( rest / coin ) coins at a time ) and the DP
// by top-down recursion with a memo -- no shared code with the app 's
// engines .
struct cd_model_t {
  uintlen_t price{6};
  std::array<bool, 11> drawer{};
  std::vector<uintlen_t> dropped{};
  bool inspector{true};
  bool quit{};

  cd_model_t() {
    drawer[0] = true;
    drawer[2] = true;
    drawer[3] = true;
  }
  std::vector<uintlen_t> coins() const {
    const std::vector<uintlen_t> u = cd_coin_universe();
    std::vector<uintlen_t> c{};
    for (uintlen_t i = 0; i < u.size(); ++i)
      if (drawer[i])
        c.push_back(u[i]);
    return c;
  }
  uintlen_t remaining() const {
    uintlen_t t = 0;
    for (uintlen_t c : dropped)
      t += c;
    return price > t ? price - t : 0;
  }
  // the batch greedy : sorted coins , floor division per coin
  std::vector<uintlen_t> greedy_full() const {
    std::vector<uintlen_t> sorted = coins();
    std::sort(sorted.begin(), sorted.end(),
              [](uintlen_t a, uintlen_t b) { return a > b; });
    std::vector<uintlen_t> paid{};
    uintlen_t rest = price;
    for (uintlen_t c : sorted) {
      const uintlen_t take = rest / c;
      for (uintlen_t i = 0; i < take; ++i)
        paid.push_back(c);
      rest -= take * c;
    }
    return paid; // ( partial when the batch jams -- mirrors the walk )
  }
  // the top-down DP with a memo
  uintlen_t dp_rec(uintlen_t x, std::vector<uintlen_t> &memo) const {
    if (!x)
      return 0;
    if (memo[x] != uintlen_t(-2))
      return memo[x];
    uintlen_t best = cd_dp_impossible_v;
    for (uintlen_t c : coins())
      if (c <= x) {
        const uintlen_t sub = dp_rec(x - c, memo);
        if (sub != cd_dp_impossible_v && sub + 1 < best)
          best = sub + 1;
      }
    memo[x] = best;
    return best;
  }
  uintlen_t dp() const {
    std::vector<uintlen_t> memo(price + 1, uintlen_t(-2));
    return dp_rec(price, memo);
  }
  void key(char k) {
    if (quit)
      return;
    if (k == 'q') {
      quit = true;
      return;
    }
    if (k == 'j' || k == 'k' || k == 'h' || k == 'l') {
      const bool down = (k == 'j' || k == 'h');
      const uintlen_t by = (k == 'j' || k == 'k') ? 1u : 10u;
      if (down && price <= (k == 'j' ? cd_price_min_v : uintlen_t(11)))
        return;
      if (!down && price + by > cd_price_max_v)
        return;
      price = down ? price - by : price + by;
      dropped.clear();
      return;
    }
    if (k >= '1' && k <= '9') {
      const uintlen_t idx = uintlen_t(k - '1');
      drawer[idx] = !drawer[idx];
      dropped.clear();
      return;
    }
    if (k == 'p' || k == 'P') {
      const uintlen_t idx = (k == 'p') ? 9u : 10u;
      drawer[idx] = !drawer[idx];
      dropped.clear();
      return;
    }
    if (k == ' ' || k == '\n') {
      if (remaining() == 0)
        return;
      const std::vector<uintlen_t> c = coins();
      uintlen_t best = 0;
      for (uintlen_t v : c)
        if (v <= remaining() && v > best)
          best = v;
      if (best)
        dropped.push_back(best);
      return;
    }
    if (k == 'a') {
      dropped.clear();
      dropped = greedy_full();
      return;
    }
    if (k == 'o') {
      inspector = !inspector;
      return;
    }
    if (k == 'r') {
      price = 6;
      drawer = cd_model_t{}.drawer;
      inspector = true;
      dropped.clear();
      return;
    }
  }
  std::string digest() const {
    const std::vector<uintlen_t> c = coins();
    const uintlen_t d = dp();
    std::string out = "[D] n";
    out += lv_num(price);
    out += " c";
    for (uintlen_t i = 0; i < c.size(); ++i) {
      if (i)
        out += ",";
      out += lv_num(c[i]);
    }
    out += " g";
    out += lv_num(dropped.size());
    out += " r";
    out += lv_num(remaining());
    out += " p";
    out += (d == cd_dp_impossible_v) ? std::string("x") : lv_num(d);
    out += " i";
    out += lv_num(inspector ? 1u : 0u);
    return out;
  }
};

// ---------------------------------------------------------------------
inline int run_changedesk() noexcept {
  lv_factlog_t log{"changedesk"};
  uint64_t state = 0x6368616e6765311ull;

  { // the pinned facts
    {
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, "", 1, frames);
      log.fact("the opening desk : price 6 , drawer 1,3,4 , optimum 2",
               lv_digest_of(frames) == "[D] n6 c1,3,4 g0 r6 p2 i1");
    }
    {
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, " ", 1, frames);
      log.fact("one keypress drops the largest fitting coin : 4",
               lv_digest_of(frames) == "[D] n6 c1,3,4 g1 r2 p2 i1");
    }
    {
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, "a", 1, frames);
      log.fact("'a' pays the whole greedy way : 4+1+1 = 3 coins",
               lv_digest_of(frames) == "[D] n6 c1,3,4 g3 r0 p2 i1");
      const std::string last = frames.substr(frames.size() - lv_frame_bytes_v);
      log.fact("the frame itself cries THE DISCOUNT SCANDAL ( 3 > 2 )",
               last.find("DISCOUNT SCANDAL") != std::string::npos);
    }
    {
      // the classic canonical drawer matches greedy everywhere
      bool canon = true;
      for (uintlen_t n = 1; n <= 99; ++n) {
        const std::vector<uintlen_t> coins{1, 2, 5, 10, 25, 50};
        bool stuck = false;
        const std::vector<uintlen_t> g = cd_greedy_pay(n, coins, stuck);
        const uintlen_t dp = cd_dp_count(n, coins);
        canon = canon && !stuck && g.size() == dp;
      }
      log.fact("the canonical drawer 1,2,5,10,25,50 : greedy == optimum "
               "on all 99 prices",
               canon);
    }
    {
      // toggling coin 2 into the drawer heals the scandal
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, "2a", 1, frames);
      log.fact("coin 2 joins : greedy 4+2 matches the optimum 2 ( healed )",
               lv_digest_of(frames) == "[D] n6 c1,2,3,4 g2 r0 p2 i1");
    }
    {
      // price dials : the hjkl quartet
      tui_app_t a1 = make_changedesk_app();
      tui_app_t a2 = make_changedesk_app();
      tui_app_t a3 = make_changedesk_app();
      tui_app_t a4 = make_changedesk_app();
      std::string f1, f2, f3, f4;
      tui_host_t::run_scripted(a1, "j", 1, f1);
      tui_host_t::run_scripted(a2, "k", 1, f2);
      tui_host_t::run_scripted(a3, "h", 1, f3);
      tui_host_t::run_scripted(a4, "l", 1, f4);
      log.fact("hjkl answers : price 5 / 7 / impossible-cap / 16",
               lv_digest_of(f1) == "[D] n5 c1,3,4 g0 r5 p2 i1" &&
                   lv_digest_of(f2) == "[D] n7 c1,3,4 g0 r7 p2 i1" &&
                   lv_digest_of(f3) ==
                       "[D] n6 c1,3,4 g0 r6 p2 i1" && // h clamps at 6
                   lv_digest_of(f4) == "[D] n16 c1,3,4 g0 r16 p4 i1");
      log.fact("the hjkl quartet renders four distinct streams",
               f1 != f2 && f2 != f3 && f3 != f4 && f1 != f3 && f1 != f4 &&
                   f2 != f4);
    }
    {
      // the unmakeable demand : toggle 1 out , price 2
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, "1jjjja", 1, frames);
      log.fact("drawer 3,4 cannot make price 2 : the DP says x",
               lv_digest_of(frames) == "[D] n2 c3,4 g0 r2 px i1");
      const std::string last = frames.substr(frames.size() - lv_frame_bytes_v);
      log.fact("the frame shows NO CHANGE CAN BE MADE",
               last.find("NO CHANGE") != std::string::npos);
    }
    {
      // the inspector toggle
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, "o", 1, frames);
      log.fact("'o' sends the inspector out ( i0 on the digest )",
               lv_digest_of(frames) == "[D] n6 c1,3,4 g0 r6 p2 i0");
    }
    {
      // THE LAW : both receipts additive over the coin atoms
      const std::vector<uintlen_t> coins{1, 3, 4};
      const cd_board_t B = cd_build_board(6, coins);
      const auto forest = make_basic_forest<version_t{}>(B.rows);
      const cd_draft_t a = cd_draft_t::make(forest, B.seeds);
      const cd_draft_t o = cd_draft_t::make_oracle(forest, B.seeds);
      bool law = a.analysis_of_def == o.analysis_of_def;
      for (uintlen_t i = uintlen_t(coins.size()); i < a.analysis_of_def.size();
           ++i)
        law = law && a.analysis_of_def[i].op() == cd_op_t::args_only_added_op;
      for (uintlen_t i = 0; i < coins.size(); ++i)
        law = law && a.analysis_of_def[i].is_impure();
      log.fact("THE LAW : make == oracle , every receipt step additive , "
               "the coins impure atoms",
               law);
    }
    {
      // 'r' resets , 'q' quits
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, "2 kk r", 1, frames);
      log.fact("'r' restores price 6 drawer 1,3,4 ( g0 r6 )",
               lv_digest_of(frames) == "[D] n6 c1,3,4 g0 r6 p2 i1");
      tui_app_t app2 = make_changedesk_app();
      std::string frames2;
      const uintlen_t steps = tui_host_t::run_scripted(app2, "q", 0, frames2);
      log.fact("a lone 'q' quits with no settled frame",
               steps == 0 && frames2.empty());
    }
    {
      // determinism + the frame audit
      tui_app_t a1 = make_changedesk_app();
      tui_app_t a2 = make_changedesk_app();
      std::string f1, f2;
      const std::string script = "  a ojk 2p 9r";
      tui_host_t::run_scripted(a1, script, 0, f1);
      tui_host_t::run_scripted(a2, script, 0, f2);
      log.fact("the same 13-key script twice renders byte-identical streams",
               f1 == f2);
      const char *why = "";
      log.fact("the 13-frame stream audits clean ( 24x80 CSI-clean )",
               lv_frames_ok(f1, uintlen_t(script.size()), why));
      tui_app_t a3 = make_changedesk_app();
      std::string f3;
      tui_host_t::run_scripted(a3, " a", 1, f3);
      log.fact("a 2-key ride + settle audits as 3 clean frames",
               lv_frames_ok(f3, 3, why));
    }
    {
      // the idle pulse
      tui_app_t app = make_changedesk_app();
      std::string frames;
      const uintlen_t steps = tui_host_t::run_scripted(app, "", 5, frames);
      log.fact("an empty script with settle 5 renders 5 idle frames",
               steps == 5 && frames.size() == 5 * lv_frame_bytes_v);
      log.fact("the idle frames animate ( the pulse ) but the digest holds",
               frames.substr(0, lv_frame_bytes_v) !=
                       frames.substr(3 * lv_frame_bytes_v) &&
                   lv_digest_of(frames) == "[D] n6 c1,3,4 g0 r6 p2 i1");
    }
    {
      // the piped face
      tui_host_t host{};
      tui_app_t app = make_changedesk_app();
      std::string capture;
      host.run_piped(app, "aq", 30, capture);
      log.fact("run_piped captures whole frames end-to-end",
               capture.size() >= lv_frame_bytes_v &&
                   capture.find("rattles shut") != std::string::npos);
    }
  }

  { // the self-fuzz : the LCG vs the brutes
    uintlen_t checks = 0, fails = 0;
    const std::string key_bag = "jkhl1234pP aor";
    // arm A : random drawers + prices -- the app 's greedy ( walk ) vs
    // the model 's batch greedy vs the two DP engines
    for (uintlen_t round = 0; round < 300; ++round) {
      const uintlen_t price = 1 + uintlen_t(lv_lcg(state) % 99u);
      std::array<bool, 11> drawer{};
      for (uintlen_t i = 0; i < 11; ++i)
        drawer[size_t(i)] = bool(lv_lcg(state) & 1u);
      drawer[size_t(0)] = bool(lv_lcg(state) % 4u); // 1 often present
      const std::vector<uintlen_t> coins = [&] {
        const std::vector<uintlen_t> u = cd_coin_universe();
        std::vector<uintlen_t> c{};
        for (uintlen_t i = 0; i < u.size(); ++i)
          if (drawer[size_t(i)])
            c.push_back(u[i]);
        return c;
      }();
      bool stuck = false;
      const std::vector<uintlen_t> g = cd_greedy_pay(price, coins, stuck);
      const uintlen_t dp = cd_dp_count(price, coins);
      ++checks;
      uintlen_t total = 0;
      for (uintlen_t c : g)
        total += c;
      if (!stuck && total != price)
        ++fails; // the greedy pays the exact price when it lands
      ++checks;
      if (dp == cd_dp_impossible_v && !stuck)
        ++fails; // the DP impossibility jams the greedy ( one-way : the
                 // greedy may jam on its OWN leftover while the DP still
                 // finds another way -- the scandal 's engine )
      ++checks;
      if (!stuck && dp != cd_dp_impossible_v && g.size() < dp)
        ++fails; // the greedy never beats the optimum
      // the model 's engines agree
      cd_model_t mo{};
      mo.price = price;
      mo.drawer = drawer;
      const std::vector<uintlen_t> mg = mo.greedy_full();
      ++checks;
      const uintlen_t mdp = mo.dp();
      if (mg != g || mdp != dp)
        ++fails;
    }
    // arm B : the lattice differential on random desks
    for (uintlen_t round = 0; round < 120; ++round) {
      const uintlen_t price = 1 + uintlen_t(lv_lcg(state) % 40u);
      std::vector<uintlen_t> coins{1};
      for (uintlen_t v = 2; v <= 9; ++v)
        if (lv_lcg(state) & 1u)
          coins.push_back(v);
      const cd_board_t B = cd_build_board(price, coins);
      const auto forest = make_basic_forest<version_t{}>(B.rows);
      const cd_draft_t a = cd_draft_t::make(forest, B.seeds);
      const cd_draft_t o = cd_draft_t::make_oracle(forest, B.seeds);
      ++checks;
      if (a.analysis_of_def != o.analysis_of_def)
        ++fails;
      bool law = true;
      for (uintlen_t i = uintlen_t(coins.size()); i < a.analysis_of_def.size();
           ++i)
        law = law && a.analysis_of_def[i].op() == cd_op_t::args_only_added_op;
      ++checks;
      if (!law)
        ++fails;
    }
    // arm C : the real app driven by random scripts vs the model
    for (uintlen_t round = 0; round < 120; ++round) {
      cd_model_t mo{};
      std::string script;
      const uintlen_t len = uintlen_t(4 + lv_lcg(state) % 20u);
      for (uintlen_t i = 0; i < len; ++i)
        script.push_back(key_bag[size_t(lv_lcg(state) % 14u)]);
      tui_app_t app = make_changedesk_app();
      std::string frames;
      tui_host_t::run_scripted(app, script, 2, frames);
      for (char k : script)
        mo.key(k);
      ++checks;
      if (lv_digest_of(frames) != mo.digest())
        ++fails;
      const char *why = "";
      ++checks;
      if (!lv_frames_ok(frames, uintlen_t(script.size() + 2), why))
        ++fails;
    }
    std::printf("changedesk self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)checks, (unsigned long long)fails);
    if (fails)
      log.failed++;
  }
  return log.finish() ? 0 : 1;
}
} // namespace changedesk_ns
using changedesk_ns::run_changedesk;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_live_comp_agent_b_usage_changedesk(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_changedesk();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_agent_b_changedesk_FILE_
