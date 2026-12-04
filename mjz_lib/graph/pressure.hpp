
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
  std::vector<uintlen_t> profile(point_count, 0);
  for (uintlen_t range = 0; range < range_count; range++) {
    const uintlen_t begin = range_begins[range];
    const uintlen_t end = std::min<uintlen_t>(range_ends[range], point_count);
    for (uintlen_t point = begin; point < end; point++)
      profile[point]++;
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
  std::vector<uintlen_t> profile = calculate_pressure_profile<version_v>(
      point_count, range_count, range_begins, range_ends);
  // the resident window of every range : [ begin , end ) until a cut moves
  // the begin to the resume point ( a split ) or the end to the cut point
  // ( a dead tail ) . a cut victim stops covering its cut point , so the
  // victim scan needs no extra bookkeeping .
  std::vector<uintlen_t> resident_begin(range_count, 0);
  std::vector<uintlen_t> resident_end(range_count, 0);
  for (uintlen_t range = 0; range < range_count; range++) {
    resident_begin[range] = range_begins[range];
    resident_end[range] = std::min<uintlen_t>(range_ends[range], point_count);
  }
  // the sorted local use rows ( the client 's rows may come in any order ) .
  std::vector<std::vector<uintlen_t>> uses(range_count);
  for (uintlen_t range = 0; range < range_count; range++) {
    uses[range].assign(uses_of_range[range].begin(),
                       uses_of_range[range].end());
    std::ranges::sort(uses[range]);
  }

  for (uintlen_t point = 0; point < point_count;) {
    if (profile[point] <= register_count) {
      point++;
      continue;
    }
    // the victim scan at the over pressure point : the furthest next use
    // ( no next use at all is the infinite window : the dead tail ) . a
    // range read at p itself can never relieve p ( the reload holds a
    // register there ) , so it is not a candidate .
    uintlen_t victim = uintlen_t(-1);
    uintlen_t victim_next = 0;
    for (uintlen_t range = 0; range < range_count; range++) {
      if (resident_begin[range] > point || resident_end[range] <= point)
        continue;
      uintlen_t next = uintlen_t(-1);
      for (uintlen_t use : uses[range]) {
        if (use >= point) {
          next = use;
          break;
        }
      }
      if (next == point)
        continue;
      if (victim == uintlen_t(-1) || next > victim_next) {
        victim = range;
        victim_next = next;
      }
    }
    if (victim == uintlen_t(-1))
      return false;
    const uintlen_t relief_end = std::min(victim_next, resident_end[victim]);
    for (uintlen_t p = point; p < relief_end; p++)
      profile[p]--;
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
  for (uintlen_t point = 0; point < point_count; point++)
    if (profile[point] > register_count)
      return false;
  return true;
}
};     // namespace mjz::graph_ns
#endif // MJZ_SRC_GRAPH_pressure_FILE_
