/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
// the shared SSA pipeline harness for the unit tests and the fuzzer .
// it builds a tiny event IR over the graph lib , runs the whole pipeline
//   CFG -> dominators ( multi entry ) -> dominance frontiers -> phi
//   placement -> rename -> { uninit analysis , const prop , DCE , trivial
//   phis , SSA destruction , live ranges , regalloc , debug remap }
// and evaluates the same program with an SSA interpreter and a destructed
// interpreter so every pass can be checked semantically .
#pragma once

// converted to mjz_lib/graph/test/ssa_pipeline.hpp from
// tests/ssa_pipeline.hpp : everything is verbatim ( namespace pi_ns
// stays at global scope -- its consumers use it unqualified ) ;
// only the include paths moved .

#include "../../alllib_import.hpp"
#include "../color.hpp"
#include "../opt/ssa_debug.hpp"
#include "../opt/ssa_opt.hpp"
#include "../ssa.hpp"
#include "../ssa_destruct.hpp"

using namespace mjz;
using namespace mjz::graph_ns;
inline static constexpr version_t pi_version_v{};

namespace pi_ns {

struct pi_event_t {
  uintlen_t source{};
  uintlen_t var{};
  bool reads{};
  bool writes{};
  uint32_t op{};
  uint64_t k{};
};
// ops :
//  0 : result = k            ( writes only )
//  1 : result = read         ( copy )
//  2 : result = read + k     ( add const )
//  3 : observable print      ( reads only , the DCE root )
//  4 : branch condition      ( reads only ; const value 0/1 selects the
//                              first/second out edge when the block has 2 )
inline constexpr uint32_t op_const_v = 0;
inline constexpr uint32_t op_copy_v = 1;
inline constexpr uint32_t op_add_v = 2;
inline constexpr uint32_t op_print_v = 3;
inline constexpr uint32_t op_branch_v = 4;

// tuple protocol : the lib's rename/events loops bind 4 names
// ( source , var , reads , writes ) on every event row .
template <size_t I>
  requires(I < 4)
constexpr uintlen_t get(const pi_event_t &e) noexcept {
  if constexpr (I == 0) {
    return e.source;
  } else if constexpr (I == 1) {
    return e.var;
  } else if constexpr (I == 2) {
    return e.reads ? 1u : 0u;
  } else {
    return e.writes ? 1u : 0u;
  }
}
} // namespace pi_ns

// tuple protocol : the lib's rename/events loops bind 4 names
// ( source , var , reads , writes ) on every event row . the std
// specializations live up here -- next to the type -- so every
// consumer below ( build ( ) 's calculate_*_blocks_of_var ,
// rename_ssa , the destruct/opt passes ) sees them before its own
// point of use ; a trailing one only works on compilers that defer
// function-template instantiation to the end of the TU .
namespace std {
template <>
struct tuple_size<pi_ns::pi_event_t> : std::integral_constant<size_t, 4> {};
template <size_t I> struct tuple_element<I, pi_ns::pi_event_t> {
  using type = mjz::uintlen_t;
};
} // namespace std

namespace pi_ns {
inline uint64_t pi_eval_event(const pi_event_t &e, uint64_t read) noexcept {
  switch (e.op) {
  case op_const_v:
    return e.k;
  case op_copy_v:
    return read;
  case op_add_v:
    return read + e.k;
  default:
    return read;
  }
}

struct pi_func_t {
  uintlen_t node_count{};
  std::vector<std::vector<uintlen_t>> succs{};
  std::vector<std::vector<pi_event_t>> events{};
  std::vector<uintlen_t> entries{};
  uintlen_t var_count{};
  // exceptional edge classes ( optional ) : class of ( from , to ) ;
  // class_count > 1 groups the pred edges per class .
  std::function<uintlen_t(uintlen_t, uintlen_t)> edge_class_of{};
  uintlen_t class_count_v = 1;

