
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

#ifndef MJZ_SRC_GRAPH_pressure_FILE_
#define MJZ_SRC_GRAPH_pressure_FILE_
#include "csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns {

/* ===== the live range pressure profile ==================================
   THE MODEL : the client owns the time line ( 0 .. point_count ) and the
   live ranges : every range is one half open point interval [ begin , end )
   plus its use points ( the forest ' s row = the range ' s uses ) . the
   profile counts the ranges covering every point .                        */
template <version_t version_v, usable_index_range_c<version_v> begins_t,
          usable_index_range_c<version_v> ends_t>
MJZ_CX_FN std::vector<uintlen_t>
calculate_pressure_profile(uintlen_t point_count, uintlen_t range_count,
                           begins_t &&range_begins,
                           ends_t &&range_ends) noexcept {
  // the difference array : every range marks its window in O ( 1 ) , one
  // prefix pass resolves the whole profile ( the old per point loop was
  // quadratic in the window span ) .
  std::vector<uintlen_t> profile(point_count, 0);
  std::vector<uintlen_t> delta(point_count + 1, 0);
  for (uintlen_t range = 0; range < range_count; range++) {
    const uintlen_t begin = range_begins[range];
    const uintlen_t end = std::min<uintlen_t>(range_ends[range], point_count);
    if (begin >= end)
      continue;
    delta[begin]++;
    delta[end]--;
  }
  uintlen_t running{};
  for (uintlen_t point = 0; point < point_count; point++) {
    running += delta[point];
    profile[point] = running;
  }
  return profile;
}

/* ===== the live range splitting at the pressure points ==================
   THE MODEL : register_count registers serve the ranges . while some point
   carries more live ranges than registers , the kernel picks the first
   over pressure point p and cuts the best victim there : the victim is the
   covering range whose next use after p lies furthest away ( the classic
   linear scan heuristic : the relief window ( p , next use ) is the widest )
   , ties by the lower range id . a victim with no use after p surrenders its
   dead tail outright ( a tail cut ) . a range whose only remaining use sits
   at p itself can never relieve p , and neither can the ranges already cut
   at p .
   THE ROWS : on_split ( range , cut point , resume point ) : the resident
   piece ends at the cut and the remainder re enters at the resume ( the
   dead tail form passes resume == uintlen_t ( -1 ) ) . the kernel replays
   every cut into its own profile , so the emitted plan is exactly the one
   the profile holds . returns true when the final pressure fits the
   register count ( false : some point needs more simultaneous registers
   than exist , the split - unhealable case ) .                              */
template <version_t version_v, class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> begins_t,
          usable_index_range_c<version_v> ends_t>
