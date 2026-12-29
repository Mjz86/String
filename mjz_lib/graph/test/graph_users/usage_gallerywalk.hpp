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
#ifndef MJZ_GRAPH_USERS_USAGE_GALLERYWALK_FILE_
#define MJZ_GRAPH_USERS_USAGE_GALLERYWALK_FILE_

/* UX-study file ( task "gallerywalk" ) : the museum redesign -- eight
   halls , visitor counts per hall and per transition , an audio tour
   that must lay out the halls HOT-FIRST in trace chains -- written by
   a FIRST-TIME user of mjz::graph_ns ( no session context ; only
   QUICKSTART.md + ALGO.md + the two layout headers ) . Plain user code
   on purpose -- no macros , no main() .

   THE HALLS ( my own design , ids fixed ) :
     0 Grand Hall ( the entrance )    1 Picasso        2 Impressionists
     3 Sculpture                      4 Cafe           5 Modern
     6 Ancient ( a staff one-way OUT , no public path IN )
     7 Gift Shop ( the exit )

   THE CORRIDORS ( rows , row-major arc ids ) -- 8 halls , 11 arcs :
     rows : 0:{1,2} 1:{2,3,4} 2:{5} 3:{4} 4:{7} 5:{2,7} 6:{0} 7:{}
     arc  from->to   multiplier   transition count   ( both MY data )
       0   0->1         1            100
       1   0->2         1             90
       2   1->2         1             60
       3   1->3         1             20
       4   1->4         1             15
       5   2->5         3           3000   \  the popular pair : a
       8   5->2         3           2900   /  x9 feedback loop
       6   3->4         1             90
       7   4->7         1            190
       9   5->7         1            800
      10   6->0         1              5   ( the staff route out of 6 )
   entries = { 0 } , entry_weight = 100 ( visitors per day ) ,
   saturation_cap = 4000 .

   HAND-DERIVED EXPECTATIONS , all written BEFORE any library call ran
   ( the pins quote these derivations ) :

   1. FREQUENCIES ( calculate_block_frequencies ) -- the least fixpoint
      of  freq(b) = saturate( sum over preds p of freq(p)*mult(p->b)
      + entry_weight ) , every product and every sum capped at 4000 :
        freq(0) = 100 ( the entrance )     freq(3) = freq(1) = 100
        freq(1) = freq(0) = 100            freq(4) = freq(1)+freq(3) = 200
        freq(2) = 100 + 100 + 3*freq(5)    freq(5) = 3*freq(2)
        freq(7) = freq(4) + freq(5)
      the pair {2,5} is a x9 loop , so the unsaturated fixpoint is
      INFINITE -- only the cap stops the ratchet . my own capped rounds
      for hall 2 :  0 , 100 , 200 , 1100 , 2000 , 4000 , 4000 , 4000
      ( round 6 : 3*3300 = 9900 caps the product at 4000 , then
      200 + 4000 caps the sum ) -- the value STOPS GROWING AT the cap ,
      never past it , 8 rounds to stability . final hand table :
        [ 100 , 100 , 4000 , 100 , 200 , 4000 , 0 , 4000 ]
      ( hall 6 is unreachable from the entrance -> stays 0 ; halls 3
      and 4 sit far below the cap -> stay exact small values . )
   2. THE CHAIN LAYOUT ( calculate_block_layout ) -- block_weight = the
      frequency above ( the hall 's visitor count ) , edge_weight = the
      transition count . seeds by ( weight desc , id asc ) :
        [ 2 , 5 , 7 ( =4000 ) , 4 ( =200 ) , 0 , 1 , 3 ( =100 ) , 6 ( =0 ) ]
      chains :
        2 --3000--> 5 --800--> 7        ( 7 has no out corridor )
        4                               ( its only successor 7 is placed )
        0 --100--> 1 --20--> 3           ( 2 and 4 already placed )
        6                               ( its only successor 0 is placed )
      hand layout order :  [ 2 , 5 , 7 , 4 , 0 , 1 , 3 , 6 ]
      -- hot-first : the popular pair opens the museum floor plan .
   3. THE RPO ( calculate_reverse_postorder ) , entry 0 -- the hand-
      walked DFS ( successors in slot order , postorder emission ) :
        post : [ 7 , 5 , 2 , 4 , 3 , 1 , 0 ]  -- reversed ->
        RPO  : [ 0 , 1 , 3 , 4 , 2 , 5 , 7 ]
      ( the loop header 2 precedes its body 5 , the back edge 5->2
      points backward , the unreachable hall 6 is excluded . )
   4. THE TRACE CHAINS ( calculate_trace_layout ) -- score_of_block =
      cap - frequency ( the hotter the hall the smaller the score the
      likelier the fallthrough -- my hot-first encoding ) :
        score : [ 3900 , 3900 , 0 , 3900 , 3800 , 0 , 4000 , 0 ]
      walking the RPO , growing chains by smallest score ( ties ->
      earliest slot ) :
        chain A : 0 -> 2 -> 5 -> 7
        chain B : 1 -> 4        ( 4 's score 3800 beats 3 's 3900 )
        chain C : 3
      hand order :  [ 0 , 2 , 5 , 7 , 1 , 4 , 3 ]
      hand next[] : I derived TWO readings . the banner of layout.hpp
      says next[] is " none_v at every chain end " -- that reading
      gives next = [2,4,5,none,none,7,none,none] . but the code 's
      tail pass links EVERY consecutive emission pair , giving
        next = [ 2 , 4 , 5 , none , 3 , 7 , none , 1 ]
      ( only the global tail 3 and the unreachable 6 carry none_v ) .
      the DELIVERED behavior is the second ( emission successor ) --
      the pins follow the code and the mismatch is reported as a worry .

   First-timer trail notes ( kept where they were hit ) :
     * layout.hpp 's banner says reach is " cfg_ns ::
       calculate_reachable_mask ' s output " -- that kernel does not
       exist anywhere in the library ( grep : only the two banner
       mentions ) . g++ said :
         error: 'calculate_reachable_mask' was not declared in this scope
       workaround : my own flood fill ( which doubles as my oracle ) .
     * the four kernels live in mjz::graph_ns::opt_ns -- the
       QUICKSTART does warn about the one-deeper opt namespace , so no
       stumble here , only the extra using-line .
     * edge_multiplier is keyed on the SUCC arc id -- the fixpoint
       hands me edge_id_t{ succ_arc , source , block } -- so my table
       is indexed by the flat row-major arc id . I pinned the CSR 's
       arc-endpoint alignment ( fact G1 ) before trusting any weight .
     * the callbacks must be noexcept ( QUICKSTART warned ; true ) .
     * the next[] mismatch : the ONE place my hand-derived ( banner-
       reading ) expectation FAILED against the delivered code -- see
       derivation 4 and the T3 pin .   */

