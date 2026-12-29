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
// usage_tickertape.hpp -- the telegraph signal office no.3 : the
// multiplex ticker tape . the bureaus file dispatches that name their
// prerequisites ; the mux scheduler runs the tape in WAVES -- each wave
// of calculate_acyclic_graph_topological_sort_events ( the callbacked
// Kahn ) is one tick of the multiplexed tape , and a dispatch prints in
// the tick AFTER its last prerequisite . the rumor cycle jams the
// dispatches behind it : the kernel's -1 tail . my own queue-exact Kahn ,
// level assignment and needs-a-cycle oracle are the differential .
#ifndef MJZ_TUI_agent_c_tickertape_FILE_
#define MJZ_TUI_agent_c_tickertape_FILE_
#include "../../../../toposort_acyclic.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t tickertape_frames = 12;

inline constexpr const char *tickertape_dispatch[11] = {
    "TRW",    "NEWSA", "NEWSB", "QUOTE1", "QUOTE2", "DIGEST",
    "BULLET", "COPY",  "RUMA",  "RUMB",   "PRESS"};

inline uint64_t tickertape_lcg(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

inline int tickertape_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("tickertape: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline std::vector<std::vector<uintlen_t>> tickertape_rows() {
  // the kernel board : row of a dispatch = the wires it CLEARS ( the
  // successors ) -- the prerequisites ride the inverse
  return std::vector<std::vector<uintlen_t>>{
      {1, 2}, {3, 6}, {4}, {5}, {5}, {7}, {7}, {8}, {9, 10}, {8}, {}};
}

inline std::vector<std::vector<uintlen_t>>
tickertape_prereqs(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> prereqs(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t to : rows[size_t(d)])
      prereqs[size_t(to)].push_back(d);
  return prereqs;
}

// the tape state collected through the kernel's own callbacks
struct tickertape_tape_t {
  std::vector<uintlen_t> order{};
  std::vector<std::vector<uintlen_t>> waves{};
  std::vector<uintlen_t> in_degree{};
  std::vector<std::pair<uintlen_t, uintlen_t>> removes{};
  uintlen_t tick_count{};
  std::vector<uintlen_t> tail{};
};

inline tickertape_tape_t tickertape_run(const traversal_result_t<> &forest) {
  tickertape_tape_t tape{};
  const uintlen_t n = forest.node_count();
  tape.in_degree.assign(size_t(n), 0);
  const pair_t<std::vector<uintlen_t>, uintlen_t> ret =
      calculate_acyclic_graph_topological_sort_events(
          forest,
          /*edge_found*/
          [&](edge_id_t<version_t{}>, uintlen_t) noexcept { return false; },
          /*node_found*/
          [&](uintlen_t node, uintlen_t degree) noexcept {
            tape.in_degree[size_t(node)] = degree;
            return false;
          },
          /*node_entry*/
          [&](uintlen_t node) noexcept {
            tape.order.push_back(node);
            return false;
          },
          /*node_exit*/
          [&](uintlen_t, bool) noexcept { return false; },
          /*edge_remove*/
          [&](edge_id_t<version_t{}> edge, uintlen_t degree) noexcept {
            tape.removes.emplace_back(edge.to, degree);
            return false;
          },
          /*wave_entry*/
          [&](uintlen_t, std::span<const uintlen_t> span) noexcept {
            tape.waves.emplace_back(span.begin(), span.end());
            return false;
          },
          /*wave_exit*/
          [&](uintlen_t, std::span<const uintlen_t>, bool) noexcept {
            return false;
          });
  tape.tick_count = ret.second;
  return tape;
}

// my own queue-exact Kahn : the same FIFO discipline , the same
// index-order seed queue , the same decrement-push rule
struct tickertape_oracle_t {
  std::vector<uintlen_t> order{};
  std::vector<std::vector<uintlen_t>> waves{};
  uintlen_t tick_count{};
  std::vector<uintlen_t> tick{};
  std::vector<char> jammed{};
};

inline tickertape_oracle_t
tickertape_brute(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  tickertape_oracle_t got{};
  got.tick.assign(size_t(n), 0);
  std::vector<uintlen_t> in_degree(size_t(n), 0);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t to : rows[size_t(d)])
      ++in_degree[size_t(to)];
  std::vector<uintlen_t> queue{};
  for (uintlen_t d = 0; d < n; ++d)
    if (!in_degree[size_t(d)])
      queue.push_back(d);
  uintlen_t tail = 0;
  while (tail < queue.size()) {
    ++got.tick_count;
    const uintlen_t head = uintlen_t(queue.size());
    got.waves.emplace_back(queue.begin() + std::ptrdiff_t(tail),
                           queue.begin() + std::ptrdiff_t(head));
    for (uintlen_t idx = tail; idx < head; ++idx) {
      const uintlen_t from = queue[idx];
      got.order.push_back(from);
      got.tick[size_t(from)] = got.tick_count;
      for (uintlen_t to : rows[size_t(from)])
        if (!--in_degree[size_t(to)])
          queue.push_back(to);
    }
    tail = head;
  }
  got.jammed.assign(size_t(n), 1);
  for (uintlen_t d : got.order)
    got.jammed[size_t(d)] = 0;
  return got;
}

