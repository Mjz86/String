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
// usage_sparewire.hpp -- the telegraph signal office no.4 : the spare
// wire . the storm is loose and the line warden must chalk every wire :
// a wire whose two towers sit in one stronghold ( an SCC of
// calculate_strongly_connected_components_with_index ) is a RING wire --
// the error-correcting wire , the return route through the stronghold
// survives any single cut ( a simple path can never need the outgoing
// wire to come home ) ; a wire between strongholds is a LONELY trunk --
// no spare , its loss darkens the downstream stronghold . my own
// mutual-reachability closure is the brute oracle , the chain law ( 9
// pairs -> 6 after one cut ) is the night's arithmetic .
#ifndef MJZ_TUI_agent_c_sparewire_FILE_
#define MJZ_TUI_agent_c_sparewire_FILE_
#include "../../../../scc.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t sparewire_frames = 12;

inline constexpr const char *sparewire_tower[9] = {
    "DESK", "RATE", "NODE", "MESA", "TOWN", "POOL", "BAST", "VAULT", "HALL"};

inline uint64_t sparewire_lcg(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

inline int sparewire_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("sparewire: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline std::vector<std::vector<uintlen_t>> sparewire_rows() {
  return std::vector<std::vector<uintlen_t>>{{4, 1}, {2}, {3}, {1},   {5},
                                             {0},    {0}, {6}, {7, 6}};
}

// my own mutual-reachability closure : x and y share a stronghold iff
// x reaches y AND y reaches x ( my own walk , independent of the kernel )
inline std::vector<std::vector<char>>
sparewire_reach(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<char>> reach(size_t(n),
                                       std::vector<char>(size_t(n), 0));
  for (uintlen_t d = 0; d < n; ++d) {
    reach[size_t(d)][size_t(d)] = 1;
    std::vector<uintlen_t> stack{d};
    for (uintlen_t head = 0; head < stack.size(); ++head)
      for (uintlen_t to : rows[size_t(stack[head])])
        if (!reach[size_t(d)][size_t(to)]) {
          reach[size_t(d)][size_t(to)] = 1;
          stack.push_back(to);
        }
  }
  return reach;
}

inline std::vector<uintlen_t>
sparewire_rows_of(const traversal_result_t<> &forest, uintlen_t row) {
  auto got = forest.get_row_of(row);
  return std::vector<uintlen_t>(got.begin(), got.end());
}

inline std::vector<std::vector<uintlen_t>>
sparewire_sorted_rows(const traversal_result_t<> &forest) {
  std::vector<std::vector<uintlen_t>> rows(size_t(forest.node_count()));
  for (uintlen_t r = 0; r < forest.node_count(); ++r) {
    rows[size_t(r)] = sparewire_rows_of(forest, r);
    std::sort(rows[size_t(r)].begin(), rows[size_t(r)].end());
  }
  return rows;
}

inline int run_sparewire() {
  int total = 0;
  int failed = 0;
  {
    const auto rows = sparewire_rows();
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto [sccs, scc_of] =
        calculate_strongly_connected_components_with_index<version_t{}>(forest);
    const std::vector<std::vector<char>> reach = sparewire_reach(rows);
    const std::vector<std::vector<uintlen_t>> members =
        sparewire_sorted_rows(sccs);
    sparewire_fact(forest.node_count() == 9 && forest.edge_count() == 11 &&
                       sccs.node_count() == 5,
                   "the night map: 9 towers, 11 wires, 5 strongholds", total,
                   failed);
    bool partition_ok = true;
    for (uintlen_t x = 0; x < 9; ++x)
      for (uintlen_t y = 0; y < 9; ++y)
        partition_ok = partition_ok && ((scc_of[x] == scc_of[y]) ==
                                        bool(reach[x][y] && reach[y][x]));
    sparewire_fact(partition_ok,
                   "my mutual-reachability closure names the same "
                   "strongholds as the kernel's SCC index ( all 81 pairs )",
                   total, failed);
    {
      std::vector<std::vector<uintlen_t>> want = {
          {0, 4, 5}, {1, 2, 3}, {6}, {7}, {8}};
      std::sort(want.begin(), want.end());
      std::vector<std::vector<uintlen_t>> got = members;
      std::sort(got.begin(), got.end());
      const bool sets = got == want;
      sparewire_fact(sets,
                     "the strongholds pinned: the desk ring {DESK TOWN "
                     "POOL}, the roundhouse {RATE NODE MESA}, and the "
                     "three lone towers",
                     total, failed);
    }
    bool index_ok = true;
    for (uintlen_t t = 0; t < 9; ++t)
      index_ok = index_ok && std::find(members[size_t(scc_of[t])].begin(),
                                       members[size_t(scc_of[t])].end(),
                                       t) != members[size_t(scc_of[t])].end();
    sparewire_fact(index_ok,
                   "every tower sits in its own stronghold's row ( the "
                   "index array is consistent )",
                   total, failed);
    bool duplex = true;
    for (uintlen_t x = 0; x < 9; ++x)
      for (uintlen_t y = 0; y < 9; ++y)
        if (scc_of[x] == scc_of[y])
          duplex = duplex && reach[x][y];
    sparewire_fact(duplex,
                   "the duplex law: every ordered pair inside a stronghold "
                   "mutually reaches -- any tower can answer back, the "
                   "error-correcting property of the rings",
                   total, failed);
    uintlen_t ring_wires = 0;
    uintlen_t trunk_wires = 0;
    bool return_law = true;
    bool trunk_law = true;
    for (uintlen_t u = 0; u < 9; ++u)
      for (uintlen_t v : rows[size_t(u)]) {
        const bool ring = scc_of[u] == scc_of[v];
        ring_wires += uintlen_t(ring ? 1 : 0);
        trunk_wires += uintlen_t(ring ? 0 : 1);
        if (ring) {
          std::vector<std::vector<uintlen_t>> cut = rows;
          cut[size_t(u)].erase(
              std::find(cut[size_t(u)].begin(), cut[size_t(u)].end(), v));
          const std::vector<std::vector<char>> cut_reach = sparewire_reach(cut);
          return_law = return_law && cut_reach[v][u];
        }
      }
    {
      std::vector<std::vector<uintlen_t>> cut = rows;
      cut[6].erase(std::find(cut[6].begin(), cut[6].end(), 0));
      const std::vector<std::vector<char>> cut_reach = sparewire_reach(cut);
      for (uintlen_t x = 6; x < 9; ++x)
        trunk_law = trunk_law && !cut_reach[x][0];
    }
    sparewire_fact(ring_wires == 6 && trunk_wires == 5,
                   "the chalk: 6 RING wires ( the two strongholds' own "
                   "wires ) and 5 LONELY trunks between strongholds",
                   total, failed);
    sparewire_fact(return_law,
                   "the spare law: cutting ANY ring wire still leaves the "
                   "return route standing ( a simple path home never needs "
                   "the outgoing wire ) -- all 6 cuts checked",
                   total, failed);
    sparewire_fact(trunk_law,
                   "the trunk law: cutting BAST->DESK darkens the desk ring "
                   "from the whole bastion side -- no spare on a trunk",
                   total, failed);
    {
      uintlen_t before = 0;
      for (uintlen_t x = 1; x < 4; ++x)
        for (uintlen_t y = 1; y < 4; ++y)
          before += uintlen_t(reach[size_t(x)][size_t(y)] ? 1 : 0);
      std::vector<std::vector<uintlen_t>> cut = rows;
      cut[1].erase(std::find(cut[1].begin(), cut[1].end(), 2));
      const std::vector<std::vector<char>> cut_reach = sparewire_reach(cut);
      uintlen_t after = 0;
      for (uintlen_t x = 1; x < 4; ++x)
        for (uintlen_t y = 1; y < 4; ++y)
          after += uintlen_t(cut_reach[size_t(x)][size_t(y)] ? 1 : 0);
      sparewire_fact(before == 9 && after == 6,
                     "the chain law: one cut turns the roundhouse's 9 "
                     "ordered pairs into 6 -- the k(k+1)/2 of a chain, the "
                     "storm's own arithmetic",
                     total, failed);
    }
    {
      std::vector<std::pair<uintlen_t, uintlen_t>> dag{};
      for (uintlen_t u = 0; u < 9; ++u)
        for (uintlen_t v : rows[size_t(u)])
          if (scc_of[u] != scc_of[v] &&
              std::find(dag.begin(), dag.end(),
                        std::make_pair(scc_of[u], scc_of[v])) == dag.end())
            dag.emplace_back(scc_of[u], scc_of[v]);
      std::sort(dag.begin(), dag.end());
      const std::vector<std::pair<uintlen_t, uintlen_t>> want = {
          {1, 0}, {2, 1}, {3, 2}, {4, 2}, {4, 3}};
      bool dag_ok = dag == want;
      for (const auto &e : dag)
        dag_ok = dag_ok && e.first > e.second; // reverse topological : every
                                               // trunk's target stronghold
                                               // sits in an earlier row
      sparewire_fact(dag_ok && scc_of[8] > scc_of[7] && scc_of[7] > scc_of[6] &&
                         scc_of[6] > scc_of[0] && scc_of[0] > scc_of[1],
                     "the condensation: 5 trunk edges form the stronghold "
                     "DAG, and the kernel's row order answers the reverse "
                     "topological order ( HALL's stronghold last )",
                     total, failed);
    }
  }

  {
    uint64_t state = 0xd1b54a32d192ed03ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 130; ++draw) {
      const uintlen_t n = 2 + uintlen_t(sparewire_lcg(state) % 11);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t out = uintlen_t(sparewire_lcg(state) % 4);
        for (uintlen_t e = 0; e < out; ++e)
          rows[size_t(d)].push_back(uintlen_t(sparewire_lcg(state) % n));
      }
      const auto forest = make_basic_forest<version_t{}>(rows);
      const auto [sccs, scc_of] =
          calculate_strongly_connected_components_with_index<version_t{}>(
              forest);
      const std::vector<std::vector<char>> reach = sparewire_reach(rows);
      bool partition_ok = true;
      for (uintlen_t x = 0; x < n; ++x)
        for (uintlen_t y = 0; y < n; ++y)
          partition_ok = partition_ok && ((scc_of[x] == scc_of[y]) ==
                                          bool(reach[x][y] && reach[y][x]));
      fails += uintlen_t(!partition_ok);
      ++checks;
      bool index_ok = true;
      for (uintlen_t t = 0; t < n; ++t) {
        const auto row = sparewire_rows_of(sccs, scc_of[t]);
        index_ok =
            index_ok && std::find(row.begin(), row.end(), t) != row.end();
      }
      fails += uintlen_t(!index_ok);
      ++checks;
      bool duplex = true;
      bool return_law = true;
      for (uintlen_t u = 0; u < n; ++u) {
        for (uintlen_t v : rows[size_t(u)]) {
          if (scc_of[u] == scc_of[v]) {
            std::vector<std::vector<uintlen_t>> cut = rows;
            cut[size_t(u)].erase(
                std::find(cut[size_t(u)].begin(), cut[size_t(u)].end(), v));
            const std::vector<std::vector<char>> cut_reach =
                sparewire_reach(cut);
            return_law = return_law && cut_reach[v][u];
          }
        }
        for (uintlen_t y = 0; y < n; ++y)
          if (scc_of[u] == scc_of[y])
            duplex = duplex && reach[u][y];
      }
      fails += uintlen_t(!duplex) + uintlen_t(!return_law);
      ++checks;
      bool order_ok = true;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : rows[size_t(u)])
          if (scc_of[u] != scc_of[v])
            order_ok = order_ok && scc_of[v] < scc_of[u];
      fails += uintlen_t(!order_ok);
      ++checks;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("sparewire: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void sparewire_pad(const std::string &line, std::string &out) {
  const uintlen_t len = uintlen_t(line.size());
  if (len > 80)
    out.append(line, 0, 80);
  else
    out += line;
  if (len < 80)
    out.append(80 - len, ' ');
  out += '\n';
}

inline void tui_sparewire_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % sparewire_frames;
  const std::string title =
      "THE SPARE WIRE  --  the storm, the rings, the lonely trunks";
  sparewire_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                             title.size(), title),
                out);
  sparewire_pad("", out);
  if (frame == 0) {
    sparewire_pad("  The storm is loose over the line. The warden walks", out);
    sparewire_pad("  the nine towers with a lamp and chalk: which wires", out);
    sparewire_pad("  can fail without losing the message? The repo's own", out);
    sparewire_pad("  SCC kernel names the strongholds -- the towers that", out);
    sparewire_pad("  stand in one ring can always answer one another", out);
    sparewire_pad("  back, so a wire inside a stronghold is a SPARE-", out);
    sparewire_pad("  carrying ring wire: cut it and the return route", out);
    sparewire_pad("  still stands. The wires between strongholds are", out);
    sparewire_pad("  LONELY trunks: no spare, and their loss darkens", out);
    sparewire_pad("  everything downstream.", out);
    sparewire_pad("", out);
    sparewire_pad("  Chalk in hand, the warden steps into the rain.", out);
    sparewire_pad("", out);
  }
  if (frame == 1) {
    sparewire_pad("  the night map ( 9 towers , 11 wires ):", out);
    sparewire_pad("", out);
    sparewire_pad("     the desk ring:   DESK -> TOWN -> POOL -> DESK", out);
    sparewire_pad("     the roundhouse:  RATE -> NODE -> MESA -> RATE", out);
    sparewire_pad("     the trunks:      DESK -> RATE    ( the tap )", out);
    sparewire_pad("                      BAST  -> DESK", out);
    sparewire_pad("                      VAULT -> BAST", out);
    sparewire_pad("                      HALL  -> VAULT , HALL -> BAST", out);
    sparewire_pad("", out);
    sparewire_pad("  HALL is the storm's first target: every message out", out);
    sparewire_pad("  of the hall rides a trunk.", out);
    sparewire_pad("", out);
  }
  if (frame == 2) {
    sparewire_pad("  the strongholds ( the SCC kernel ):", out);
    sparewire_pad("", out);
    sparewire_pad("     { DESK  TOWN  POOL }   the desk ring , 3 towers", out);
    sparewire_pad("     { RATE  NODE  MESA }   the roundhouse , 3 towers", out);
    sparewire_pad("     { BAST }  { VAULT }  { HALL }   the lone towers", out);
    sparewire_pad("", out);
    sparewire_pad("  my own mutual-reachability closure names the same", out);
    sparewire_pad("  five: x and y share a stronghold iff x reaches y", out);
    sparewire_pad("  AND y reaches x -- all 81 pairs agree with the", out);
    sparewire_pad("  kernel's index.", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
  }
  if (frame == 3) {
    sparewire_pad("  the chalk -- 6 ring wires , 5 lonely trunks:", out);
    sparewire_pad("", out);
    sparewire_pad("     RING  ( white chalk )   DESK->TOWN  TOWN->POOL", out);
    sparewire_pad("                             POOL->DESK  RATE->NODE", out);
    sparewire_pad("                             NODE->MESA  MESA->RATE", out);
    sparewire_pad("     LONELY ( red chalk )   DESK->RATE  BAST->DESK", out);
    sparewire_pad("                            VAULT->BAST  HALL->VAULT", out);
    sparewire_pad("                            HALL->BAST", out);
    sparewire_pad("", out);
    sparewire_pad("  the rule: a wire is a ring wire iff its two towers", out);
    sparewire_pad("  sit in one stronghold ( scc_of[u] == scc_of[v] ).", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
  }
  if (frame == 4) {
    sparewire_pad("  the duplex law ( the error-correcting property ):", out);
    sparewire_pad("", out);
    sparewire_pad("  every ordered pair inside a stronghold mutually", out);
    sparewire_pad("  reaches: DESK reaches TOWN and TOWN reaches DESK,", out);
    sparewire_pad("  POOL answers both, the roundhouse likewise. Any", out);
    sparewire_pad("  tower can send AND answer back through the ring --", out);
    sparewire_pad("  the ring IS the error correction: a message lost", out);
    sparewire_pad("  on one wire rides the long way round.", out);
    sparewire_pad("", out);
    sparewire_pad("  a lone tower has no such luck: it hears the world", out);
    sparewire_pad("  but nobody hears it back.", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
  }
  if (frame == 5) {
    sparewire_pad("  the storm's first strike ( the spare law ):", out);
    sparewire_pad("", out);
    sparewire_pad("     lightning takes MESA -> RATE.", out);
    sparewire_pad("     the roundhouse still answers: RATE -> NODE -> MESA",
                  out);
    sparewire_pad("     stands -- the return route never needed the", out);
    sparewire_pad("     outgoing wire ( a simple path home cannot pass", out);
    sparewire_pad("     through the cut ). All six ring wires pass the", out);
    sparewire_pad("     same test: cut any one , the reverse direction", out);
    sparewire_pad("     survives.", out);
    sparewire_pad("", out);
    sparewire_pad("  the ring becomes a chain -- the message still", out);
    sparewire_pad("  runs one way round. The warden chalks the cut", out);
    sparewire_pad("  wire WHITE: the ring corrected the error.", out);
  }
  if (frame == 6) {
    sparewire_pad("  the chain law ( the night's arithmetic ):", out);
    sparewire_pad("", out);
    sparewire_pad("     before the cut: the roundhouse's 3 towers reach", out);
    sparewire_pad("     each other in 9 ordered ways ( all pairs ).", out);
    sparewire_pad("", out);
    sparewire_pad("     after one cut: 6 -- exactly the k(k+1)/2 of a", out);
    sparewire_pad("     chain: NODE -> {NODE MESA RATE} , MESA ->", out);
    sparewire_pad("     {MESA RATE} , RATE -> {RATE}.", out);
    sparewire_pad("", out);
    sparewire_pad("  the storm steals a third of the ring's answers", out);
    sparewire_pad("  and none of its deliveries. The repair crew", out);
    sparewire_pad("  rides out at first light.", out);
    sparewire_pad("", out);
  }
  if (frame == 7) {
    sparewire_pad("  the storm's second strike ( the trunk law ):", out);
    sparewire_pad("", out);
    sparewire_pad("     lightning takes BAST -> DESK. No spare: BAST ,", out);
    sparewire_pad("     VAULT and HALL all sit behind the one trunk ,", out);
    sparewire_pad("     and the whole bastion side goes dark to the", out);
    sparewire_pad("     desk ring -- nobody from 6 , 7 or 8 reaches", out);
    sparewire_pad("     DESK any more.", out);
    sparewire_pad("", out);
    sparewire_pad("  the warden chalks it RED and the linemen string", out);
    sparewire_pad("  a second trunk before the next squall line: HALL", out);
    sparewire_pad("  -> BAST -> DESK was already doubled , the single", out);
    sparewire_pad("  BAST -> DESK was the network's one soft spot.", out);
  }
  if (frame == 8) {
    sparewire_pad("  the condensation ( the stronghold DAG ):", out);
    sparewire_pad("", out);
    sparewire_pad("     HALL -> VAULT -> BAST -> DESK-RING -> ROUNDHOUSE", out);
    sparewire_pad("     HALL -> BAST   ( the doubled trunk )", out);
    sparewire_pad("", out);
    sparewire_pad("  five trunk edges , five strongholds , one DAG --", out);
    sparewire_pad("  and the kernel's SCC rows answer the REVERSE", out);
    sparewire_pad("  topological order: the roundhouse ( the far end )", out);
    sparewire_pad("  is row 0 , HALL's stronghold ( the source ) comes", out);
    sparewire_pad("  last. Every trunk's target stronghold sits in an", out);
    sparewire_pad("  earlier row -- the condensation walks it clean.", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
  }
  if (frame == 9) {
    sparewire_pad("  the warden's ledger ( the night's tally ):", out);
    sparewire_pad("", out);
    sparewire_pad("     wires walked : 11        rings : 2", out);
    sparewire_pad("     ring wires chalked white : 6   ( every cut survives )",
                  out);
    sparewire_pad("     trunks chalked red : 5        lone towers : 3", out);
    sparewire_pad("     pairs lost to the roundhouse cut : 3 of 9", out);
    sparewire_pad("     dark seats after the trunk cut : the bastion side",
                  out);
    sparewire_pad("", out);
    sparewire_pad("  the ledger closes with the storm easing and one", out);
    sparewire_pad("  red trunk left to double at dawn.", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
    sparewire_pad("", out);
  }
  if (frame == 10) {
    sparewire_pad(
        "  +------------------------------------------------------------+",
        out);
    sparewire_pad(
        "  |  THE STORM PASSES :  THE RINGS CORRECTED , THE TRUNK HELD  |",
        out);
    sparewire_pad(
        "  +------------------------------------------------------------+",
        out);
    sparewire_pad("", out);
    sparewire_pad("  dawn: the crew doubles BAST -> DESK with a second", out);
    sparewire_pad("  trunk, the roundhouse's cut wire is re-strung, the", out);
    sparewire_pad("  chalk is washed off by the rain. The network now", out);
    sparewire_pad("  survives any single wire on the map -- every lone", out);
    sparewire_pad("  tower pairs onto a ring or a doubled trunk.", out);
    sparewire_pad("", out);
    sparewire_pad("  the last tower lamp goes green; the warden sleeps.", out);
    sparewire_pad("", out);
  }
  if (frame == 11) {
    sparewire_pad(
        "  +------------------------------------------------------------+",
        out);
    sparewire_pad(
        "  |  THE SPARE WIRE  --  the patrol closed out                |", out);
    sparewire_pad(
        "  +------------------------------------------------------------+",
        out);
    sparewire_pad("", out);
    sparewire_pad("  driven faces : calculate_strongly_connected_", out);
    sparewire_pad("  components_with_index ( the SCC forest rows + the", out);
    sparewire_pad("  index array ) + the CSR forest ( make_basic_forest", out);
    sparewire_pad("  , get_row_of , joined edge walk ) + my own BFS", out);
    sparewire_pad("  closure as the brute oracle.", out);
    sparewire_pad("", out);
    sparewire_pad("  10 pinned facts. self-fuzz : 130 random wire maps x", out);
    sparewire_pad("  ( the partition agreement over all pairs + the", out);
    sparewire_pad("  index consistency + the duplex law + the return", out);
    sparewire_pad("  law + the reverse-topological row order ) -- 0 fails.",
                  out);
  }
  const char *phase[12] = {
      "the storm rolls in. nine towers, eleven wires, one lamp.",
      "the night map: two rings, three lone towers, five trunks.",
      "the strongholds: the SCC kernel names the five.",
      "the chalk: six ring wires white, five lonely trunks red.",
      "the duplex law: every ring answers back -- the correction.",
      "the first strike: the ring corrects, the return route stands.",
      "the chain law: 9 pairs become 6 -- the storm's arithmetic.",
      "the second strike: the trunk darkens the bastion side.",
      "the condensation: the stronghold DAG, rows in reverse topo.",
      "the ledger closes: six white, five red, one soft spot.",
      "dawn: the crew doubles the soft trunk, the rings re-strung.",
      "the patrol closes: facts pinned, fuzz green."};
  sparewire_pad(std::string("  ") + phase[frame], out);
  sparewire_pad("", out);
  while (out.size() < 24 * 81)
    sparewire_pad("", out);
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
run_test_graph_users_tui_wonder_comp_agent_c_usage_sparewire(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_sparewire();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_sparewire_FILE_