#include "../../opt/layout.hpp"  // RPO + the trace-chain plan
#include "../../opt/layoutb.hpp" // the frequency fixpoint + chain layout

namespace gallerywalk_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // the opt kernels live one deeper
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own small pieces ( the oracles -- all over MY rows ) ------- */

struct own_arc_t {
  uintlen_t from{}, to{}, mult{}, transit{};
};

// the flat row-major arc table from MY rows ( the CSR copies rows
// verbatim , so flat id k == my row-major k -- pinned by fact G1 )
inline std::vector<own_arc_t>
own_arc_table(const std::vector<std::vector<uintlen_t>> &rows,
              const std::vector<uintlen_t> &mult,
              const std::vector<uintlen_t> &transit) {
  std::vector<own_arc_t> arcs{};
  uintlen_t k = 0;
  for (uintlen_t u = 0; u < uintlen_t(rows.size()); ++u)
    for (uintlen_t v : rows[u]) {
      arcs.push_back({u, v, mult[k], transit[k]});
      ++k;
    }
  return arcs;
}

// my saturating arithmetic , straight from the banner text ( " the
// values only grow and the cap bounds them " )
inline uintlen_t own_sat_add(uintlen_t to, uintlen_t value,
                             uintlen_t cap) noexcept {
  return (cap - to < value) ? cap : to + value;
}
inline uintlen_t own_sat_mul(uintlen_t a, uintlen_t b, uintlen_t cap) noexcept {
  if (!a || !b)
    return uintlen_t(0);
  if (a > cap / b)
    return cap;
  return a * b;
}