  // ------------- derived tables -------------
  traversal_result_t<pi_version_v> succs_f{}, preds_f{}, dom_forest_{}, df_{},
      phis_f{}, write_blocks_f{};
  std::vector<uintlen_t> succ_to_pred{}, idoms_{};
  uintlen_t source_count = 0;
  std::vector<uintlen_t> event_begin{};
  std::vector<uintlen_t> branch_source_of_block{};
  // rename capture :
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> read_reach{};
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> phi_operand{};
  std::map<uintlen_t, uintlen_t> phi_entry_reach{};
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> slot_fire_count{};

  void build() {
    succs_f = make_basic_forest<pi_version_v>(succs);
    auto [p0, bij0] = succs_f.make_inv_bij(node_count, false);
    preds_f = p0;
    succ_to_pred = bij0;
    if (class_count_v > 1) {
      // the lib's grouping primitive regroups ANY forest's rows : fed
      // the PRED forest it regroups the pred rows by class , which is
      // what rename_ssa's class aware phi operand slots need ( the
      // callback sees the full edge_id_t -- on the pred forest ,
      // .from = the block ( the row ) , .to = the pred node = the
      // CFG's edge source ) . the succ rows keep their order , so the
      // succ->pred bijection is remapped through old_edge_to_new ( old
      // pred edge id -> new pred edge id ) .
      grouped_ = make_edge_class_grouped_forest<pi_version_v>(
          preds_f,
          [&](edge_id_t<pi_version_v> edge_id) noexcept {
            return edge_class_of(+edge_id.to, +edge_id.from);
          },
          class_count_v);
      preds_f = grouped_->result;
      succ_to_pred = [&] {
        std::vector<uintlen_t> bij(succ_to_pred.size(), uintlen_t(-1));
        for (uintlen_t se = 0; se < succ_to_pred.size(); ++se)
          bij[se] = grouped_->old_edge_to_new[succ_to_pred[se]];
        return bij;
      }();
    }
    event_begin.assign(node_count + 1, 0);
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < node_count; ++b) {
      event_begin[b] = total;
      total += uintlen_t(events[b].size());
    }
    event_begin[node_count] = total;
    source_count = total;
    idoms_ = calculate_dominators_from_entries<pi_version_v>(
        std::vector<uintlen_t>(entries.begin(), entries.end()), succs_f);
    // the entries variant appends the synthetic root ( its own idom ) :
    // drop that last entry , the real blocks' dominators come first .
    idoms_.resize(node_count);
    dom_forest_ = make_dominator_forest_given_dominators<pi_version_v>(idoms_);
    df_ = calculate_dominance_frontiers_given_dominators<pi_version_v>(idoms_,
                                                                       preds_f);
    // write blocks per var : the lib's own calculator ( fix branch ) .
    write_blocks_f =
        calculate_write_blocks_of_var<pi_version_v>(var_count, events);
    phis_f = calculate_phis_of_block<pi_version_v>(
        df_, write_blocks_f,
        make_edgeless_view_of<pi_version_v>(write_blocks_f));
    // per block : the source of the branch condition event ( op 4 )
    branch_source_of_block.assign(node_count, uintlen_t(-1));
    for (uintlen_t b = 0; b < node_count; ++b)
      for (const pi_event_t &e : events[b])
        if (e.op == op_branch_v)
          branch_source_of_block[b] = e.source;
    rename();
  }

  // the lib's own grouping result type ( the pred side of
  // make_edge_class_grouped_forest ) .
  using grouped_preds_t = edge_class_grouped_t<pi_version_v>;
  std::optional<grouped_preds_t> grouped_{};

  uintlen_t event_id(uintlen_t block, uintlen_t event) const {
    return event_begin[block] + event;
  }
  uintlen_t phi_count() const { return phis_f.edge_count(); }
  uintlen_t phi_source(uintlen_t phi) const { return source_count + phi; }
  uintlen_t phi_var(uintlen_t phi) const { return phis_f.edges[phi]; }
  uintlen_t block_of_phi(uintlen_t phi) const {
    for (uintlen_t b = 0; b < node_count; ++b)
      for (uintlen_t row_phi : phis_f.index_range()[b])
        if (row_phi == phi)
          return b;
    return uintlen_t(-1);
  }

