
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

#ifndef MJZ_SRC_OPT_pressure_FILE_
#define MJZ_SRC_OPT_pressure_FILE_
#include "../csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

/* ===== the live range pressure profile ==================================
   THE MODEL : the client owns the time line ( 0 .. point_count ) and the
   live ranges : every range is one half open point interval [ begin , end )
   plus its use points ( the forest ' s row = the range ' s uses ) . the
   profile counts the ranges covering every point .                        */
template <version_t version_v = version_t{},
          usable_index_range_c<version_v> begins_t,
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
   than exist , the split - unhealable case ) .
   THE ENGINE : the event sweep . the covering count is incremental ( + 1 at
   every begin event , - 1 at every end event , a cut ' s victim re enters
   with + 1 at its resume — the resume is always a use point of the victim ,
   so the re entry rides the use events at the resume ) . the covering
   ranges sit in one max heap keyed ( next use desc , range id asc ) — the
   exact pick order of the old per point candidate sort . the keys stay
   exact for free : the sweep passes a use exactly when it passes its point
   , so the use event at p re keys every range read at p to its next use
   past p ( the lazy cursor budget — every use re keys once , the amortized
   O ( U log R ) ) , and a live entry 's key is always its first use at or
   after the current point . the pop discards the superseded entries ( the
   current key moved on ) and the ended or dead ones ( the resident window
   moved on ) ; a popped key equal to the point is the reload - holds - a -
   register case , and since it is the heap max while every live key is at
   least the point , it means no candidate remains — the false path . a cut
   decrements the count at the spot ( the split ' s + 1 lands at the resume
   , the dead tail ' s - 1 lands nowhere and its end event dies with it )
   . the fenwick and the per point candidate collect both dissolve :
   O ( ( R + U + C ) log R ) worst case , the pick sequence provably
   identical ( the refreshed heap top IS the sorted candidates head , the
   ties and the no candidate false path match ) . */
template <version_t version_v = version_t{},
          class R = std::span<const uintlen_t>,
          usable_index_range_c<version_v> begins_t,
          usable_index_range_c<version_v> ends_t>
MJZ_CX_FN bool calculate_live_range_splits(
    uintlen_t point_count, begins_t &&range_begins, ends_t &&range_ends,
    const basic_forest_t<version_v, R> &uses_of_range_,
    uintlen_t register_count, auto &&on_split) noexcept
  requires requires(uintlen_t range_index, uintlen_t cut_point,
                    uintlen_t resume_point) {
    {
      on_split(+range_index, +cut_point, +resume_point)
    } noexcept -> std::same_as<void>;
  }
{
  uintlen_t range_count = uses_of_range_.node_count();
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

  // the event lists , each sorted by its point once : the begins ( + 1 and
  // the first entry ) , the ends ( - 1 , dead tails cancel theirs ) , the
  // uses ( the re entry pass before the cut loop , the re key pass after
  // it ) . a range with an empty or inverted window covers nothing and
  // never joins the sweep .
  std::vector<pair_t<uintlen_t, uintlen_t>> begin_events{};
  std::vector<pair_t<uintlen_t, uintlen_t>> end_events{};
  std::vector<pair_t<uintlen_t, uintlen_t>> use_events{};
  begin_events.reserve(range_count);
  end_events.reserve(range_count);
  use_events.reserve(use_begin[range_count]);
  for (uintlen_t range = 0; range < range_count; range++) {
    if (resident_begin[range] >= resident_end[range])
      continue;
    begin_events.push_back(
        pair_t<uintlen_t, uintlen_t>{resident_begin[range], range});
    end_events.push_back(
        pair_t<uintlen_t, uintlen_t>{resident_end[range], range});
    for (uintlen_t i = use_begin[range]; i < use_begin[range + 1]; i++)
      use_events.push_back(pair_t<uintlen_t, uintlen_t>{use_flat[i], range});
  }
  const auto by_point = [](const pair_t<uintlen_t, uintlen_t> &a,
                           const pair_t<uintlen_t, uintlen_t> &b) noexcept {
    return a.first < b.first;
  };
  std::ranges::sort(begin_events, by_point);
  std::ranges::sort(end_events, by_point);
  std::ranges::sort(use_events, by_point);

  // the covering ranges in one max heap keyed ( next use desc , range id
  // asc ) — the exact pick order of the old per point candidate sort .
  // one entry per range is current : current_key carries its key , the
  // superseded pops discard on the mismatch .
  std::vector<pair_t<uintlen_t, uintlen_t>> heap{};
  heap.reserve(range_count);
  std::vector<uintlen_t> current_key(range_count, uintlen_t(-2));
  std::vector<uint8_t> awaiting_reentry(range_count, 0);
  auto entry_better = [](const pair_t<uintlen_t, uintlen_t> &a,
                         const pair_t<uintlen_t, uintlen_t> &b) noexcept {
    return a.first > b.first || (a.first == b.first && a.second < b.second);
  };
  auto heap_up = [&](uintlen_t i) noexcept {
    while (i) {
      const uintlen_t parent = (i - 1) / 2;
      if (!entry_better(heap[i], heap[parent]))
        break;
      std::swap(heap[i], heap[parent]);
      i = parent;
    }
  };
  auto heap_down = [&](uintlen_t i) noexcept {
    for (;;) {
      const uintlen_t left = i * 2 + 1;
      const uintlen_t right = left + 1;
      uintlen_t best = i;
      if (left < heap.size() && entry_better(heap[left], heap[best]))
        best = left;
      if (right < heap.size() && entry_better(heap[right], heap[best]))
        best = right;
      if (best == i)
        break;
      std::swap(heap[i], heap[best]);
      i = best;
    }
  };
  auto entry_push = [&](uintlen_t range, uintlen_t key) noexcept {
    current_key[range] = key;
    heap.push_back(pair_t<uintlen_t, uintlen_t>{key, range});
    heap_up(uintlen_t(heap.size() - 1));
  };
  auto heap_pop = [&]() noexcept {
    const pair_t<uintlen_t, uintlen_t> entry = heap[0];
    heap[0] = heap.back();
    heap.pop_back();
    if (!heap.empty())
      heap_down(0);
    return entry;
  };

  uintlen_t covering_count{};
  uintlen_t begin_cursor{};
  uintlen_t end_cursor{};
  uintlen_t reentry_cursor{};
  uintlen_t rekey_cursor{};
  for (uintlen_t point = 0; point < point_count; point++) {
    // the ends : a dead tailed range already paid its - 1 at the cut and
    // cancels its end event ( the resident end moved below the original ) .
    while (end_cursor < end_events.size() &&
           end_events[end_cursor].first == point) {
      const auto [end, range] = end_events[end_cursor++];
      if (resident_end[range] == end)
        covering_count--;
    }
    // the begins : + 1 and the first entry , keyed by the first use at or
    // after the begin ( a range read at its own begin point can never
    // relieve that point ) .
    while (begin_cursor < begin_events.size() &&
           begin_events[begin_cursor].first == point) {
      const auto [begin, range] = begin_events[begin_cursor++];
      covering_count++;
      entry_push(range, next_use_after(range, point));
    }
    // the re entries : the resume is a use point of the victim , so the
    // use event at it carries the + 1 ( the entry itself comes with the
    // re key pass below — the reload holds a register here , the range
    // can never relieve its own resume point ) .
    while (reentry_cursor < use_events.size() &&
           use_events[reentry_cursor].first == point) {
      const auto [use, range] = use_events[reentry_cursor++];
      if (awaiting_reentry[range]) {
        awaiting_reentry[range] = 0;
        covering_count++;
      }
    }
    // the cuts at this point , taken straight off the heap head — the
    // same order the old sorted candidate list gave .
    while (covering_count > register_count && !heap.empty()) {
      const auto [key, range] = heap_pop();
      // a superseded entry ( the current key moved on ) , an ended one (
      // the window moved past ) or a dead one ( the tail cut ) : drop it .
      if (key != current_key[range] || resident_begin[range] > point ||
          resident_end[range] <= point)
        continue;
      // the reload case : read here , never a relief here — and it is the
      // heap max while every live key sits at or after the point , so no
      // candidate remains : the false path .
      if (key == point)
        continue;
      // the victim : the count drops at the spot , the split 's + 1 lands
      // at the resume ( the re entry pass ) , the dead tail 's - 1 lands
      // nowhere and its end event is cancelled by the moved resident end .
      covering_count--;
      const uintlen_t resume =
          (key < resident_end[range]) ? key : uintlen_t(-1);
      on_split(+range, +point, +resume);
      current_key[range] = uintlen_t(-2);
      if (resume == uintlen_t(-1)) {
        resident_end[range] = point;
      } else {
        resident_begin[range] = resume;
        awaiting_reentry[range] = 1;
      }
    }
    if (covering_count > register_count)
      return false;
    // the re keys : the sweep passes a use exactly when it passes its
    // point , so re keying every live range read here keeps every key
    // exact — a live entry 's key is always its first use at or after the
    // current point ( the lazy cursor budget : every use re keys once ) .
    while (rekey_cursor < use_events.size() &&
           use_events[rekey_cursor].first == point) {
      const auto [use, range] = use_events[rekey_cursor++];
      if (resident_begin[range] <= point && point < resident_end[range])
        entry_push(range, next_use_after(range, point + 1));
    }
  }
  return true;
}
}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_pressure_FILE_