// my own reach flood ( the documented kernel does not exist -- see the
// trail note )
inline std::vector<uintlen_t>
own_reach_flood(const std::vector<std::vector<uintlen_t>> &rows,
                uintlen_t entry) {
  const uintlen_t nb = uintlen_t(rows.size());
  std::vector<uintlen_t> reach(nb, 0);
  if (entry >= nb)
    return reach;
  std::vector<uintlen_t> todo{entry};
  reach[entry] = 1;
  while (!todo.empty()) {
    const uintlen_t u = todo.back();
    todo.pop_back();
    for (uintlen_t v : rows[u])
      if (v < nb && !reach[v]) {
        reach[v] = 1;
        todo.push_back(v);
      }
  }
  return reach;
}

/* my own naive frequency propagation : full Jacobi rounds , each hall
   recomputed from the previous round 's vector , every product and
   sum capped ( a few rounds of MY OWN multiplication -- the oracle ) */
struct naive_freq_t {
  std::vector<uintlen_t> freq{};
  std::vector<uintlen_t> watch_trace{}; // the watched hall per round
  uintlen_t rounds{};
};

inline naive_freq_t
naive_frequency_rounds(const std::vector<own_arc_t> &arcs, uintlen_t nb,
                       const std::vector<uintlen_t> &entries,
                       uintlen_t entry_weight, uintlen_t cap, uintlen_t watch) {
  naive_freq_t rep{};
  std::vector<uintlen_t> f(nb, 0), nf(nb, 0), is_entry(nb, 0);
  for (uintlen_t e : entries)
    if (e < nb)
      is_entry[e] = 1;
  for (;;) {
    ++rep.rounds;
    for (uintlen_t b = 0; b < nb; ++b) {
      uintlen_t sum = 0;
      for (const own_arc_t &a : arcs)
        if (a.to == b && f[a.from])
          sum = own_sat_add(sum, own_sat_mul(f[a.from], a.mult, cap), cap);
      if (is_entry[b])
        sum = own_sat_add(sum, entry_weight, cap);
      nf[b] = sum;
    }
    rep.watch_trace.push_back(nf[watch]);
    if (nf == f)
      break;
    f = nf;
  }
  rep.freq = f;
  return rep;
}

/* my own greedy chain layout : seeds by ( weight desc , id asc ) , each
   chain extended along the heaviest edge to an unplaced successor ,
   ties keeping the earliest arc ( the banner 's delivered rules ) */
struct naive_layout_t {
  std::vector<uintlen_t> order{};
  std::vector<char> chain_head{};
};

inline naive_layout_t
naive_greedy_layout(const std::vector<std::vector<uintlen_t>> &rows,
                    const std::vector<uintlen_t> &arc_transit,
                    const std::vector<uintlen_t> &weight) {
  const uintlen_t nb = uintlen_t(rows.size());
  naive_layout_t rep{};
  std::vector<uintlen_t> placed(nb, 0), begins(nb + 1, 0);
  for (uintlen_t u = 0; u < nb; ++u)
    begins[u + 1] = begins[u] + uintlen_t(rows[u].size());
  std::vector<uintlen_t> by_weight(nb);
  for (uintlen_t b = 0; b < nb; ++b)
    by_weight[b] = b;
  std::sort(by_weight.begin(), by_weight.end(),
            [&](uintlen_t a, uintlen_t b) noexcept {
              if (weight[a] != weight[b])
                return weight[a] > weight[b];
              return a < b;
            });
  uintlen_t next_seed = 0;
  while (rep.order.size() < nb) {
    while (next_seed < nb && placed[by_weight[next_seed]])
      ++next_seed;
    uintlen_t seed = by_weight[next_seed];
    rep.chain_head.push_back(1); // this chain 's head slot
    for (;;) {
      placed[seed] = 1;
      rep.order.push_back(seed);
      uintlen_t best_arc = uintlen_t(-1), best_target = uintlen_t(-1);
      for (uintlen_t a = begins[seed]; a < begins[seed + 1]; ++a) {
        const uintlen_t target = rows[seed][a - begins[seed]];
        if (placed[target])
          continue;
        if (best_target == uintlen_t(-1) ||
            arc_transit[a] > arc_transit[best_arc]) {
          best_arc = a;
          best_target = target;
        }
      }
      if (best_target == uintlen_t(-1))
        break;
      seed = best_target;
      rep.chain_head.push_back(0); // the next slot continues this chain
    }
  }
  return rep;
}