  void rename() {
    read_reach.clear();
    phi_operand.clear();
    phi_entry_reach.clear();
    slot_fire_count.clear();
    std::vector<uintlen_t> scratch{};
    // NOTE the write_count argument : rename_ssa wants the phi source
    // count budget ( source_count + phi count here ) for its scratch
    // bookkeeping ; the engine 's seats each take the LIVE current-defs
    // view first ( an iota_view stand-in in the requires clause ) and
    // the edge seats ride ONE bi_edge_id_t .
    rename_ssa<pi_version_v>(
        scratch, var_count, source_count, source_count, idoms_, dom_forest_,
        succs_f, preds_f, succ_to_pred, phis_f, events,
        /*set_phi_source (view , phi source , phi , block , reach , var)*/
        [&](auto &&, uintlen_t, uintlen_t phi, uintlen_t, uintlen_t reach,
            uintlen_t) noexcept { phi_entry_reach[phi] = reach; },
        /*set_phi_slot (view , phi , edge , pred_slot , reach , var)*/
        [&](auto &&, uintlen_t phi, bi_edge_id_t<pi_version_v> edge, uintlen_t,
            uintlen_t reach, uintlen_t) noexcept {
          phi_operand[{phi, edge.pred_index}] = reach;
          slot_fire_count[{phi, edge.succ_index}]++;
        },
        /*set_read_source (view , source , event , block , reach , var)*/
        [&](auto &&, uintlen_t, uintlen_t event, uintlen_t block,
            uintlen_t reach,
            uintlen_t) noexcept { read_reach[{block, event}] = reach; },
        /*set_write_source (view , source , event , block , var)*/
        [](auto &&, uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
        /*observe_node_event_begin_view (view , block)*/
        [](auto &&, uintlen_t) noexcept {},
        /*observe_node_event_end_view (view , block)*/
        [](auto &&, uintlen_t) noexcept {},
        /*observe_edge_view (view , edge , pred_slot)*/
        [](auto &&, bi_edge_id_t<pi_version_v>, uintlen_t) noexcept {},
        /*start_block*/ [](auto &&, uintlen_t) noexcept {},
        /*children_block*/ [](auto &&, uintlen_t) noexcept {},
        /*end_block*/ [](auto &&, uintlen_t) noexcept {},
        /*push_log / pop_log : def stack instrumentation hooks , unused
          here ( every seat is explicit -- the engine 's requires clause
          takes them all , no defaulted auto&& deduction needed ) . */
        [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {},
        [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {});
  }

  uintlen_t read_reach_of(uintlen_t block, uintlen_t event) const {
    auto it = read_reach.find({block, event});
    return (it == read_reach.end()) ? uintlen_t(-1) : it->second;
  }
  uintlen_t phi_operand_of(uintlen_t phi, uintlen_t pred_edge) const {
    auto it = phi_operand.find({phi, pred_edge});
    return (it == phi_operand.end()) ? uintlen_t(-1) : it->second;
  }

  // ------------- paths & interpreters -------------
  struct path_t {
    std::vector<uintlen_t> blocks{};
    std::vector<uintlen_t> in_edges{};  // edge INTO blocks[i] ( -1 entry )
    std::vector<uintlen_t> out_edges{}; // edge LEAVING blocks[i] ( -1 exit )
  };

  // walk from an entry choosing out edges by the policy callback
  // ( step , out_count ) -> chosen out edge position .
  path_t make_path(uintlen_t entry, const auto &choose,
                   uintlen_t max_steps = 64) const {
    path_t path{};
    uintlen_t current = entry;
    uintlen_t in_edge = uintlen_t(-1);
    for (uintlen_t step = 0; step < max_steps; ++step) {
      path.blocks.push_back(current);
      path.in_edges.push_back(in_edge);
      const auto &row = succs[current];
      if (row.empty()) {
        path.out_edges.push_back(uintlen_t(-1));
        break;
      }
      const uintlen_t position =
          choose(uintlen_t(path.blocks.size() - 1), uintlen_t(row.size()));
      // the row's first edge id : basic_index_range()[current].i
      uintlen_t succ_edge =
          uintlen_t(succs_f.basic_index_range()[current].i) + position;
      asserts(asserts.assume_rn, succ_edge < succs_f.edge_count() &&
                                     succs_f.edges[succ_edge] == row[position]);
      path.out_edges.push_back(succ_edge);
      in_edge = succ_edge;
      current = row[position];
    }
    return path;
  }

  // walk respecting branch conditions ( op 4 ) : a const 0/1 condition on a
  // 2-succ block selects the first/second out edge ; anything else takes
  // the given default chooser .
  path_t make_branching_path(uintlen_t entry, const auto &choose,
                             uintlen_t max_steps = 64) const {
    path_t path{};
    uintlen_t current = entry;
    uintlen_t in_edge = uintlen_t(-1);
    std::vector<uint64_t> values(source_count + phi_count() + 16, 0);
    for (uintlen_t step = 0; step < max_steps; ++step) {
      path.blocks.push_back(current);
      path.in_edges.push_back(in_edge);
      // entering : phi values from the taken in-edge
      if (in_edge != uintlen_t(-1)) {
        const uintlen_t pred_edge = succ_to_pred[in_edge];
        for (uintlen_t phi : phis_f.index_range()[current]) {
          const uintlen_t reach = phi_operand_of(phi, pred_edge);
          values[phi_source(phi)] =
              (reach == uintlen_t(-1)) ? 0 : values[reach];
        }
      }
      int64_t branch_value = -1;
      for (uintlen_t e = 0; e < events[current].size(); ++e) {
        const pi_event_t &ev = events[current][e];
        uint64_t read = 0;
        if (ev.reads) {
          const uintlen_t reach = read_reach_of(current, e);
          read = (reach == uintlen_t(-1)) ? 0 : values[reach];
        }
        values[ev.source] = pi_eval_event(ev, read);
        if (ev.op == op_branch_v)
          branch_value = int64_t(read);
      }
      const auto &row = succs[current];
      if (row.empty()) {
        path.out_edges.push_back(uintlen_t(-1));
        break;
      }
      uintlen_t position =
          choose(uintlen_t(path.blocks.size() - 1), uintlen_t(row.size()));
      if (branch_value >= 0 && row.size() == 2)
        position = uintlen_t(branch_value & 1);
      const uintlen_t succ_edge =
          uintlen_t(succs_f.basic_index_range()[current].i) + position;
      path.out_edges.push_back(succ_edge);
      in_edge = succ_edge;
      current = row[position];
    }
    return path;
  }

  // evaluate the SSA form along a path : prints + final values per var .
  void eval_ssa(const path_t &path,
                std::vector<std::pair<uintlen_t, uint64_t>> &prints,
                std::vector<uint64_t> &final_values) const {
    std::vector<uint64_t> values(source_count + phi_count() + 16, 0);
    for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
      const uintlen_t block = path.blocks[i];
      const uintlen_t in_edge = path.in_edges[i];
      if (in_edge != uintlen_t(-1)) {
        const uintlen_t pred_edge = succ_to_pred[in_edge];
        for (uintlen_t phi : phis_f.index_range()[block]) {
          const uintlen_t reach = phi_operand_of(phi, pred_edge);
          values[phi_source(phi)] =
              (reach == uintlen_t(-1)) ? 0 : values[reach];
        }
      }
      for (uintlen_t e = 0; e < events[block].size(); ++e) {
        const pi_event_t &ev = events[block][e];
        uint64_t read = 0;
        if (ev.reads) {
          const uintlen_t reach = read_reach_of(block, e);
          read = (reach == uintlen_t(-1)) ? 0 : values[reach];
        }
        if (ev.op == op_print_v) {
          prints.emplace_back(event_id(block, e), read);
          continue;
        }
        // every non print event's value is stored at its own source id (
        // even pure reads like branch conditions ) , matching the constant
        // propagation pass .
        values[ev.source] = pi_eval_event(ev, read);
      }
    }
    final_values = values;
  }

  // evaluate the destructed form along the same path ( identity locations )
  // using the edge copy program from destroy_ssa .
  void eval_destructed(
      const path_t &path,
      const std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>>
          &edge_copies,
      std::vector<std::pair<uintlen_t, uint64_t>> &prints,
      std::vector<uint64_t> &final_values) const {
    std::vector<uint64_t> values(source_count + phi_count() + 64, 0);
    for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
      const uintlen_t block = path.blocks[i];
      for (uintlen_t e = 0; e < events[block].size(); ++e) {
        const pi_event_t &ev = events[block][e];
        uint64_t read = 0;
        if (ev.reads) {
          const uintlen_t reach = read_reach_of(block, e);
          read = (reach == uintlen_t(-1)) ? 0 : values[reach];
        }
        if (ev.op == op_print_v) {
          prints.emplace_back(event_id(block, e), read);
          continue;
        }
        values[ev.source] = pi_eval_event(ev, read);
      }
      // leaving over the taken out edge : the sequential copy program .
      // the FINAL out edge is the cap-cut continuation -- its target
      // block is never entered on the recorded path , eval_ssa assigns
      // no phis there , so its copies stay unapplied ( the phi slots
      // keep the last RECORDED entry 's values on both walks ) .
      const uintlen_t out_edge = path.out_edges[i];
      if (out_edge == uintlen_t(-1) || i + 1 == path.blocks.size())
        continue;
      for (const auto &[dst, src] : edge_copies[out_edge])
        values[dst] = (src == uintlen_t(-1)) ? 0 : values[src];
    }
    final_values = values;
  }

  // run destroy_ssa with identity locations and collect the edge copies .
  // the round-8 extension : every observer callback is recorded IN
  // FULL and verified -- the critical edge hint stream against the
  // definitional gate ( the phi bearing target , the fan-out source ,
  // the multi pred target , the multi_dest rule ) , the copy stream 's
  // per move invariants ( the running sequence , the edge / phi / var
  // consistency , the identity locations , the temps only on the save
  // and the restore faces ) , the temp minting order and the removed
  // phi census ( every phi once , the block and the var along ) .
  // the API-break port ( 3f9f12d ) : the orchestrator speaks
  // locations NATIVELY now -- phi_source_of answers the phi 's OWN
  // slot ( source_count + phi under the identity model ) , the
  // operand lookup takes the ( succ , pred ) edge pair , and the temp
  // mint is the CLIENT 's : temp_callback returns the minted location
  // ( the old kernel-minted id space is the harness 's own choice to
  // reproduce ) .
  std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> destroy() const {
    std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> edge_copies(
        succs_f.edge_count());
    std::vector<std::array<uintlen_t, 4>> critical{};
    std::vector<std::array<uintlen_t, 3>> removed_phis{};
    std::vector<std::array<uintlen_t, 9>> copies{};
    // the cycle source info the temp callback receives ( one row per
    // minted temp : the locations of the cycle it breaks ) .
    std::vector<std::vector<uintlen_t>> temp_cycles{};
    std::vector<std::array<uintlen_t, 2>> temp_ids{};
    // the ELIDED cycles ( the -1 tell ) : one row per elision -- the
    // edge , the cycle 's members , the elision slot ( the out-of-
    // cycle dst the saves/restores ride instead of a minted temp ) .
    std::vector<std::array<uintlen_t, 3>> elisions{};
    const uintlen_t first_temp = source_count * 2 + phis_f.edge_count();
    auto [copy_count_ret, temps_ret] = destroy_ssa<pi_version_v>(
        succs_f, preds_f, succ_to_pred, phis_f,
        /*phi_operand_source_of*/
        [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
          return phi_operand_of(phi, edge.pred_index);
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
            uintlen_t phi, uintlen_t var, uintlen_t sequence) noexcept {
          edge_copies[edge.succ_index].emplace_back(dst, src);
          copies.push_back({dst, src, edge.succ_index, edge.pred_index,
                            edge.from, edge.to, phi, var, sequence});
        },
        /*temp_callback*/
        [&](bi_edge_id_t<pi_version_v> edge, auto &&cycle_locations,
            uintlen_t sequence) noexcept -> uintlen_t {
          // the body compiles for EVERY range face : the requires check
          // instantiates it with the dummy iota view too , and the
          // iterator-pair ctor chokes on the iota iterators ( libstdc++ )
          std::vector<uintlen_t> members{};
          for (uintlen_t v : cycle_locations)
            members.push_back(v);
          if (sequence == uintlen_t(-1)) {
            // THE ELISION TELL : no mint -- the cycle 's head value
            // escapes to an out-of-cycle dst ( the elision slot ) .
            // the head is the rotated first member ; the slot is the
            // head 's pair whose dst is NOT a cycle member .
            std::vector<std::pair<uintlen_t, uintlen_t>> pairs{};
            for (uintlen_t phi : phis_f.index_range()[size_t(edge.to)])
              pairs.push_back(
                  {source_count + phi, phi_operand_of(phi, edge.pred_index)});
            uintlen_t slot = uintlen_t(-1);
            for (const auto &[p_dst, p_src] : pairs) {
              bool dst_member = false;
              for (uintlen_t m : members)
                dst_member = dst_member || m == p_dst;
              if (members[size_t(0)] == p_src && !dst_member) {
                slot = p_dst;
                break;
              }
            }
            elisions.push_back({edge.succ_index, members[size_t(0)], slot});
            return uintlen_t(0);
          }
          temp_cycles.push_back(std::move(members));
          // the client 's mint : the old kernel id space , reproduced
          // ( sequential from the first free slot ) .
          const uintlen_t temp_id = first_temp + uintlen_t(temp_ids.size());
          temp_ids.push_back({temp_id, edge.succ_index});
          return temp_id;
        },
        /*remove_phi_callback*/
        [&](uintlen_t phi, uintlen_t block, uintlen_t var) noexcept {
          removed_phis.push_back({phi, block, var});
        });
    // THE CRITICAL SET : the definitional walk -- a phi bearing target
    // , a fan-out source ( 2+ succ edges ) , a multi pred target and
    // two or more DISTINCT valid targets ( the multi_dest rule ) . the
    // recorded stream IS the set , the order included ( the kernel 's
    // own row walk ) .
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
            want.push_back({succ_edge, succ_to_pred[succ_edge], from, to});
        }
      }
      asserts(asserts.assume_rn, critical == want);
    }
    // THE COPY STREAM : the sequence ordinals run 0 .. n - 1 , every
    // move 's edges agree with the forests ( the from owns the succ
    // edge , the to is its target , the pred bijection matches ) , the
    // phi serves the target 's own row , the var is the phi 's var ,
    // the dst is the phi 's identity location ( or a minted temp on
    // the save face ) , and the src is the operand 's location ( or a
    // minted temp on the restore face , or the none for an undefined
    // operand ) . the temp faces pair up : a temp dst saves a real
    // source , a temp src restores into the phi 's own slot .
    {
      const auto is_temp = [&](uintlen_t loc) noexcept {
        return first_temp <= loc && loc < first_temp + temp_ids.size();
      };
      std::vector<uintlen_t> edge_from(succs_f.edge_count(), uintlen_t(-1));
      for (uintlen_t from : succs_f.node_index_range())
        for (uintlen_t e : succs_f.basic_index_range()[from].iota())
          edge_from[e] = from;
      uintlen_t seq = 0;
      for (const auto &r : copies) {
        const uintlen_t dst = r[0], src = r[1], succ_edge = r[2],
                        pred_edge = r[3], from = r[4], to = r[5], phi = r[6],
                        var = r[7], sequence = r[8];
        asserts(asserts.assume_rn, sequence == seq);
        ++seq;
        asserts(asserts.assume_rn, succ_edge < succs_f.edge_count() &&
                                       edge_from[succ_edge] == from &&
                                       succs_f.edges[succ_edge] == to &&
                                       succ_to_pred[succ_edge] == pred_edge);
        if (phi == uintlen_t(-1)) {
          // the save face : the temp 's dst , a real source , and the
          // var face is the none too .
          asserts(asserts.assume_rn,
                  var == uintlen_t(-1) && is_temp(dst) && src != uintlen_t(-1));
          continue;
        }
        asserts(asserts.assume_rn, var == phis_f.edges[phi]);
        bool in_row = false;
        for (uintlen_t row_phi : phis_f.index_range()[to])
          in_row = in_row || row_phi == phi;
        asserts(asserts.assume_rn, in_row);
        const uintlen_t operand = phi_operand_of(phi, pred_edge);
        asserts(asserts.assume_rn, dst == source_count + phi || is_temp(dst));
        // the elision face : the restore may read THE ELISION SLOT ( an
        // out-of-cycle phi slot doubling as the save ) instead of a
        // minted temp -- the row 's phi must still read the elided
        // cycle 's head , and the save row must precede it .
        uintlen_t elision_head = uintlen_t(-2);
        for (const auto &el : elisions)
          if (el[0] == succ_edge && el[2] == src)
            elision_head = el[1];
        const bool reads_elision = elision_head != uintlen_t(-2);
        asserts(asserts.assume_rn,
                src == operand || src == uintlen_t(-1) || is_temp(src) ||
                    (reads_elision && elision_head == operand));
        if (reads_elision && src != operand) {
          bool save_seen = false;
          for (const auto &s : copies)
            if (s[2] == succ_edge && s[0] == src && s[8] < sequence) {
              save_seen = true;
              break;
            }
          asserts(asserts.assume_rn, save_seen);
        }
        if (is_temp(dst))
          asserts(asserts.assume_rn, !is_temp(src));
        if (is_temp(src))
          asserts(asserts.assume_rn, dst == source_count + phi);
      }
      asserts(asserts.assume_rn, seq == copies.size());
      asserts(asserts.assume_rn, uintlen_t(copies.size()) == copy_count_ret);
    }
    // THE TEMPS : the client mints sequentially from the first free
    // slot , each on a real succ edge , and every minted temp rode a REAL
    // cycle ( two or more locations -- the resolver breaks nothing
    // smaller ) . the orchestrator 's return is the COUNT now ( the
    // API break 's own second face ) .
    for (uintlen_t i = 0; i < temp_ids.size(); ++i) {
      asserts(asserts.assume_rn, temp_ids[i][0] == first_temp + i &&
                                     temp_ids[i][1] < succs_f.edge_count());
      asserts(asserts.assume_rn, temp_cycles[i].size() >= 2);
    }
    asserts(asserts.assume_rn, uintlen_t(temp_ids.size()) == temps_ret);
    // THE REMOVED PHI CENSUS : every phi exactly once , the kernel 's
    // own walk ( blocks ascending , the row order inside ) , the block
    // and the var along on every row .
    {
      uintlen_t i = 0;
      for (uintlen_t block : phis_f.node_index_range())
        for (uintlen_t phi : phis_f.index_range()[block]) {
          asserts(asserts.assume_rn,
                  i < removed_phis.size() && removed_phis[i][0] == phi &&
                      removed_phis[i][1] == block &&
                      removed_phis[i][2] == phis_f.edges[phi]);
          ++i;
        }
      asserts(asserts.assume_rn, i == removed_phis.size());
    }
    return edge_copies;
  }
};