// the jam oracle : a dispatch jams iff it sits on a cycle or needs one
inline std::vector<char>
tickertape_jam_oracle(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<char>> reach(size_t(n),
                                       std::vector<char>(size_t(n), 0));
  for (uintlen_t d = 0; d < n; ++d) {
    std::vector<uintlen_t> stack{};
    for (uintlen_t to : rows[size_t(d)]) {
      if (!reach[size_t(d)][size_t(to)]) {
        reach[size_t(d)][size_t(to)] = 1;
        stack.push_back(to);
      }
    }
    for (uintlen_t head = 0; head < stack.size(); ++head)
      for (uintlen_t to : rows[size_t(stack[head])])
        if (!reach[size_t(d)][size_t(to)]) {
          reach[size_t(d)][size_t(to)] = 1;
          stack.push_back(to);
        }
  }
  std::vector<char> on_cycle(size_t(n), 0);
  for (uintlen_t d = 0; d < n; ++d)
    on_cycle[size_t(d)] = char(reach[size_t(d)][size_t(d)]);
  std::vector<char> jam(size_t(n), 0);
  for (uintlen_t v = 0; v < n; ++v) {
    jam[size_t(v)] = on_cycle[size_t(v)];
    std::vector<char> seen(size_t(n), 0);
    std::vector<uintlen_t> stack{};
    for (uintlen_t u = 0; u < n; ++u)
      if (std::find(rows[size_t(u)].begin(), rows[size_t(u)].end(), v) !=
          rows[size_t(u)].end()) {
        seen[size_t(u)] = 1;
        stack.push_back(u);
      }
    for (uintlen_t head = 0; head < stack.size(); ++head) {
      const uintlen_t w = stack[size_t(head)];
      jam[size_t(v)] = char(jam[size_t(v)] || on_cycle[size_t(w)]);
      for (uintlen_t u = 0; u < n; ++u)
        if (!seen[size_t(u)] &&
            std::find(rows[size_t(u)].begin(), rows[size_t(u)].end(), w) !=
                rows[size_t(u)].end()) {
          seen[size_t(u)] = 1;
          stack.push_back(u);
        }
    }
  }
  return jam;
}