MJZ_CX_FN bool calculate_live_range_splits(
    uintlen_t point_count, uintlen_t range_count, begins_t &&range_begins,
    ends_t &&range_ends, const basic_forest_t<version_v, R> &uses_of_range_,
    uintlen_t register_count, auto &&on_split) noexcept requires
    requires(uintlen_t range_index, uintlen_t cut_point,
             uintlen_t resume_point) {
  { on_split(+range_index, +cut_point, +resume_point) }
  noexcept->std::same_as<void>;
}
{
  if (!range_count)
    return true;
  const auto uses_of_range = uses_of_range_.range();
  // the resident window of every range : [ begin , end ) until a cut moves
  // the begin to the resume point ( a split ) or the end to the cut point
  // ( a dead tail ) . a cut victim stops covering its cut point , so the
  // candidate collect needs no extra bookkeeping .
  std::vector<uintlen_t> resident_begin(range_count, 0);
  std::vector<uintlen_t> resident_end(range_count, 0);
  for (uintlen_t range = 0; range < range_count; range++) {
    resident_begin[range] = range_begins[range];
    resident_end[range] = std::min<uintlen_t>(range_ends[range], point_count);
  }
  // the sorted local use rows ( the client 's rows may come in any order ) :
  // one flat arena plus one offset per range — the bump allocator
  // discipline of the scc / dominator kernels ( the old nested vector per
  // range paid one allocation per range ) .
  std::vector<uintlen_t> use_begin(range_count + 1, 0);
  for (uintlen_t range = 0; range < range_count; range++)
    use_begin[range + 1] =
        use_begin[range] + uintlen_t(std::ranges::size(uses_of_range[range]));
  std::vector<uintlen_t> use_flat(use_begin[range_count], 0);
  for (uintlen_t range = 0; range < range_count; range++) {
    uintlen_t fill = use_begin[range];
    for (uintlen_t use : uses_of_range[range])
      use_flat[fill++] = use;
    std::ranges::sort(std::span(use_flat).subspan(
        use_begin[range], use_begin[range + 1] - use_begin[range]));
  }

  // the base profile ( the difference array build ) plus the cut window
  // deltas as a fenwick ( range add , point query ) : a cut decrements its
  // whole relief window in O ( log ) instead of a linear walk , and the
  // over pressure probe at every point is a point query .
  std::vector<uintlen_t> base = calculate_pressure_profile<version_v>(
      point_count, range_count, range_begins, range_ends);
  std::vector<uintlen_t> fenwick(point_count + 1, 0);
  auto fenwick_add = [&](uintlen_t index, uintlen_t value) noexcept {
    for (uintlen_t i = index + 1; i < fenwick.size(); i += i & uintlen_t(-i))
      fenwick[i] += value;
  };
  auto window_add = [&](uintlen_t begin, uintlen_t end,
                        uintlen_t value) noexcept {
    // profile [ begin , end ) += value ( the difference trick ) .
    if (begin >= end)
      return;
    fenwick_add(begin, value);
    fenwick_add(end, uintlen_t(-value));
  };
  auto profile_at = [&](uintlen_t point) noexcept {
    uintlen_t sum{};
    for (uintlen_t i = point + 1; i; i &= i - 1)
      sum += fenwick[i];
    return base[point] + sum;
  };

  // the next use probe : a per range cursor into the sorted flat use row ,
  // only ever moving forward ( the old scan rewalked the row from the
  // front for every candidate of every cut ) .
  std::vector<uintlen_t> use_ptr(range_count, 0);
  for (uintlen_t range = 0; range < range_count; range++)
    use_ptr[range] = use_begin[range];
  auto next_use_after = [&](uintlen_t range, uintlen_t point) noexcept {
    const uintlen_t row_end = use_begin[range + 1];
    while (use_ptr[range] < row_end && use_flat[use_ptr[range]] < point)
      use_ptr[range]++;
    return (use_ptr[range] < row_end) ? use_flat[use_ptr[range]]
                                      : uintlen_t(-1);
  };

  // the candidate scratch : one buffer , cleared per over pressure point
  // ( the old per point vector paid an allocation per cut site ) .
  std::vector<pair_t<uintlen_t, uintlen_t>> candidates{};
  candidates.reserve(range_count);

  for (uintlen_t point = 0; point < point_count;) {
    if (profile_at(point) <= register_count) {
      point++;
      continue;
    }
    // the candidates at the over pressure point , collected once and
    // ordered by ( furthest next use , lower range id ) — exactly the pick
    // order of the old per cut scan ( a range read at p itself can never
    // relieve p : the reload holds a register there , so it never becomes
    // a candidate ; its next use only moves when the point moves ) .
    candidates.clear();
    for (uintlen_t range = 0; range < range_count; range++) {
      if (resident_begin[range] > point || resident_end[range] <= point)
        continue;
      const uintlen_t next = next_use_after(range, point);
      if (next == point)
        continue;
      candidates.push_back(pair_t<uintlen_t, uintlen_t>{next, range});
    }
    std::ranges::sort(candidates, [](const auto &a, const auto &b) noexcept {
      if (a.first != b.first)
        return a.first > b.first;
      return a.second < b.second;
    });
    // the cuts at this point , taken from the ordered list : after a cut
    // the remaining candidates keep their covering status and their next
    // use ( only the victim left the window ) , so the order stays valid .
    uintlen_t candidate_head{};
    while (profile_at(point) > register_count &&
           candidate_head < candidates.size()) {
      const auto [victim_next, victim] = candidates[candidate_head++];
      const uintlen_t relief_end = std::min(victim_next, resident_end[victim]);
      window_add(point, relief_end, uintlen_t(-1));
      const uintlen_t resume =
          (victim_next < resident_end[victim]) ? victim_next : uintlen_t(-1);
      on_split(+victim, +point, +resume);
      if (resume == uintlen_t(-1)) {
        // the dead tail form : nothing re enters .
        resident_end[victim] = point;
      } else {
        resident_begin[victim] = resume;
      }
    }
    if (profile_at(point) > register_count)
      return false;
  }
  for (uintlen_t point = 0; point < point_count; point++)
    if (profile_at(point) > register_count)
      return false;
  return true;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_pressure_FILE_
