#include <dak/tiling/mosaic_unit.h>

#include <algorithm>
#include <utility>

namespace dak
{
   namespace tiling
   {
      mosaic_unit_t::mosaic_unit_t(const std::shared_ptr<const tiling_t>& a_tiling, const edges_map_t& a_unit_map)
         : tiling(a_tiling), unit_map(a_unit_map)
      {
         if (tiling)
         {
            tiling->neighbourhood([&copies = copies](const tiling_t&, const tiling_placement_t& placement)
            {
               copies.emplace_back(placement);
            });
         }

         unit_copy = find_copy(0, 0);
         if (unit_copy == none)
         {
            unit_copy = copies.size();
            copies.emplace_back();
         }

         // Build the neighbourhood from copies of the unit.
         //
         // Note: the unit itself is not transformed so that its edges
         //       are exactly the same in the two maps.
         const edges_map_t::edges_t& unit_edges = unit_map.all();

         neighbourhood_map.reserve(unit_edges.size() * copies.size());
         neighbourhood_map.begin_merge_non_overlapping();
         for (size_t copy_index = 0; copy_index < copies.size(); ++copy_index)
         {
            if (copy_index == unit_copy)
               neighbourhood_map.merge_non_overlapping(unit_map);
            else
               neighbourhood_map.merge_non_overlapping(unit_map.apply(copies[copy_index].trf));
         }
         neighbourhood_map.end_merge_non_overlapping();

         // Find where each edge of each copy ended-up in the neighbourhood.
         const edges_map_t::edges_t& edges = neighbourhood_map.all();

         my_edge_copies.assign(edges.size(), none);
         my_unit_edges.assign(edges.size(), none);
         my_copied_edges.assign(copies.size(), std::vector<size_t>(unit_edges.size(), none));

         for (size_t copy_index = 0; copy_index < copies.size(); ++copy_index)
         {
            for (size_t unit_edge_index = 0; unit_edge_index < unit_edges.size(); ++unit_edge_index)
            {
               const edge_t& unit_edge = unit_edges[unit_edge_index];
               const size_t edge_index = find_edge(copy_index == unit_copy ? unit_edge : unit_edge.apply(copies[copy_index].trf));
               if (edge_index == none)
                  continue;

               my_edge_copies[edge_index] = copy_index;
               my_unit_edges[edge_index] = unit_edge_index;
               my_copied_edges[copy_index][unit_edge_index] = edge_index;
            }
         }

         // Find which copies are adjacent to each other.
         //
         // A copy is adjacent to another if it is placed, relative to that
         // other copy, like one of the copies adjacent to the unit.
         my_copy_sees_copy.assign(copies.size(), std::vector<bool>(copies.size(), false));
         for (size_t copy_index = 0; copy_index < copies.size(); ++copy_index)
         {
            const transform_t to_copy = copies[copy_index].trf.invert();
            for (size_t other_copy_index = 0; other_copy_index < copies.size(); ++other_copy_index)
            {
               const transform_t relative_trf = to_copy.compose(copies[other_copy_index].trf);
               for (const tiling_placement_t& copy : copies)
               {
                  if (copy.trf == relative_trf)
                  {
                     my_copy_sees_copy[copy_index][other_copy_index] = true;
                     break;
                  }
               }
            }
         }

         // Count the connections of each edge.
         //
         // The edges of the unit are entirely surrounded, so they have all their
         // connections. The edges of the other copies might be missing some,
         // so they use the count of the unit edge they are a copy of.
         std::vector<size_t> counts_in_neighbourhood(edges.size(), 0);
         for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
            counts_in_neighbourhood[edge_index] = neighbourhood_map.outbounds(edges[edge_index].p1).size();

         my_connection_counts = counts_in_neighbourhood;
         for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
         {
            const size_t unit_edge_index = my_unit_edges[edge_index];
            if (unit_edge_index == none)
               continue;

            const size_t owned_edge_index = my_copied_edges[unit_copy][unit_edge_index];
            if (owned_edge_index == none)
               continue;

            my_connection_counts[edge_index] = counts_in_neighbourhood[owned_edge_index];
         }
      }

      size_t mosaic_unit_t::find_edge(const edge_t& edge) const
      {
         const edges_map_t::edges_t& edges = neighbourhood_map.all();
         const auto iter = std::lower_bound(edges.begin(), edges.end(), edge);
         if (iter == edges.end() || *iter != edge)
            return none;
         return iter - edges.begin();
      }

      std::vector<size_t> mosaic_unit_t::find_polygon_edges(const polygon_t& polygon) const
      {
         std::vector<size_t> edge_indices;

         const std::vector<point_t>& points = polygon.points;
         edge_indices.reserve(points.size());
         for (size_t i = 0; i < points.size(); ++i)
            edge_indices.emplace_back(find_edge(edge_t(points[i], points[(i + 1) % points.size()])));

         return edge_indices;
      }