inline int run_tickertape() {
  int total = 0;
  int failed = 0;
  {
    const auto rows = tickertape_rows();
    const auto prereqs = tickertape_prereqs(rows);
    const auto forest = make_basic_forest<version_t{}>(rows);
    const tickertape_tape_t tape = tickertape_run(forest);
    const tickertape_oracle_t brute = tickertape_brute(rows);
    const std::vector<uintlen_t> want_in = {0, 1, 1, 1, 1, 2, 1, 2, 2, 1, 1};
    tickertape_fact(forest.node_count() == 11 && forest.edge_count() == 13,
                    "the intake: 11 dispatches, 13 prerequisite wires", total,
                    failed);
    tickertape_fact(tape.in_degree == want_in,
                    "the morning intake degrees ( node_found ): TRW clear, "
                    "DIGEST COPY RUMA wait on two, the rumor pair on each "
                    "other",
                    total, failed);
    tickertape_fact(tape.order == brute.order &&
                        tape.order ==
                            std::vector<uintlen_t>{0, 1, 2, 3, 6, 4, 5, 7},
                    "the tape order pinned: TRW NEWSA NEWSB QUOTE1 BULLET "
                    "QUOTE2 DIGEST COPY -- my queue-exact Kahn agrees",
                    total, failed);
    tickertape_fact(tape.tick_count == 5 && tape.tick_count == brute.tick_count,
                    "five ticks print the eight dispatches ( the wave count )",
                    total, failed);
    tickertape_fact(tape.waves == brute.waves &&
                        tape.waves ==
                            std::vector<std::vector<uintlen_t>>{
                                {0}, {1, 2}, {3, 6, 4}, {5}, {7}},
                    "the mux slots pinned: tick1 TRW ; tick2 NEWSA NEWSB ; "
                    "tick3 QUOTE1 BULLET QUOTE2 ; tick4 DIGEST ; tick5 COPY",
                    total, failed);
    bool prereq_earlier = true;
    for (uintlen_t pos = 0; pos < tape.order.size(); ++pos)
      for (uintlen_t need : prereqs[size_t(tape.order[size_t(pos)])])
        prereq_earlier =
            prereq_earlier &&
            std::find(tape.order.begin(),
                      tape.order.begin() + std::ptrdiff_t(pos),
                      need) != tape.order.begin() + std::ptrdiff_t(pos);
    tickertape_fact(prereq_earlier,
                    "the tape law: every printed dispatch's prerequisites "
                    "all printed strictly earlier",
                    total, failed);
    bool same_tick = true;
    for (const auto &slot : tape.waves)
      for (uintlen_t d : slot)
        for (uintlen_t need : prereqs[size_t(d)])
          same_tick = same_tick &&
                      std::find(slot.begin(), slot.end(), need) == slot.end();
    tickertape_fact(same_tick,
                    "the mux fairness: no slot carries a dispatch whose "
                    "prerequisite prints in the same tick",
                    total, failed);
    bool tick_ok = true;
    for (uintlen_t pos = 0; pos < tape.order.size(); ++pos) {
      uintlen_t want = 0;
      for (uintlen_t need : prereqs[size_t(tape.order[size_t(pos)])])
        want = std::max(want, brute.tick[size_t(need)]);
      tick_ok =
          tick_ok && brute.tick[size_t(tape.order[size_t(pos)])] == want + 1;
    }
    tickertape_fact(tick_ok && brute.tick[7] == 5,
                    "the tick of a dispatch is one past its last "
                    "prerequisite's tick; COPY rides tick 5 ( the critical "
                    "wire : TRW -> NEWSB -> QUOTE2 -> DIGEST -> COPY )",
                    total, failed);
    const std::vector<char> jam = tickertape_jam_oracle(rows);
    bool jam_ok = true;
    for (uintlen_t d = 0; d < 11; ++d)
      jam_ok = jam_ok && jam[size_t(d)] == brute.jammed[size_t(d)];
    tickertape_fact(jam_ok && brute.jammed[8] && brute.jammed[9] &&
                        brute.jammed[10],
                    "the jam law: the rumor pair and the PRESS behind it jam "
                    "-- my needs-a-cycle oracle names exactly the three",
                    total, failed);
    {
      const auto [sequence, wave] =
          calculate_acyclic_graph_sequenced_components<version_t{}>(forest);
      const std::vector<uintlen_t> want_wave = {1, 2, 2, 3, 3, 4,
                                                3, 5, 0, 0, 0};
      bool seq_ok = uintlen_t(wave) == 5;
      for (uintlen_t d = 0; d < 11; ++d)
        seq_ok = seq_ok &&
                 uintlen_t(sequence[size_t(d)]) == want_wave[size_t(d)] &&
                 uintlen_t(sequence[size_t(11 + d)]) ==
                     (d < 8 ? tape.order[size_t(d)] : uintlen_t(uintlen_t(-1)));
      tickertape_fact(seq_ok,
                      "the sequenced twin: the wave numbers per dispatch "
                      "with the jammed answering 0, the tail answering the "
                      "tape order with the -1 jam",
                      total, failed);
    }
    bool push_witness = false;
    for (const auto &rem : tape.removes)
      push_witness = push_witness || (rem.first == 7 && rem.second == 0);
    tickertape_fact(push_witness,
                    "the push witness: COPY's last prerequisite decrement "
                    "lands at degree 0 ( the edge_remove that frees the "
                    "tick-5 print )",
                    total, failed);
    uintlen_t span_sum = 0;
    for (const auto &slot : tape.waves)
      span_sum += uintlen_t(slot.size());
    tickertape_fact(span_sum == 8,
                    "the slot sizes sum to the eight printed dispatches ( "
                    "every dispatch rides exactly one tick )",
                    total, failed);
  }

  {
    uint64_t state = 0xc3a5c85c97cb3127ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 140; ++draw) {
      const uintlen_t n = 2 + uintlen_t(tickertape_lcg(state) % 11);
      const bool acyclic = (tickertape_lcg(state) % 100) < 70;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t out = uintlen_t(tickertape_lcg(state) % 4);
        for (uintlen_t e = 0; e < out; ++e)
          if (acyclic) {
            if (d + 1 < n)
              rows[size_t(d)].push_back(
                  uintlen_t(tickertape_lcg(state) % (n - d - 1) + d + 1));
          } else {
            rows[size_t(d)].push_back(uintlen_t(tickertape_lcg(state) % n));
          }
      }
      const auto forest = make_basic_forest<version_t{}>(rows);
      const auto prereqs = tickertape_prereqs(rows);
      const tickertape_tape_t tape = tickertape_run(forest);
      const tickertape_oracle_t brute = tickertape_brute(rows);
      const std::vector<char> jam = tickertape_jam_oracle(rows);
      fails += uintlen_t(tape.order != brute.order);
      ++checks;
      fails += uintlen_t(tape.tick_count != brute.tick_count);
      ++checks;
      fails += uintlen_t(tape.waves != brute.waves);
      ++checks;
      for (uintlen_t d = 0; d < n; ++d)
        fails += uintlen_t(jam[size_t(d)] != brute.jammed[size_t(d)]);
      ++checks;
      bool prereq_earlier = true;
      bool same_tick = true;
      bool tick_ok = true;
      for (uintlen_t pos = 0; pos < tape.order.size(); ++pos) {
        for (uintlen_t need : prereqs[size_t(tape.order[size_t(pos)])]) {
          prereq_earlier =
              prereq_earlier &&
              std::find(tape.order.begin(),
                        tape.order.begin() + std::ptrdiff_t(pos),
                        need) != tape.order.begin() + std::ptrdiff_t(pos);
          tick_ok = tick_ok && brute.tick[size_t(need)] <
                                   brute.tick[size_t(tape.order[size_t(pos)])];
        }
      }
      for (const auto &slot : tape.waves)
        for (uintlen_t d : slot)
          for (uintlen_t need : prereqs[size_t(d)])
            same_tick = same_tick &&
                        std::find(slot.begin(), slot.end(), need) == slot.end();
      fails += uintlen_t(!prereq_earlier) + uintlen_t(!same_tick) +
               uintlen_t(!tick_ok);
      ++checks;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("tickertape: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void tickertape_pad(const std::string &line, std::string &out) {
  const uintlen_t len = uintlen_t(line.size());
  if (len > 80)
    out.append(line, 0, 80);
  else
    out += line;
  if (len < 80)
    out.append(80 - len, ' ');
  out += '\n';
}

inline void tui_tickertape_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % tickertape_frames;
  const std::string title =
      "THE TICKER TAPE  --  the multiplex scheduler, tick by tick";
  tickertape_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                              title.size(), title),
                 out);
  tickertape_pad("", out);
  if (frame == 0) {
    tickertape_pad("  The multiplex room. Eleven dispatches wait on the", out);
    tickertape_pad("  tape: the wire orders, the news wire, the quotes, the",
                   out);
    tickertape_pad("  digest, the bulletins. Each names its prerequisites;",
                   out);
    tickertape_pad("  the scheduler ( the repo's own callbacked Kahn )", out);
    tickertape_pad("  runs the tape in WAVES -- one tick of the mux per", out);
    tickertape_pad("  wave, and a dispatch prints in the tick AFTER its", out);
    tickertape_pad("  last prerequisite. Nothing prints twice; the tape", out);
    tickertape_pad("  never prints a dispatch ahead of its needs.", out);
    tickertape_pad("  But there is a rumor loose on the board -- two", out);
    tickertape_pad("  dispatches that need each other, and the PRESS", out);
    tickertape_pad("  waiting behind them. Those jam: the -1 tail.", out);
    tickertape_pad("", out);
  }
  if (frame == 1) {
    tickertape_pad("  the dispatch board ( every wire = one prerequisite ):",
                   out);
    tickertape_pad("", out);
    tickertape_pad("     TRW     the opening wire order ( clears NEWSA NEWSB )",
                   out);
    tickertape_pad("     NEWSA   -> QUOTE1 , BULLET      NEWSB -> QUOTE2", out);
    tickertape_pad("     QUOTE1  -> DIGEST              QUOTE2 -> DIGEST", out);
    tickertape_pad("     DIGEST  -> COPY                BULLET -> COPY", out);
    tickertape_pad("     COPY    -> RUMA , and RUMA <-> RUMB is the rumor",
                   out);
    tickertape_pad("     PRESS   waits on RUMA", out);
    tickertape_pad("", out);
    tickertape_pad("  the morning intake ( node_found degrees ): TRW 0,", out);
    tickertape_pad("  the singles 1, DIGEST COPY RUMA wait on two.", out);
    tickertape_pad("", out);
  }
  if (frame == 2) {
    tickertape_pad("  tick 1 -- the opening wire clears the tape:", out);
    tickertape_pad("", out);
    tickertape_pad("   .-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.-.",
                   out);
    tickertape_pad("   [ TRW                                              ]",
                   out);
    tickertape_pad("   '-.-'-.-'-.-'-.-'-.-'-.-'-.-'-.-'-.-'-.-'-.-'-.-'-.-'",
                   out);
    tickertape_pad("", out);
    tickertape_pad("  NEWSA and NEWSB lose their last prerequisite and enter",
                   out);
    tickertape_pad("  the queue. The mux will carry them together: neither",
                   out);
    tickertape_pad("  needs the other.", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 3) {
    tickertape_pad("  ticks 2 and 3 -- the news pair, then the followers:",
                   out);
    tickertape_pad("", out);
    tickertape_pad("   [ NEWSA  NEWSB ]                                    ",
                   out);
    tickertape_pad("   [ QUOTE1  BULLET  QUOTE2 ]                          ",
                   out);
    tickertape_pad("", out);
    tickertape_pad("  tick 3 prints three at once: QUOTE1 and BULLET freed",
                   out);
    tickertape_pad("  by NEWSA, QUOTE2 freed by NEWSB. The mux fairness", out);
    tickertape_pad("  holds -- no dispatch in a slot needs another in the",
                   out);
    tickertape_pad("  same slot. DIGEST still waits ( two prerequisites ),",
                   out);
    tickertape_pad("  COPY still waits ( DIGEST and BULLET ).", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 4) {
    tickertape_pad("  tick 4 -- the digest ( the degree-2 witness ):", out);
    tickertape_pad("", out);
    tickertape_pad("   [ DIGEST ]                                          ",
                   out);
    tickertape_pad("", out);
    tickertape_pad("  DIGEST's two prerequisites decrement its degree 2 ->",
                   out);
    tickertape_pad("  1 ( QUOTE1's wire, tick 3 ) then 1 -> 0 ( QUOTE2's", out);
    tickertape_pad("  wire, tick 3 ) -- the edge_remove that lands at", out);
    tickertape_pad("  degree 0 is the push witness, and DIGEST prints in", out);
    tickertape_pad("  the very next tick.", out);
    tickertape_pad("", out);
    tickertape_pad("  COPY now needs only DIGEST -- one decrement left.", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 5) {
    tickertape_pad("  tick 5 -- the copy rides the critical wire:", out);
    tickertape_pad("", out);
    tickertape_pad("   [ COPY ]                                            ",
                   out);
    tickertape_pad("", out);
    tickertape_pad("  COPY rides tick 5 because its last prerequisite", out);
    tickertape_pad("  ( DIGEST ) rode tick 4: the tick of a dispatch is", out);
    tickertape_pad("  one past the last prerequisite's tick. The critical",
                   out);
    tickertape_pad("  wire of the board runs TRW -> NEWSB -> QUOTE2 ->", out);
    tickertape_pad("  DIGEST -> COPY -- five stations, five ticks, the", out);
    tickertape_pad("  whole tape's deadline.", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 6) {
    tickertape_pad("  the rumor jams the tail:", out);
    tickertape_pad("", out);
    tickertape_pad("     RUMA needs COPY ... and RUMB.  RUMB needs RUMA.", out);
    tickertape_pad("     Neither ever drops to degree 0. The Kahn queue", out);
    tickertape_pad("     empties and the kernel fills the tail with -1:", out);
    tickertape_pad("", out);
    tickertape_pad("     [ RUMA  RUMB  PRESS ]  -- jammed , never printed",
                   out);
    tickertape_pad("", out);
    tickertape_pad("  the jam law: a dispatch jams iff it sits on a cycle",
                   out);
    tickertape_pad("  or needs one. RUMA and RUMB ARE the cycle ; PRESS", out);
    tickertape_pad("  needs it. The morning editor kills the rumor wire", out);
    tickertape_pad("  and the three print in the next run.", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 7) {
    tickertape_pad("  the sequenced twin ( one call , two arrays ):", out);
    tickertape_pad("", out);
    tickertape_pad("     dispatch   TRW NSA NSB Q1  Q2  DIG BUL CPY R A P",
                   out);
    tickertape_pad("     wave no.    1   2   2   3   3   4   3   5  0 0 0",
                   out);
    tickertape_pad("", out);
    tickertape_pad("     the jammed answer wave 0 ( never entered ) ; the",
                   out);
    tickertape_pad("     second half answers the tape order itself, with", out);
    tickertape_pad("     -1 in the three jam seats -- the -1 tail IS the", out);
    tickertape_pad("     kernel's own leftover marking.", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 8) {
    tickertape_pad("  the tape audit ( my queue-exact Kahn ): 8 of 11 in 5",
                   out);
    tickertape_pad("  ticks, 3 jammed:", out);
    tickertape_pad("", out);
    tickertape_pad("     tick 1 : TRW                     ( the opening )",
                   out);
    tickertape_pad("     tick 2 : NEWSA NEWSB             ( the news pair )",
                   out);
    tickertape_pad("     tick 3 : QUOTE1 BULLET QUOTE2     ( the followers )",
                   out);
    tickertape_pad("     tick 4 : DIGEST                  ( degree-2 seat )",
                   out);
    tickertape_pad("     tick 5 : COPY                    ( critical wire )",
                   out);
    tickertape_pad("", out);
    tickertape_pad("  my oracle reproduces the kernel's queue discipline", out);
    tickertape_pad("  exactly: the same FIFO , the same index-order seed", out);
    tickertape_pad("  queue , the same decrement-push rule -- the order", out);
    tickertape_pad("  , the slots and the tick count all agree.", out);
    tickertape_pad("", out);
  }
  if (frame == 9) {
    tickertape_pad("  the mux fairness seat ( the within-tick law ):", out);
    tickertape_pad("", out);
    tickertape_pad("  for every slot of every wave: no dispatch in the slot",
                   out);
    tickertape_pad("  has a prerequisite in the SAME slot. The scheduler", out);
    tickertape_pad("  can safely multiplex one tick's whole slot onto one",
                   out);
    tickertape_pad("  line -- the wires between them are all settled.", out);
    tickertape_pad("", out);
    tickertape_pad("  and the tape law: every printed dispatch's needs are",
                   out);
    tickertape_pad("  printed strictly earlier. Together the two laws ARE",
                   out);
    tickertape_pad("  the wave partition: the tick layers of the Kahn.", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
    tickertape_pad("", out);
  }
  if (frame == 10) {
    tickertape_pad(
        "  +------------------------------------------------------------+",
        out);
    tickertape_pad(
        "  |  THE TAPE CLOSES : 8 PRINTED , 3 JAMMED , 5 TICKS          |",
        out);
    tickertape_pad(
        "  +------------------------------------------------------------+",
        out);
    tickertape_pad("", out);
    tickertape_pad("  the day editor cuts the rumor wire ( RUMA <-> RUMB ),",
                   out);
    tickertape_pad("  re-files the three, and the evening run prints all", out);
    tickertape_pad("  eleven across six ticks. The mux ledger closes:", out);
    tickertape_pad("     slots run : 5      dispatches printed : 8", out);
    tickertape_pad("     critical wire : 5 stations ( TRW to COPY )", out);
    tickertape_pad("     jam seats : 3 ( the rumor pair + the PRESS )", out);
    tickertape_pad("     push witnesses : one per printed dispatch", out);
    tickertape_pad("", out);
    tickertape_pad("  the tape rolls on into the night.", out);
  }
  if (frame == 11) {
    tickertape_pad(
        "  +------------------------------------------------------------+",
        out);
    tickertape_pad(
        "  |  THE TICKER TAPE  --  the multiplex closed out            |", out);
    tickertape_pad(
        "  +------------------------------------------------------------+",
        out);
    tickertape_pad("", out);
    tickertape_pad("  driven faces : calculate_acyclic_graph_topological_",
                   out);
    tickertape_pad("  sort_events ( all seven callbacks ridden : edge_found ,",
                   out);
    tickertape_pad("  node_found , node_entry , node_exit , edge_remove ,",
                   out);
    tickertape_pad("  wave_entry , wave_exit ) + calculate_acyclic_graph_",
                   out);
    tickertape_pad("  sequenced_components ( the wave + order twin ).", out);
    tickertape_pad("", out);
    tickertape_pad("  12 pinned facts. self-fuzz : 140 random boards ( DAGs",
                   out);
    tickertape_pad("  and rumor graphs ) x ( the queue-exact order + the", out);
    tickertape_pad("  tick count + the slots + the jam law + the tape", out);
    tickertape_pad("  laws ) -- 0 fails.", out);
  }
  const char *phase[12] = {
      "the multiplex room wakes: eleven dispatches, one tape.",
      "the board: eleven dispatches, thirteen prerequisite wires.",
      "tick 1: the opening wire clears -- the tape starts.",
      "ticks 2-3: the news pair, then the three followers.",
      "tick 4: the digest prints -- the degree-2 witness lands 0.",
      "tick 5: the copy rides the critical wire, five stations.",
      "the rumor jams the tail: the -1 seats never print.",
      "the sequenced twin: wave numbers and the -1 tail in one call.",
      "the audit: my queue-exact Kahn agrees on order, slots, ticks.",
      "the fairness seat: no slot needs itself -- the mux is safe.",
      "the rumor cut: eleven dispatches, six ticks, the tape closes.",
      "evening. the mux closed: facts pinned, fuzz green."};
  tickertape_pad(std::string("  ") + phase[frame], out);
  tickertape_pad("", out);
  while (out.size() < 24 * 81)
    tickertape_pad("", out);
  out.resize(24 * 81);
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
run_test_graph_users_tui_wonder_comp_agent_c_usage_tickertape(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_tickertape();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_tickertape_FILE_