// my own RPO : a recursive DFS postorder over MY rows , reversed
inline std::vector<uintlen_t>
naive_reverse_postorder(const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<uintlen_t> &reach, uintlen_t entry) {
  const uintlen_t nb = uintlen_t(rows.size());
  std::vector<uintlen_t> post{};
  std::vector<char> seen(nb, 0);
  const auto dfs = [&](auto &&self, uintlen_t u) -> void {
    seen[u] = 1;
    for (uintlen_t v : rows[u])
      if (v < nb && reach[v] && !seen[v])
        self(self, v);
    post.push_back(u);
  };
  if (entry < nb && reach[entry])
    dfs(dfs, entry);
  return {post.rbegin(), post.rend()};
}

/* my own trace replay : walk the RPO , grow chains by smallest score
   ( ties keep the earliest slot ) , then the tail pass links every
   consecutive emission pair ( the CODE 's rule -- see the banner 's
   derivation-4 note about the doc/code mismatch ) */
struct naive_trace_t {
  std::vector<uintlen_t> order{}, next{};
  std::vector<char> chain_head{};
};

inline naive_trace_t
naive_trace_layout(const std::vector<std::vector<uintlen_t>> &rows,
                   const std::vector<uintlen_t> &reach,
                   const std::vector<uintlen_t> &score,
                   const std::vector<uintlen_t> &rpo) {
  const uintlen_t nb = uintlen_t(rows.size());
  naive_trace_t rep{};
  rep.next.assign(nb, uintlen_t(-1));
  std::vector<char> placed(nb, 0);
  for (uintlen_t b : rpo) {
    if (b >= nb || !reach[b] || placed[b])
      continue;
    uintlen_t cur = b;
    rep.chain_head.push_back(1); // this chain 's head slot
    for (;;) {
      placed[cur] = 1;
      rep.order.push_back(cur);
      uintlen_t pick = uintlen_t(-1), pick_score = 0;
      for (uintlen_t j = 0; j < uintlen_t(rows[cur].size()); ++j) {
        const uintlen_t s = rows[cur][j];
        if (s >= nb || !reach[s] || placed[s])
          continue;
        if (pick == uintlen_t(-1) || score[s] < pick_score) {
          pick = s;
          pick_score = score[s];
        }
      }
      if (pick == uintlen_t(-1))
        break;
      cur = pick;
      rep.chain_head.push_back(0); // the next slot continues this chain
    }
  }
  for (uintlen_t k = 0; k + 1 < uintlen_t(rep.order.size()); ++k)
    rep.next[rep.order[k]] = rep.order[k + 1];
  return rep;
}

/* ---- small printers ----------------------------------------------- */

inline std::string ids_str(const std::vector<uintlen_t> &v) {
  std::string s{"["};
  for (uintlen_t i = 0; i < uintlen_t(v.size()); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(v[i]);
  }
  return s + "]";
}

inline std::string next_str(const std::vector<uintlen_t> &v) {
  std::string s{"["};
  for (uintlen_t i = 0; i < uintlen_t(v.size()); ++i) {
    if (i)
      s += ' ';
    s += (v[i] == uintlen_t(-1)) ? std::string{"none"} : std::to_string(v[i]);
  }
  return s + "]";
}

