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

// the s57 round : the SSA destruction family 's own resolver face
// ( graph/ssa_destruct.hpp -- resolve_parallel_copies ) , its split
// plan ( calculate_edge_splits , folded in beside destroy_ssa ) , the
// plan 's APPLY face ( calculate_edge_split_graph -- the split
// graph rebuilt row by row and walked ) and destroy_ssa ITSELF on
// non-strict shapes ( the same-block phi swaps the strict rename face
// can never mint -- the temp save / restore path fires live ) . the
// resolver 's emission order is the SCC walk 's own ( the condensation
// in topological order , one temp per cyclic component , the pairs
// sorted by source ) -- the oracle is SEMANTIC ( the parallel
// assignment replay , every dst written once , the temps internal and
// minimal ) plus the COUNT contract ( the temp saves are one per
// cycle : the stats match the greedy reference walk ) ; the split
// plan and the split graph ride the definitional brute force ; the
// resolver 's pair / sequence faces and destroy_ssa 's five callback
// streams ( the critical hint set , the copy invariants , the temp
// pairing , the per edge replay , the removed phi census ) are
// recorded in full and verified -- no callback left ignored .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static constexpr uintlen_t fuzz_none_v = uintlen_t(-1);

static void s57_parallel_copies(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s57]\n");
  {
    // 57a. the sequentialization vs the greedy oracle : the ops stream
    // , the stats and the temp mint points match the reference walk
    // exactly ; the replay proves the parallel semantics .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t universe = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      // the dsts are UNIQUE ( the kernel 's contract : a parallel set
      // assigns every destination once ) -- draw without replacement ,
      // the count caps at the universe . the SOURCES draw freely (
      // many copies may read one location ) .
      std::vector<uintlen_t> used(universe, 0);
      uintlen_t count = uintlen_t(g_div.mod(rng(), 14, seed));
      count = std::min<uintlen_t>(count, universe);
      std::vector<pair_t<uintlen_t, uintlen_t>> pcs{};
      for (uintlen_t i = 0; i < count; i++) {
        uintlen_t d = uintlen_t(g_div.mod(rng(), universe, seed));
        while (used[d])
          d = uintlen_t((d + 1) % universe);
        used[d] = 1;
        // a fifth of the sources ride the none ( the undef face ) ; the
        // rest draw the plain universe ( self copies included -- the
        // drop path ) .
        const uintlen_t s = g_div.mod(rng(), 100, seed) < 20
                                ? fuzz_none_v
                                : uintlen_t(g_div.mod(rng(), universe, seed));
        pcs.push_back(pair_t<uintlen_t, uintlen_t>{d, s});
      }
      // the reference : the greedy walk , verbatim , as a COUNTER (
      // the emission order is the SCC walk 's own now -- the greedy
      // only owes the tallies : one temp per cycle , one zero per
      // undef , the self copies drop ) .
      struct ref_counts_t {
        uintlen_t temps{}, zeros{}, self_copies{};
      };
      const auto greedy = [&](ref_counts_t &gst) noexcept {
        std::vector<pair_t<uintlen_t, uintlen_t>> work = pcs;
        for (uintlen_t i = 0; i < work.size();) {
          if (work[i].first == work[i].second &&
              work[i].second != fuzz_none_v) {
            work.erase(work.begin() + std::ptrdiff_t(i));
            ++gst.self_copies;
          } else {
            ++i;
          }
        }
        while (!work.empty()) {
          bool progress = false;
          for (uintlen_t i = 0; i < work.size(); ++i) {
            const uintlen_t d = work[i].first;
            bool d_needed = false;
            for (const auto &pr : work)
              if (pr.second == d) {
                d_needed = true;
                break;
              }
            if (d_needed)
              continue;
            if (work[i].second == fuzz_none_v)
              ++gst.zeros;
            work.erase(work.begin() + std::ptrdiff_t(i));
            progress = true;
            break;
          }
          if (!progress && !work.empty()) {
            // the cycle from work [ 0 ] : the member chain . the
            // ELISION test -- some member 's value escapes to an
            // out-of-cycle dst ( a real pair reads it + writes outside
            // the cycle ) : the escape pair doubles as the save , NO
            // temp , the cycle resolves whole ( the counter tallies
            // nothing for the plain pairs ) .
            std::vector<uintlen_t> members{work[size_t(0)].first};
            pair_t<uintlen_t, uintlen_t> cur = work[size_t(0)];
            for (;;) {
              const uintlen_t src = cur.second;
              if (src == fuzz_none_v)
                break;
              bool closed = false;
              for (uintlen_t m : members)
                closed = closed || m == src;
              if (closed)
                break;
              uintlen_t j = uintlen_t(-1);
              for (uintlen_t q = 0; q < work.size(); ++q)
                if (work[size_t(q)].first == src) {
                  j = q;
                  break;
                }
              if (j == uintlen_t(-1))
                break;
              members.push_back(src);
              cur = work[size_t(j)];
            }
            bool way_out = false;
            for (const auto &pc : pcs) {
              bool reads_member = false, dst_member = false;
              for (uintlen_t m : members) {
                reads_member = reads_member || pc.second == m;
                dst_member = dst_member || pc.first == m;
              }
              way_out = way_out || (reads_member && !dst_member &&
                                    pc.second != fuzz_none_v);
            }
            if (way_out) {
              for (uintlen_t q = work.size(); q-- > 0;) {
                bool in_cycle = false;
                for (uintlen_t m : members)
                  in_cycle = in_cycle || work[size_t(q)].first == m;
                if (in_cycle)
                  work.erase(work.begin() + std::ptrdiff_t(q));
              }
              continue;
            }
            work[0].second = 10000 + gst.temps++; // the break 's temp
          }
        }
      };
      ref_counts_t want_st{};
      greedy(want_st);
      uintlen_t got_temps = 0;
      uintlen_t got_zeros = 0, got_self = 0;
      struct move_rec_t {
        uintlen_t dst{}, src{}, pair_i{}, seq{};
      };
      std::vector<move_rec_t> got_moves{};
      resolve_parallel_copies<pi_version_v>(
          uintlen_t(pcs.size()),
          [&](uintlen_t i) noexcept { return pcs[i].first; },
          [&](uintlen_t i) noexcept { return pcs[i].second; },
          [&](auto &&cycle_locations) noexcept {
            // the source info face : every location of the broken cycle
            // is a real source of the set ( the cycle members all hold
            // out-edges at the assignment graph ) .
            for (uintlen_t v : cycle_locations) {
              bool is_src = false;
              for (const auto &pc : pcs)
                is_src = is_src || (pc.second == v && pc.second != pc.first);
              if (!is_src)
                fail("pcopy-cycle-info", seed);
            }
            return 10000 + got_temps++;
          },
          [&](edge_id_t<pi_version_v> arc, uintlen_t seq) noexcept {
            got_moves.push_back(move_rec_t{arc.to, arc.from, arc.index, seq});
            if (arc.from == fuzz_none_v)
              ++got_zeros;
          },
          [](auto &&) noexcept {});
      for (const auto &pc : pcs)
        got_self +=
            uintlen_t(pc.first == pc.second && pc.second != fuzz_none_v);
      // THE COUNT CONTRACT : one temp per cycle , one zero per undef ,
      // the self copies drop -- the greedy reference walk agrees .
      if (got_temps != want_st.temps || got_zeros != want_st.zeros ||
          got_self != want_st.self_copies)
        fail("pcopy-counts", seed);
      // the op count : every kept pair emits once , plus one save per
      // broken cycle .
      if (got_moves.size() != pcs.size() - got_self + got_temps)
        fail("pcopy-size", seed);

      // the pair / sequence faces ( the round-8 extension ) : the
      // sequence runs the call ordinals , the none pair rides ONLY the
      // temp save ( the minted temp 's own dst , a real src ) , every
      // other move carries its original pair index with the pair 's
      // own dst , and the restore faces read the minted temp back .
      {
        std::vector<uintlen_t> pair_seen(pcs.size(), 0);
        uintlen_t seq = 0;
        for (const auto &mv : got_moves) {
          if (mv.seq != seq)
            fail("pcopy-sequence", seed);
          ++seq;
          const bool is_temp = mv.dst >= 10000 && mv.dst < 10000 + got_temps;
          const bool from_temp = mv.src >= 10000 && mv.src < 10000 + got_temps;
          if (mv.pair_i == fuzz_none_v) {
            if (!is_temp || mv.src == fuzz_none_v)
              fail("pcopy-save-face", seed);
            continue;
          }
          if (mv.pair_i >= pcs.size() || mv.dst != pcs[mv.pair_i].first)
            fail("pcopy-pair-dst", seed);
          // the elision face : the restore may read THE ELISION SLOT (
          // an out-of-cycle dst of a pair reading the same member this
          // row 's pair reads -- the escape pair doubles as the save ) .
          bool reads_elision = false;
          if (mv.src != pcs[mv.pair_i].second && !from_temp)
            for (const auto &pc : pcs)
              reads_elision = reads_elision ||
                              (pc.first == mv.src &&
                               pc.second == pcs[size_t(mv.pair_i)].second &&
                               pc.second != fuzz_none_v);
          if (mv.src != pcs[mv.pair_i].second && !from_temp && !reads_elision)
            fail("pcopy-pair-src", seed);
          const bool self = pcs[mv.pair_i].first == pcs[mv.pair_i].second &&
                            pcs[mv.pair_i].second != fuzz_none_v;
          if (self)
            fail("pcopy-self-emitted", seed);
          ++pair_seen[mv.pair_i];
        }
        for (uintlen_t i = 0; i < pcs.size(); ++i) {
          const bool self =
              pcs[i].first == pcs[i].second && pcs[i].second != fuzz_none_v;
          if (pair_seen[i] != (self ? 0u : 1u))
            fail("pcopy-pair-once", seed);
        }
        g_checks += uintlen_t(got_moves.size() + pcs.size() + 2);
      }
      // the semantic replay : every location the stream can touch is
      // collected up front , every location starts at its own identity
      // value , the moves apply in order , and every dst must end
      // holding its parallel source 's PRE-SEQUENCE value ( the temps
      // are internal -- they exist only inside the sequence ) .
      {
        std::vector<uintlen_t> locations{};
        for (const auto &pc : pcs) {
          locations.push_back(pc.first);
          if (pc.second != fuzz_none_v)
            locations.push_back(pc.second);
        }
        for (const auto &mv : got_moves) {
          locations.push_back(mv.dst);
          if (mv.src != fuzz_none_v)
            locations.push_back(mv.src);
        }
        std::ranges::sort(locations);
        locations.erase(std::unique(locations.begin(), locations.end()),
                        locations.end());
        const auto dense = [&locations](uintlen_t id) noexcept {
          return uintlen_t(std::ranges::lower_bound(locations, id) -
                           locations.begin());
        };
        std::vector<uintlen_t> initial(locations.size(), 0);
        for (uintlen_t i = 0; i < locations.size(); i++)
          initial[i] = 1 + i; // the identity start values
        std::vector<uintlen_t> vals = initial;
        std::vector<uintlen_t> writes(locations.size(), 0);
        for (const auto &mv : got_moves) {
          vals[dense(mv.dst)] =
              mv.src == fuzz_none_v ? uintlen_t(0) : vals[dense(mv.src)];
          ++writes[dense(mv.dst)];
        }
        for (const auto &pc : pcs)
          if (vals[dense(pc.first)] != (pc.second == fuzz_none_v
                                            ? uintlen_t(0)
                                            : initial[dense(pc.second)]))
            fail("pcopy-semantics", seed);
        // every real dst written exactly once , every temp exactly once .
        for (const auto &pc : pcs)
          if (!(pc.first == pc.second && pc.second != fuzz_none_v) &&
              writes[dense(pc.first)] != 1)
            fail("pcopy-single-write", seed);
        for (uintlen_t t = 0; t < got_temps; t++)
          if (writes[dense(10000 + t)] != 1)
            fail("pcopy-temp-write", seed);
        g_checks += uintlen_t(pcs.size() + got_temps + 4);
      }
      g_checks += uintlen_t(pcs.size() + 8);
    }

    // 57b. the critical edge split plan vs the definitional brute
    // force : the two callback faces over the forest -- every SPLIT
    // edge reports through edge_split_node_mapping ( from , to ,
    // edge_i , fresh ) , every other edge through edge_node_mapping
    // ( from , to , edge_i ) , the return the next fresh node id .
    // the fan-out gate itself ( has_many_valid_indices ) rides the
    // same rounds against its own definitional count ( two or more
    // DISTINCT valid targets ) .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      std::vector<std::vector<uintlen_t>> rows(nb);
      std::vector<uint8_t> has_phi(nb, 0);
      for (uintlen_t p = 0; p < nb; p++) {
        const uintlen_t fan =
            uintlen_t(g_div.mod(rng(), 4, seed)); // 0 .. 3 slots
        for (uintlen_t j = 0; j < fan; j++)
          rows[p].push_back(g_div.mod(rng(), 100, seed) < 15
                                ? fuzz_none_v
                                : uintlen_t(g_div.mod(rng(), nb + 2, seed)));
        has_phi[p] = uint8_t(g_div.mod(rng(), 100, seed) < 40);
      }
      const auto forest = make_basic_forest<pi_version_v>(rows);
      struct split_rec_t {
        uintlen_t from{}, to{}, edge_i{}, fresh{};
      };
      struct plain_rec_t {
        uintlen_t from{}, to{}, edge_i{};
      };
      std::vector<split_rec_t> got{};
      std::vector<plain_rec_t> got_plain{};
      const uintlen_t next = calculate_edge_splits<pi_version_v>(
          forest, has_phi,
          [&](edge_id_t<pi_version_v> edge_id, uintlen_t fresh) noexcept {
            got.push_back(
                split_rec_t{edge_id.from, edge_id.to, edge_id.index, fresh});
          },
          [&](edge_id_t<pi_version_v> edge_id) noexcept {
            got_plain.push_back(
                plain_rec_t{edge_id.from, edge_id.to, edge_id.index});
          });
      // the brute force : the definition , edge by edge ( the edge
      // ids are the forest 's own -- the row start plus the slot ) ;
      // every edge lands on exactly one of the two faces .
      std::vector<split_rec_t> want{};
      std::vector<plain_rec_t> want_plain{};
      uintlen_t edge_base = 0;
      for (uintlen_t p = 0; p < nb; p++) {
        const auto &row = rows[p];
        // the fan-out gate , definitional : count the DISTINCT valid
        // targets of the row ( the none never rides a target slot ) .
        std::vector<uintlen_t> seen{};
        for (const auto &t : row)
          if (t != fuzz_none_v && !std::ranges::count(seen, t))
            seen.push_back(t);
        // the kernel 's own gate face , on the forest 's row itself .
        if (has_many_valid_indices<pi_version_v>(forest.range()[p]) !=
            (seen.size() >= 2))
          fail("many-valid-indices", seed);
        const bool needs_split = seen.size() >= 2;
        for (uintlen_t j = 0; j < row.size(); j++) {
          const uintlen_t t = row[j];
          if (needs_split && t != fuzz_none_v && t < nb && has_phi[t])
            want.push_back(split_rec_t{p, t, edge_base + j, 0});
          else
            want_plain.push_back(plain_rec_t{p, t, edge_base + j});
        }
        edge_base += uintlen_t(row.size());
      }
      if (got.size() != want.size() || got_plain.size() != want_plain.size() ||
          next != nb + uintlen_t(want.size()) ||
          got.size() + got_plain.size() != edge_base)
        fail("splits-size", seed);
      for (uintlen_t i = 0; i < got.size() && i < want.size(); i++) {
        if (got[i].from != want[i].from || got[i].to != want[i].to ||
            got[i].edge_i != want[i].edge_i || got[i].fresh != nb + i)
          fail("splits-plan", seed);
      }
      for (uintlen_t i = 0; i < got_plain.size() && i < want_plain.size();
           i++) {
        if (got_plain[i].from != want_plain[i].from ||
            got_plain[i].to != want_plain[i].to ||
            got_plain[i].edge_i != want_plain[i].edge_i)
          fail("splits-plain", seed);
      }
      g_checks += uintlen_t(want.size() + want_plain.size() + 5);
    }

    // 57c. the split graph ( calculate_edge_split_graph ) : the same
    // random shapes , the plan APPLIED -- the definitional rebuild (
    // the split edges retargeted to their fresh blocks , the fresh
    // blocks single-edge rows appended in the plan 's own order ,
    // everything else verbatim , the none and the out-of-range
    // targets included ) against the kernel 's forest row by row ,
    // then the semantic walk : every original edge with a valid
    // target still reaches it ( the plain edges in one hop , the
    // split ones in two through a dedicated fresh block ) , and the
    // fresh blocks feed phi-bearing joins only .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      std::vector<std::vector<uintlen_t>> rows(nb);
      std::vector<uint8_t> has_phi(nb, 0);
      for (uintlen_t p = 0; p < nb; p++) {
        const uintlen_t fan =
            uintlen_t(g_div.mod(rng(), 4, seed)); // 0 .. 3 slots
        for (uintlen_t j = 0; j < fan; j++)
          rows[p].push_back(g_div.mod(rng(), 100, seed) < 15
                                ? fuzz_none_v
                                : uintlen_t(g_div.mod(rng(), nb + 2, seed)));
        has_phi[p] = uint8_t(g_div.mod(rng(), 100, seed) < 40);
      }
      const auto forest = make_basic_forest<pi_version_v>(rows);
      const uintlen_t E = forest.edge_count();
      struct split_rec_t {
        uintlen_t from{}, to{}, edge_i{}, fresh{}, new_edge{};
      };
      std::vector<split_rec_t> got{};
      uintlen_t plain_count = 0;
      const auto new_g = calculate_edge_split_graph<pi_version_v>(
          forest, has_phi,
          [&](edge_id_t<pi_version_v> edge_id, uintlen_t fresh,
              uintlen_t new_edge) noexcept {
            got.push_back(split_rec_t{edge_id.from, edge_id.to, edge_id.index,
                                      fresh, new_edge});
          },
          [&](edge_id_t<pi_version_v>) noexcept { ++plain_count; });
      // the definitional splits ( the 57b walk ) : p ascending , slot
      // ascending , the fan-out gate , the phi gate .
      std::vector<split_rec_t> want{};
      {
        uintlen_t edge_base = 0;
        for (uintlen_t p = 0; p < nb; p++) {
          const auto &row = rows[p];
          std::vector<uintlen_t> seen{};
          for (const auto &t : row)
            if (t != fuzz_none_v && !std::ranges::count(seen, t))
              seen.push_back(t);
          const bool needs_split = seen.size() >= 2;
          for (uintlen_t j = 0; j < row.size(); j++) {
            const uintlen_t t = row[j];
            if (needs_split && t != fuzz_none_v && t < nb && has_phi[t])
              want.push_back(split_rec_t{p, t, edge_base + j,
                                         nb + uintlen_t(want.size()),
                                         E + uintlen_t(want.size())});
          }
          edge_base += uintlen_t(row.size());
        }
      }
      // THE COUNTS : every edge on exactly one face , the fresh ids
      // and the new edge ids sequential in the plan 's order .
      if (got.size() != want.size() || plain_count != E - want.size())
        fail("split-graph-counts", seed);
      for (uintlen_t k = 0; k < got.size() && k < want.size(); k++)
        if (got[k].from != want[k].from || got[k].to != want[k].to ||
            got[k].edge_i != want[k].edge_i || got[k].fresh != want[k].fresh ||
            got[k].new_edge != want[k].new_edge)
          fail("split-graph-recs", seed);
      if (new_g.node_count() != nb + want.size() ||
          new_g.edge_count() != E + want.size())
        fail("split-graph-shape", seed);
      // THE ROWS : the definitional rebuild , row by row -- the split
      // slots retargeted to their fresh ids , the fresh rows appended
      // as single-edge tails .
      std::vector<std::vector<uintlen_t>> want_rows = rows;
      {
        uintlen_t ord = 0;
        for (uintlen_t p = 0; p < nb; p++) {
          std::vector<uintlen_t> seen{};
          for (const auto &t : rows[p])
            if (t != fuzz_none_v && !std::ranges::count(seen, t))
              seen.push_back(t);
          const bool needs_split = seen.size() >= 2;
          for (uintlen_t j = 0; j < rows[p].size(); j++) {
            const uintlen_t t = rows[p][j];
            if (needs_split && t != fuzz_none_v && t < nb && has_phi[t])
              want_rows[p][j] = nb + ord++;
          }
        }
        for (const auto &w : want)
          want_rows.push_back(std::vector<uintlen_t>{w.to});
      }
      const auto new_rows = new_g.range();
      for (uintlen_t u = 0; u < want_rows.size(); u++) {
        if (std::ranges::distance(new_rows[u]) != intlen_t(want_rows[u].size()))
          fail("split-graph-row-size", seed);
        uintlen_t j = 0;
        for (uintlen_t t : new_rows[u]) {
          if (j >= want_rows[u].size() || t != want_rows[u][j])
            fail("split-graph-row", seed);
          j++;
        }
      }
      // THE SEMANTIC WALK : every original edge with a valid target
      // still reaches it -- the plain edges in one hop , the split
      // ones in two through the fresh block ( its only succ , and the
      // in-degrees match the definitional rebuild : the stale
      // out-of-range edges may land on fresh ids , both sides count
      // them the same ) .
      std::vector<uintlen_t> in_deg(new_g.node_count(), 0);
      std::vector<uintlen_t> want_in_deg(new_g.node_count(), 0);
      for (uintlen_t u = 0; u < new_g.node_count(); u++)
        for (uintlen_t t : new_rows[u])
          if (t < in_deg.size())
            in_deg[t]++;
      for (uintlen_t u = 0; u < want_rows.size(); u++)
        for (uintlen_t t : want_rows[u])
          if (t < want_in_deg.size())
            want_in_deg[t]++;
      if (in_deg != want_in_deg)
        fail("split-graph-in-deg", seed);
      for (uintlen_t p = 0; p < nb; p++)
        for (uintlen_t j = 0; j < rows[p].size(); j++) {
          const uintlen_t t = rows[p][j];
          if (t == fuzz_none_v || t >= nb)
            continue; // the none and the out-of-range ride verbatim
          const uintlen_t via = want_rows[p][j];
          if (via == t) {
            if (!std::ranges::count(new_rows[p], t))
              fail("split-graph-direct", seed);
          } else {
            if (!std::ranges::count(new_rows[p], via))
              fail("split-graph-hop", seed);
            if (std::ranges::distance(new_rows[via]) != 1 ||
                !std::ranges::count(new_rows[via], t))
              fail("split-graph-fresh-row", seed);
            if (!has_phi[t] || in_deg[via] == 0)
              fail("split-graph-fresh-shape", seed);
          }
        }
      g_checks += uintlen_t(E + want.size() + 8);
    }

    // 57d. destroy_ssa itself on NON-STRICT shapes ( the round-8
    // callback extension ) : random CFGs with random phi rows whose
    // operands mix real sources , the none , and OTHER PHIS ' slots of
    // the SAME block ( the swap cycles the strict rename face can
    // never mint ) -- the full callback surface fires live : the
    // critical hint set vs its definitional gate , the copy stream 's
    // invariants ( the edges , the phi / var faces , the identity
    // locations , the save / restore pairing ) , the semantic replay
    // per edge ( the parallel assignment realized sequentially , the
    // temps internal ) , and the removed phi census .
    for (uintlen_t round = 0; round < 40; round++) {
      const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 7, seed));
      std::vector<std::vector<uintlen_t>> succs(nb);
      for (uintlen_t b = 0; b < nb; b++) {
        const uintlen_t fan = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t j = 0; j < fan; j++)
          succs[b].push_back(uintlen_t(g_div.mod(rng(), nb, seed)));
      }
      const uintlen_t source_count = uintlen_t(1 + g_div.mod(rng(), 5, seed));
      std::vector<std::vector<uintlen_t>> phis(nb);
      for (uintlen_t b = 0; b < nb; b++) {
        const uintlen_t pc = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t j = 0; j < pc; j++)
          phis[b].push_back(uintlen_t(g_div.mod(rng(), 4, seed))); // vars
      }
      const auto succs_f = make_basic_forest<pi_version_v>(succs);
      auto [preds_f, bij] = succs_f.make_inv_bij(nb, false);
      const auto phis_f = make_basic_forest<pi_version_v>(phis);
      const uintlen_t phi_total = phis_f.edge_count();
      // the phi id bases ( block order , row order ) .
      std::vector<uintlen_t> phi_base(nb + 1, 0);
      for (uintlen_t b = 0; b < nb; b++)
        phi_base[b + 1] = phi_base[b] + uintlen_t(phis[b].size());
      // the operand table : ( phi id , pred edge ) -> source . a fifth
      // rides the none , a third draws a SAME-BLOCK phi slot ( the
      // deliberate swap ) , the rest a real source .
      std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> operand{};
      for (uintlen_t b = 0; b < nb; b++)
        for (uintlen_t j = 0; j < phis[b].size(); j++)
          for (uintlen_t pe : preds_f.index_range()[b]) {
            const uintlen_t r = uintlen_t(g_div.mod(rng(), 100, seed));
            uintlen_t src = fuzz_none_v;
            if (r >= 20 && r < 50)
              src = source_count + phi_base[b] +
                    uintlen_t(g_div.mod(rng(), phis[b].size(), seed));
            else if (r >= 50)
              src = uintlen_t(g_div.mod(rng(), source_count, seed));
            operand[{phi_base[b] + j, pe}] = src;
          }
      const auto operand_of = [&](uintlen_t phi,
                                  uintlen_t pe) noexcept -> uintlen_t {
        auto it = operand.find({phi, pe});
        return it == operand.end() ? fuzz_none_v : it->second;
      };
      // the recorded streams .
      struct copy_rec_t {
        uintlen_t dst{}, src{}, succ_edge{}, pred_edge{}, from{}, to{}, phi{},
            var{}, seq{};
      };
      std::vector<copy_rec_t> copies{};
      std::vector<std::array<uintlen_t, 4>> critical{};
      std::vector<std::array<uintlen_t, 3>> removed{};
      std::vector<std::array<uintlen_t, 2>> temps{}; // ( id , succ_edge )
      std::vector<std::vector<uintlen_t>> temp_cycles{};
      // the elided cycles ( the -1 tell ) : { the edge , the head , the
      // elision slot } -- no mint , the saves/restores ride the slot .
      std::vector<std::array<uintlen_t, 3>> elisions{};
      const uintlen_t first_temp = source_count * 2 + phi_total;
      auto [copy_count_ret, temps_ret] = destroy_ssa<pi_version_v>(
          succs_f, preds_f, bij, phis_f,
          /*phi_operand_source_of*/
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
            return operand_of(phi, edge.pred_index);
          },
          /*phi_source_of*/
          [&](uintlen_t phi) noexcept { return source_count + phi; },
          /*critical_edge_callback*/
          [&](bi_edge_id_t<pi_version_v> edge) noexcept {
            critical.push_back(
                {edge.succ_index, edge.pred_index, edge.from, edge.to});
          },
          /*copy_callback*/
          [&](uintlen_t dst, uintlen_t src, bi_edge_id_t<pi_version_v> edge,
              uintlen_t phi, uintlen_t var, uintlen_t seq) noexcept {
            copies.push_back(copy_rec_t{dst, src, edge.succ_index,
                                        edge.pred_index, edge.from, edge.to,
                                        phi, var, seq});
          },
          /*temp_callback*/
          [&](bi_edge_id_t<pi_version_v> edge, auto &&cycle_locations,
              uintlen_t sequence) noexcept -> uintlen_t {
            std::vector<uintlen_t> members{};
            for (uintlen_t v : cycle_locations)
              members.push_back(v);
            if (sequence == fuzz_none_v) {
              // THE ELISION TELL : no mint -- the head 's value escapes
              // to an out-of-cycle dst ( the elision slot ) .
              uintlen_t slot = fuzz_none_v;
              for (uintlen_t phi : phis_f.index_range()[size_t(edge.to)]) {
                const uintlen_t op = operand_of(phi, edge.pred_index);
                if (op != members[size_t(0)] || op == fuzz_none_v)
                  continue;
                const uintlen_t dst = source_count + phi;
                bool dst_member = false;
                for (uintlen_t m : members)
                  dst_member = dst_member || m == dst;
                if (!dst_member) {
                  slot = dst;
                  break;
                }
              }
              elisions.push_back({edge.succ_index, members[size_t(0)], slot});
              return uintlen_t(0);
            }
            temp_cycles.push_back(std::move(members));
            // the client 's mint : the old kernel id space ,
            // sequential from the first free slot .
            const uintlen_t temp_id = first_temp + uintlen_t(temps.size());
            temps.push_back({temp_id, edge.succ_index});
            return temp_id;
          },
          /*remove_phi_callback*/
          [&](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
            removed.push_back({phi, block, var});
          });
      // THE CRITICAL SET : the definitional gate ( the phi bearing
      // target , the fan-out source , the multi pred target , the
      // multi_dest rule ) , the order included .
      {
        std::vector<std::array<uintlen_t, 4>> want{};
        for (uintlen_t from : succs_f.node_index_range()) {
          const bool multi_dest =
              has_many_valid_indices<pi_version_v>(succs_f.range()[from]);
          const auto succ_edges = succs_f.basic_index_range()[from];
          for (uintlen_t succ_edge : succ_edges.iota()) {
            const uintlen_t to = succs_f.edges[succ_edge];
            if (std::ranges::empty(phis_f.index_range()[to]))
              continue;
            if (succ_edges.n > 1 &&
                uintlen_t(std::ranges::size(preds_f.index_range()[to])) > 1 &&
                multi_dest)
              want.push_back({succ_edge, bij[succ_edge], from, to});
          }
        }
        if (critical != want)
          fail("destroy-critical-set", seed);
      }
      // THE COPY STREAM : the invariants ( the sequence , the edges ,
      // the phi / var faces , the identity locations , the save /
      // restore pairing ) and the per edge dst discipline .
      {
        std::vector<uintlen_t> edge_from(succs_f.edge_count(), fuzz_none_v);
        for (uintlen_t from : succs_f.node_index_range())
          for (uintlen_t e : succs_f.basic_index_range()[from].iota())
            edge_from[e] = from;
        const auto is_temp = [&](uintlen_t loc) noexcept {
          return first_temp <= loc && loc < first_temp + temps.size();
        };
        std::vector<uintlen_t> temp_writes(temps.size(), 0);
        std::vector<uintlen_t> temp_reads(temps.size(), 0);
        uintlen_t seq = 0;
        for (const auto &r : copies) {
          if (r.seq != seq)
            fail("destroy-sequence", seed);
          ++seq;
          if (edge_from[r.succ_edge] != r.from ||
              succs_f.edges[r.succ_edge] != r.to ||
              bij[r.succ_edge] != r.pred_edge)
            fail("destroy-edges", seed);
          if (r.phi == fuzz_none_v) {
            // the save face : the temp 's dst , a real src , the var
            // the none .
            if (r.var != fuzz_none_v || !is_temp(r.dst) || r.src == fuzz_none_v)
              fail("destroy-save-face", seed);
            ++temp_writes[r.dst - first_temp];
            continue;
          }
          if (r.var != phis_f.edges[r.phi])
            fail("destroy-var", seed);
          bool in_row = false;
          for (uintlen_t row_phi : phis_f.index_range()[r.to])
            in_row = in_row || row_phi == r.phi;
          if (!in_row)
            fail("destroy-phi-row", seed);
          const uintlen_t op = operand_of(r.phi, r.pred_edge);
          if (r.dst != source_count + r.phi && !is_temp(r.dst))
            fail("destroy-dst", seed);
          // the elision face : the restore may read THE ELISION SLOT (
          // an out-of-cycle phi slot doubling as the save ) -- the row
          // 's phi must still read the elided cycle 's head + the save
          // row must precede it .
          uintlen_t elision_head = uintlen_t(-2);
          for (const auto &el : elisions)
            if (el[0] == r.succ_edge && el[2] == r.src)
              elision_head = el[1];
          const bool reads_elision = elision_head != uintlen_t(-2);
          if (r.src != op && r.src != fuzz_none_v && !is_temp(r.src) &&
              !(reads_elision && elision_head == op))
            fail("destroy-src", seed);
          if (reads_elision && r.src != op) {
            bool save_seen = false;
            for (const auto &s : copies)
              if (s.succ_edge == r.succ_edge && s.dst == r.src &&
                  s.seq < r.seq) {
                save_seen = true;
                break;
              }
            if (!save_seen)
              fail("destroy-elision-save", seed);
          }
          if (is_temp(r.src)) {
            if (r.dst != source_count + r.phi)
              fail("destroy-restore-face", seed);
            ++temp_reads[r.src - first_temp];
          }
          if (is_temp(r.dst))
            fail("destroy-temp-dst-pair", seed);
        }
        if (seq != copies.size() || uintlen_t(copies.size()) != copy_count_ret)
          fail("destroy-count", seed);
        // every temp saved exactly once and restored at least once .
        for (uintlen_t t = 0; t < temps.size(); ++t)
          if (temp_writes[t] != 1 || temp_reads[t] < 1)
            fail("destroy-temp-pairing", seed);
        for (uintlen_t i = 0; i < temps.size(); ++i)
          if (temps[i][0] != first_temp + i ||
              temps[i][1] >= succs_f.edge_count() || temp_cycles[i].size() < 2)
            fail("destroy-temp-shape", seed);
        if (uintlen_t(temps.size()) != temps_ret)
          fail("destroy-temps-ret", seed);
      }
      // THE SEMANTIC REPLAY : per succ edge with a phi bearing target
      // , the sequential program ( the recorded moves in call order )
      // realizes the parallel assignment { phi slot := operand } --
      // every phi slot ends holding its operand 's PRE value , the
      // none reads zero , and only the phi slots and the temps are
      // ever written .
      {
        const uintlen_t loc_count = first_temp + uintlen_t(temps.size());
        const auto is_temp_loc = [&](uintlen_t loc) noexcept {
          return first_temp <= loc && loc < loc_count;
        };
        std::vector<uintlen_t> pre(loc_count, 0);
        for (uintlen_t i = 0; i < loc_count; i++)
          pre[i] = 1 + i;
        std::vector<std::vector<const copy_rec_t *>> per_edge(
            succs_f.edge_count());
        for (const auto &r : copies)
          per_edge[r.succ_edge].push_back(&r);
        for (uintlen_t e = 0; e < succs_f.edge_count(); e++) {
          const uintlen_t to = succs_f.edges[e];
          if (per_edge[e].empty()) {
            // the all-self program is legal ( every phi reads its own
            // slot -- nothing to move ) : anything else must emit .
            for (uintlen_t phi : phis_f.index_range()[to])
              if (operand_of(phi, bij[e]) != source_count + phi)
                fail("destroy-empty-program", seed);
            continue;
          }
          if (std::ranges::empty(phis_f.index_range()[to]))
            fail("destroy-program-no-phi", seed);
          std::vector<uintlen_t> vals = pre;
          std::vector<uint8_t> wrote(loc_count, 0);
          for (const copy_rec_t *r : per_edge[e]) {
            if (r->dst >= loc_count ||
                (r->src != fuzz_none_v && r->src >= loc_count))
              fail("destroy-replay-loc", seed);
            vals[r->dst] = r->src == fuzz_none_v ? uintlen_t(0) : vals[r->src];
            wrote[r->dst] = 1;
          }
          for (uintlen_t phi : phis_f.index_range()[to]) {
            const uintlen_t op = operand_of(phi, bij[e]);
            const uintlen_t want = op == fuzz_none_v ? uintlen_t(0) : pre[op];
            if (vals[source_count + phi] != want)
              fail("destroy-replay", seed);
            const bool self = op == source_count + phi;
            if (!self && !wrote[source_count + phi])
              fail("destroy-replay-write", seed);
          }
          for (uintlen_t loc = 0; loc < loc_count; loc++)
            if (wrote[loc] &&
                !(source_count <= loc && loc < source_count + phi_total) &&
                !is_temp_loc(loc))
              fail("destroy-replay-dst-discipline", seed);
        }
      }
      // THE REMOVED PHI CENSUS : every phi once , the block order ,
      // the block and the var along .
      {
        uintlen_t i = 0;
        for (uintlen_t block : phis_f.node_index_range())
          for (uintlen_t phi : phis_f.index_range()[block]) {
            if (i >= removed.size() || removed[i][0] != phi ||
                removed[i][1] != block || removed[i][2] != phis_f.edges[phi])
              fail("destroy-removed-census", seed);
            ++i;
          }
        if (i != removed.size())
          fail("destroy-removed-count", seed);
      }
      g_checks += uintlen_t(copies.size() + critical.size() + removed.size() +
                            temps.size() * 2 + 10);
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_ssa_destruct_s57_parallel_copies(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s57_parallel_copies",
      [](fn::fuzz_state_t &st) { fn::s57_parallel_copies(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_destruct_s57_parallel_copies_FILE_