      size_t mosaic_unit_t::find_copy(int index_1, int index_2) const
      {
         for (size_t copy_index = 0; copy_index < copies.size(); ++copy_index)
            if (copies[copy_index].index_1 == index_1 && copies[copy_index].index_2 == index_2)
               return copy_index;
         return none;
      }

      size_t mosaic_unit_t::find_edge_in_relative_copy(size_t edge_index, int relative_index_1, int relative_index_2) const
      {
         const size_t copy_index = my_edge_copies[edge_index];
         const size_t unit_edge_index = my_unit_edges[edge_index];
         if (copy_index == none || unit_edge_index == none)
            return none;

         const tiling_placement_t& copy = copies[copy_index];
         const size_t other_copy_index = find_copy(copy.index_1 + relative_index_1, copy.index_2 + relative_index_2);
         if (other_copy_index == none)
            return none;

         return my_copied_edges[other_copy_index][unit_edge_index];
      }

      bool mosaic_unit_t::owns_edges(const std::vector<size_t>& edge_indices) const
      {
         // Find the copies that have edges in the group.
         std::vector<bool> is_copy_in_group(copies.size(), false);
         for (const size_t edge_index : edge_indices)
            if (edge_index != none && my_edge_copies[edge_index] != none)
               is_copy_in_group[my_edge_copies[edge_index]] = true;

         // Find the copies that see all the copies of the group.
         std::vector<bool> can_copy_own(copies.size(), false);
         for (size_t copy_index = 0; copy_index < copies.size(); ++copy_index)
         {
            if (!is_copy_in_group[copy_index])
               continue;

            can_copy_own[copy_index] = true;
            for (size_t other_copy_index = 0; other_copy_index < copies.size(); ++other_copy_index)
               if (is_copy_in_group[other_copy_index] && !my_copy_sees_copy[copy_index][other_copy_index])
                  can_copy_own[copy_index] = false;
         }

         if (!can_copy_own[unit_copy])
            return false;

         // Find the lowest unit edge among the copies that can own the group.
         size_t lowest_unit_edge = none;
         for (const size_t edge_index : edge_indices)
            if (edge_index != none && my_edge_copies[edge_index] != none && can_copy_own[my_edge_copies[edge_index]])
               lowest_unit_edge = std::min(lowest_unit_edge, my_unit_edges[edge_index]);

         for (const size_t edge_index : edge_indices)
            if (edge_index != none && my_unit_edges[edge_index] == lowest_unit_edge && owns_edge(edge_index))
               return true;

         return false;
      }

      std::pair<bool, bool> mosaic_unit_t::find_alternation(size_t edge_index, const std::function<int(size_t)>& get_state) const
      {
         const int state = get_state(edge_index);
         const size_t copy_index = my_edge_copies[edge_index];
         const size_t unit_edge_index = my_unit_edges[edge_index];
         if (state < 0 || copy_index == none || unit_edge_index == none)
            return std::pair<bool, bool>(false, false);

         // Compare with the state of the edge in each of the other copies.
         // Only the parity of the difference of indices matters.
         //
         // The counts are indexed by the parity of the two indices,
         // then by the fact that the state is the same or not.
         int counts[2][2][2] = { };
         const tiling_placement_t& copy = copies[copy_index];
         for (size_t other_copy_index = 0; other_copy_index < copies.size(); ++other_copy_index)
         {
            if (other_copy_index == copy_index)
               continue;

            const size_t other_edge_index = my_copied_edges[other_copy_index][unit_edge_index];
            if (other_edge_index == none)
               continue;

            const int other_state = get_state(other_edge_index);
            if (other_state < 0)
               continue;

            const tiling_placement_t& other_copy = copies[other_copy_index];
            const int parity_1 = (other_copy.index_1 - copy.index_1) & 1;
            const int parity_2 = (other_copy.index_2 - copy.index_2) & 1;
            counts[parity_1][parity_2][other_state != state ? 1 : 0] += 1;
         }

         // Find which of the four possible alternations contradicts the fewest
         // copies. When equal, we prefer the one that alternates the least.
         std::pair<bool, bool> best(false, false);
         int best_errors = -1;
         for (const auto& alternation : { std::pair<bool, bool>(false, false), std::pair<bool, bool>(true, false),
                                          std::pair<bool, bool>(false, true),  std::pair<bool, bool>(true, true) })
         {
            int errors = 0;
            for (int parity_1 = 0; parity_1 < 2; ++parity_1)
            {
               for (int parity_2 = 0; parity_2 < 2; ++parity_2)
               {
                  const bool is_flipped = ((parity_1 && alternation.first) != (parity_2 && alternation.second));
                  errors += counts[parity_1][parity_2][is_flipped ? 0 : 1];
               }
            }

            if (best_errors < 0 || errors < best_errors)
            {
               best = alternation;
               best_errors = errors;
            }
         }

         return best;
      }
   }
}

// vim: sw=3 : sts=3 : et : sta :