inline std::string chains_str(const std::vector<uintlen_t> &order,
                              const std::vector<char> &chain_head,
                              const char *const *names) {
  std::string s{};
  for (uintlen_t k = 0; k < uintlen_t(order.size()); ++k) {
    if (k)
      s += chain_head[k] ? std::string{"  |  "} : std::string{" -> "};
    s += std::to_string(order[k]);
    s += ' ';
    s += names[order[k]];
  }
  return s;
}

inline int run_gallerywalk() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  const char *const hall_name[8]{"Grand Hall", "Picasso",  "Impressionists",
                                 "Sculpture",  "Cafe",     "Modern",
                                 "Ancient",    "Gift Shop"};

  std::printf("=== gallerywalk: one museum, eight halls, a hot-first "
              "audio tour (first-time user of mjz::graph_ns) ===\n");

  /* ---- the designed data ( mine , before any library call ) ------- */
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2, 3, 4}, {5}, {4},
                                                 {7},    {2, 7},    {0}, {}};
  const std::vector<uintlen_t> mult{1, 1, 1, 1, 1, 3, 1, 1, 3, 1, 1};
  const std::vector<uintlen_t> transit{100, 90,  60,   20,  15, 3000,
                                       90,  190, 2900, 800, 5};
  const std::vector<uintlen_t> entry_halls{0};
  const uintlen_t entry_weight = 100, cap = 4000;

  const g::traversal_result_t<> corridors = g::make_basic_forest(rows);
  const std::vector<own_arc_t> arcs = own_arc_table(rows, mult, transit);
  const std::vector<uintlen_t> reach = own_reach_flood(rows, 0);

  /* ---- part 0 : the corridor graph -------------------------------- */
  std::printf("--- part 0: the corridor graph (8 halls, 11 one-way "
              "corridors) ---\n");
  {
    pin(corridors.node_count() == 8 && corridors.edge_count() == 11 &&
            corridors.is_graph(),
        "G0 build: 8 halls, 11 corridors (rows copied verbatim), "
        "is_graph()");

    bool endpoints_ok = true;
    uintlen_t k = 0;
    for (uintlen_t u = 0; u < uintlen_t(rows.size()); ++u)
      for (uintlen_t v : rows[u]) {
        endpoints_ok = endpoints_ok && corridors.get_edge_from(k) == u &&
                       corridors.get_edge_to(k) == v;
        ++k;
      }
    pin(endpoints_ok,
        "G1 own arc scan: flat arc id k lands row-major, endpoints == "
        "my design (get_edge_from/to) -- my multiplier/transition tables "
        "are keyed correctly");
  }

  /* ---- part 1 : the saturating frequency fixpoint ------------------ */
  std::printf("--- part 1: hall frequencies -- the saturating fixpoint "
              "(entry weight 100, cap 4000) ---\n");
  const std::vector<uintlen_t> freq = calculate_block_frequencies(
      entry_halls, entry_weight, corridors,
      [&mult](const g::edge_id_t<> &e) noexcept -> uintlen_t {
        return mult[e.index];
      },
      cap);
  const naive_freq_t naive_f = naive_frequency_rounds(
      arcs, uintlen_t(rows.size()), entry_halls, entry_weight, cap, 2);
  {
    const std::vector<uintlen_t> hand_freq{100, 100,  4000, 100,
                                           200, 4000, 0,    4000};
    pin(freq == hand_freq,
        "F1 exact frequencies == hand table [100,100,4000,100,200,4000,"
        "0,4000] (entrance 100, the pair 2/5 at the cap, Sculpture 100, "
        "Cafe 200, Ancient 0, Gift Shop 4000)");

    pin(freq == naive_f.freq,
        "F2 library fixpoint == my own capped Jacobi rounds (own "
        "saturating add/mul over my rows)");

    const std::vector<uintlen_t> hand_pair{0,    100,  200,  1100,
                                           2000, 4000, 4000, 4000};
    pin(naive_f.watch_trace == hand_pair && naive_f.rounds == 8,
        "F3 my own rounds ratchet hall 2: 0,100,200,1100,2000,4000,... "
        "-- strictly past 200 and 2000 BELOW the cap, then stops AT the "
        "cap (8 rounds to stability)");

    const uintlen_t mx = *std::max_element(freq.begin(), freq.end());
    pin(freq[2] == cap && freq[5] == cap && mx == cap,
        "F4 saturation pinned: the popular pair lands exactly at the "
        "cap 4000 (freq[2]==freq[5]==cap) and no hall exceeds it");

    pin(freq[6] == 0,
        "F5 the unreachable Ancient hall (staff one-way out, no public "
        "path in) stays 0");

    pin(freq[3] == 100 && freq[4] == 200,
        "F6 the cool branch stays exact below the cap: Sculpture 100, "
        "Cafe 200 (not rounded up)");

    std::printf("      frequencies: %s\n", ids_str(freq).c_str());
  }

  /* ---- part 2 : the hot-first chain layout -------------------------- */
  std::printf("--- part 2: the hot-first chain layout (block weight = "
              "frequency, edge weight = transition count) ---\n");
  const std::vector<uintlen_t> layout = calculate_block_layout(
      corridors,
      [&transit](const g::edge_id_t<> &e) noexcept -> uintlen_t {
        return transit[e.index];
      },
      [&freq](uintlen_t b) noexcept -> uintlen_t { return freq[b]; });
  const naive_layout_t naive_l = naive_greedy_layout(rows, transit, freq);
  {
    const std::vector<uintlen_t> hand_layout{2, 5, 7, 4, 0, 1, 3, 6};
    const std::vector<uintlen_t> all8{0, 1, 2, 3, 4, 5, 6, 7};
    pin(layout == hand_layout,
        "L0 exact layout == hand trace [2,5,7,4,0,1,3,6]");

    pin(layout.size() == 8 && std::is_permutation(layout.begin(), layout.end(),
                                                  all8.begin(), all8.end()),
        "L1 the layout places all 8 halls exactly once (a permutation)");

    pin(layout.size() > 2 && layout[0] == 2 && layout[1] == 5 && layout[2] == 7,
        "L2 hot-first: the popular pair opens the floor plan -- order "
        "starts [2,5,7] (both cap-weight halls, then the exit)");

    pin(layout.size() > 7 && layout[4] == 0 && layout[5] == 1 &&
            layout[6] == 3 && layout[7] == 6,
        "L3 the tail keeps seed order: the 100-weight halls 0,1,3 keep "
        "id order, the unreachable Ancient hall lands last");

    pin(layout == naive_l.order,
        "L4 library layout == my own greedy replay (seeds weight-desc/"
        "id-asc, heaviest-edge steps, ties keep the earliest arc)");

    std::printf("      layout order: %s\n", ids_str(layout).c_str());
    std::printf(
        "      floor plan  : %s\n",
        chains_str(naive_l.order, naive_l.chain_head, hall_name).c_str());
  }

  /* ---- part 3 : the RPO of the corridor graph ---------------------- */
  std::printf("--- part 3: the reverse postorder of the corridor graph "
              "(entry = the Grand Hall) ---\n");
  const std::vector<uintlen_t> rpo =
      calculate_reverse_postorder(rows, reach, 0);
  const std::vector<uintlen_t> naive_rpo_v =
      naive_reverse_postorder(rows, reach, 0);
  {
    const std::vector<uintlen_t> hand_rpo{0, 1, 3, 4, 2, 5, 7};
    pin(rpo == hand_rpo,
        "R0 exact RPO == hand-walked DFS trace [0,1,3,4,2,5,7] (post "
        "[7,5,2,4,3,1,0] reversed)");

    std::vector<uintlen_t> rpo_sorted = rpo;
    std::sort(rpo_sorted.begin(), rpo_sorted.end());
    const std::vector<uintlen_t> reach_sorted{0, 1, 2, 3, 4, 5, 7};
    pin(rpo.size() == 7 && rpo_sorted == reach_sorted && rpo[0] == 0,
        "R1 the RPO covers exactly the 7 reachable halls (Ancient "
        "excluded), and starts at the entrance");

    pin(rpo == naive_rpo_v,
        "R2 library RPO == my own recursive postorder replay (reversed)");

    const uintlen_t pos2 = uintlen_t(
        std::find(rpo.begin(), rpo.end(), uintlen_t(2)) - rpo.begin());
    const uintlen_t pos5 = uintlen_t(
        std::find(rpo.begin(), rpo.end(), uintlen_t(5)) - rpo.begin());
    pin(pos2 < pos5,
        "R3 loop-header-first: hall 2 precedes hall 5, so the back edge "
        "5->2 points backward");

    std::printf("      rpo: %s\n", ids_str(rpo).c_str());
  }

  /* ---- part 4 : the audio tour -- trace chains hot-first ------------ */
  std::printf("--- part 4: the audio tour -- trace chains, hot-first "
              "(score = cap - frequency) ---\n");
  std::vector<uintlen_t> score(uintlen_t(rows.size()), 0);
  for (uintlen_t b = 0; b < uintlen_t(rows.size()); ++b)
    score[b] = cap - freq[b];
  const trace_layout_t trace = calculate_trace_layout(rows, reach, score, rpo);
  const naive_trace_t naive_t = naive_trace_layout(rows, reach, score, rpo);
  {
    const std::vector<uintlen_t> hand_order{0, 2, 5, 7, 1, 4, 3};
    const std::vector<uintlen_t> hand_next{
        2, 4, 5, uintlen_t(-1), 3, 7, uintlen_t(-1), 1};
    pin(trace.order == hand_order,
        "T0 exact trace order == hand trace [0,2,5,7,1,4,3] (7 halls)");

    pin(trace.next.size() == 8 && trace.next == hand_next &&
            trace.next[3] == none_v && trace.next[6] == none_v &&
            none_v == uintlen_t(-1),
        "T1 exact next[] == hand trace [2,4,5,none,3,7,none,1] (the "
        "emission-successor rule), none_v == uintlen_t(-1), the global "
        "tail 3 and the unreachable 6 carry none_v");

    pin(trace.next[0] == 2 && trace.next[2] == 5 && trace.next[5] == 7 &&
            trace.next[1] == 4,
        "T2 hot-first chains: GrandHall -> Impressionists -> Modern -> "
        "GiftShop (chain A), Picasso -> Cafe (chain B)");

    pin(trace.next[7] == 1 && trace.next[4] == 3,
        "T3 the banner's 'none_v at every chain end' does NOT hold "
        "delivered: chain ends 7 and 4 carry next 1 and 3 (the next "
        "chain's head) -- reported as worry #1");

    pin(trace.order == naive_t.order && trace.next == naive_t.next,
        "T4 library order+next == my own replay (smallest-score steps, "
        "ties earliest slot, emission-successor tail)");

    std::vector<uintlen_t> pos(uintlen_t(rows.size()), uintlen_t(-1));
    for (uintlen_t k = 0; k < uintlen_t(trace.order.size()); ++k)
      pos[trace.order[k]] = k;
    pin(trace.next[1] == 4 && pos[4] == pos[1] + 1,
        "T5 the score tiebreak at Picasso: the Cafe (score 3800) beats "
        "the Sculpture (3900) as the fallthrough, Sculpture ends its "
        "own chain");

    std::vector<uintlen_t> order_sorted = trace.order;
    std::sort(order_sorted.begin(), order_sorted.end());
    const std::vector<uintlen_t> reach_sorted{0, 1, 2, 3, 4, 5, 7};
    pin(trace.order.size() == 7 && order_sorted == reach_sorted &&
            trace.order != rpo,
        "T6 the trace order is a permutation of the RPO (the same 7 "
        "reachable halls, a different walk)");

    std::printf(
        "      audio-tour chains: %s\n",
        chains_str(naive_t.order, naive_t.chain_head, hall_name).c_str());
    std::printf("      trace order: %s   next: %s\n",
                ids_str(trace.order).c_str(), next_str(trace.next).c_str());
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace gallerywalk_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_gallerywalk() ( the gate 's
// shape ) -- the sibling usage files tuck their entries into
// namespaces , so the lift is needed .
using gallerywalk_usage::run_gallerywalk;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_gallerywalk(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_gallerywalk();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_GALLERYWALK_FILE_