// the shared example : a loop with a critical edge , an unreachable block
// and uninitialized-on-some-path variables ( see ssa_destruct_test.cpp for
// the picture ) .
inline pi_func_t make_default_pi_func() {
  pi_func_t f{};
  f.node_count = 7;
  f.var_count = 4;
  f.entries = {0};
  f.succs = {{1, 2}, {3}, {3, 4}, {5, 1}, {5}, {}, {0}};
  using ev = pi_event_t;
  f.events = {
      /* B0 */ {ev{0, 0, false, true, op_const_v, 7},
                ev{1, 1, false, true, op_const_v, 3}},
      /* B1 */
      {ev{2, 0, true, true, op_add_v, 10},
       ev{3, 0, true, false, op_print_v, 0}},
      /* B2 */ {ev{4, 1, true, true, op_add_v, 5}},
      /* B3 */
      {ev{5, 2, true, true, op_add_v, 1}, ev{6, 2, true, false, op_print_v, 0}},
      /* B4 */ {ev{7, 3, true, true, op_add_v, 100}},
      /* B5 */
      {ev{8, 3, true, false, op_print_v, 0},
       ev{9, 2, true, false, op_print_v, 0}},
      /* B6 */ {ev{10, 0, false, true, op_const_v, 99}},
  };
  f.build();
  return f;
}

} // namespace pi_ns
