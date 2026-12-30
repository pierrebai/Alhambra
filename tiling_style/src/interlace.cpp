#include <dak/tiling_style/interlace.h>

#include <dak/geometry/intersect.h>

#include <dak/utility/text.h>

#include <dak/ui/drawing.h>

#include <algorithm>
#include <random>
#include <cmath>
#include <set>

namespace dak
{
   namespace tiling_style
   {
      using namespace geometry::intersect;
      using utility::L;

      std::shared_ptr<layer_t> interlace_t::clone() const
      {
         return std::make_shared<interlace_t>(*this);
      }

      void interlace_t::make_similar(const layer_t& other)
      {
         outline_t::make_similar(other);

         if (const interlace_t* other_interlace = dynamic_cast<const interlace_t*>(&other))
         {
            shadow_width = other_interlace->shadow_width;
            gap_width = other_interlace->gap_width;
         }
      }

      bool interlace_t::operator==(const layer_t& other) const
      {
         if (!outline_t::operator==(other))
            return false;

         if (const interlace_t* other_interlace = dynamic_cast<const interlace_t*>(&other))
         {
            return dak::utility::near(shadow_width, other_interlace->shadow_width)
                && dak::utility::near(gap_width, other_interlace->gap_width);
         }

         return false;
      }

      std::wstring interlace_t::describe() const
      {
         return L::t(L"Interlaced");
      }

      void interlace_t::propagate_over_under_at_edge_p1(const edge_t& cur_edge, size_t index, over_under_context_t& ctx)
      {
         const geometry::edges_map_t::range_t connections = map().outbounds(cur_edge.p1);
         const size_t connection_count = connections.size();
         const edge_t* conn_edges = &*(connections.begin());

         const auto todo_iter = std::lower_bound(connections.begin(), connections.end(), cur_edge);
         const size_t cur_index_in_conns = todo_iter - connections.begin();

         const bool is_crossing_over = my_is_p1_over[index];

         // Note: the points on the outer border of the neighbourhood are missing the
         //       edges of the copies that are not in the neighbourhood. We must use
         //       the number of connections the point has in the complete mosaic to know
         //       if it is a crossing, otherwise the weaving would be propagated wrongly.
         const size_t complete_connection_count = unit().get_connection_count(index);
         const bool is_not_a_crossing = (complete_connection_count == 2);

         // Propagate to its twin.
         const bool twin_is_over = is_not_a_crossing ? is_crossing_over : !is_crossing_over;
         const edge_t twin_edge = cur_edge.twin();
         const auto twin_iter = std::lower_bound(ctx.edges.begin(), ctx.edges.end(), twin_edge);
         const size_t twin_index = twin_iter - ctx.edges.begin();
         if (!ctx.done_lines[twin_index])
         {
            my_is_p1_over[twin_index] = twin_is_over;
            ctx.todos.push_back(twin_index);
         }

         // We cannot know how the edges alternate around a point if some are missing.
         if (connection_count != complete_connection_count)
            return;

         // Propagate the over/under state to all outbound edges. We flip the state
         // at each edge since the weaving makes consecutive edges have opposite
         // over/under state.
         bool next_is_over = is_not_a_crossing ? is_crossing_over : !is_crossing_over;
         for (size_t offset = 1; offset < connection_count; ++offset)
         {
            const size_t next_index_in_conns = (cur_index_in_conns + offset) % connection_count;
            const edge_t& next_edge = conn_edges[next_index_in_conns];
            const auto next_iter = std::lower_bound(ctx.edges.begin(), ctx.edges.end(), next_edge);
            const size_t next_index = next_iter - ctx.edges.begin();
            if (!ctx.done_lines[next_index])
            {
               my_is_p1_over[next_index] = next_is_over;
               ctx.todos.push_back(next_index);
            }
            next_is_over = !next_is_over;
         }
      }

      void interlace_t::propagate_over_under(over_under_context_t& ctx)
      {
         // Propagate over/under weaving at the intersection of the given edge p1.

         for (size_t i = 0; i < ctx.done_lines.size(); ++i)
         {
            if (ctx.done_lines[i])
               continue;

            // We start a new batch of edges, can happen because there are
            // isolated islands of edges. The over/under state of the first
            // edge is arbitraty; we start at false, because it's better if
            // line-ends are under.
            ctx.todos.push_back(i);

            while (ctx.todos.size() > 0)
            {
               // Retrieve the new current edge to process and remove it from the stack.
               size_t index_todo = ctx.todos.back();
               ctx.todos.pop_back();

               // If already processed, skip calculations, else mark it as processed.
               if (ctx.done_lines[index_todo])
                  continue;
               else
                  ctx.done_lines[index_todo] = true;

               // Propagate at the p1 of the edge to all neighbour and its twin.
               propagate_over_under_at_edge_p1(ctx.edges[index_todo], index_todo, ctx);
            }
         }
      }

      void interlace_t::update_over_under()
      {
         const mosaic_unit_t& the_unit = unit();
         const geometry::edges_map_t::edges_t& edges = map().all();

         // Recalculate the over/under propagation.
         over_under_context_t ctx({ edges });
         ctx.done_lines.assign(edges.size(), false);
         my_is_p1_over.assign(edges.size(), false);
         propagate_over_under(ctx);
         my_unit_is_p1_over = my_is_p1_over;

         // Find how the weaving of each edge of the unit alternates between copies.
         // All copies of an edge alternate the same way.
         const auto get_is_p1_over = [&is_p1_over = my_unit_is_p1_over](size_t edge_index) -> int { return is_p1_over[edge_index] ? 1 : 0; };

         const std::vector<size_t>& owned_edges = the_unit.get_owned_edges();
         std::vector<std::pair<bool, bool>> unit_alternations(owned_edges.size(), std::pair<bool, bool>(false, false));
         for (size_t unit_edge_index = 0; unit_edge_index < owned_edges.size(); ++unit_edge_index)
            if (owned_edges[unit_edge_index] != mosaic_unit_t::none)
               unit_alternations[unit_edge_index] = the_unit.find_alternation(owned_edges[unit_edge_index], get_is_p1_over);

         my_alternates_1.assign(edges.size(), false);
         my_alternates_2.assign(edges.size(), false);
         my_has_alternation_1 = false;
         my_has_alternation_2 = false;
         for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
         {
            const size_t unit_edge_index = the_unit.get_unit_edge(edge_index);
            if (unit_edge_index == mosaic_unit_t::none)
               continue;

            my_alternates_1[edge_index] = unit_alternations[unit_edge_index].first;
            my_alternates_2[edge_index] = unit_alternations[unit_edge_index].second;
            my_has_alternation_1 |= unit_alternations[unit_edge_index].first;
            my_has_alternation_2 |= unit_alternations[unit_edge_index].second;
         }

         my_is_over_under_cached = true;
      }

      const interlace_t::fat_lines_t& interlace_t::get_fat_lines(const tiling_placement_t& placement)
      {
         if (is_cache_invalid())
         {
            clear_cache();

            my_cached_width = width;
            my_cached_outline_width = outline_width;
            my_cached_shadow_width = shadow_width;
            my_cached_gap_width = gap_width;

            update_over_under();
         }

         // Find which alternation of the weaving this copy of the unit needs.
         const int is_odd_1 = (my_has_alternation_1 && (placement.index_1 & 1)) ? 1 : 0;
         const int is_odd_2 = (my_has_alternation_2 && (placement.index_2 & 1)) ? 1 : 0;

         fat_lines_t& fat_lines = my_cached_alternated_fat_lines[is_odd_1][is_odd_2];
         if (!my_are_alternated_fat_lines_cached[is_odd_1][is_odd_2])
         {
            my_is_p1_over = my_unit_is_p1_over;
            for (size_t edge_index = 0; edge_index < my_is_p1_over.size(); ++edge_index)
               if ((is_odd_1 && my_alternates_1[edge_index]) != (is_odd_2 && my_alternates_2[edge_index]))
                  my_is_p1_over[edge_index] = !my_is_p1_over[edge_index];

            fat_lines = generate_fat_lines(true);
            my_are_alternated_fat_lines_cached[is_odd_1][is_odd_2] = true;
         }

         return fat_lines;
      }

      interlace_t::fat_lines_t interlace_t::generate_fat_lines(bool all_edges)
      {
         // Note: we need the fat lines of the edges of the adjacent copies
         //       to combine them with the fat lines of the unit.
         all_edges = true;
         fat_lines_t fat_lines = outline_t::generate_fat_lines(all_edges);
         fat_lines = combine_fat_lines(fat_lines);
         fat_lines = combine_continuations(fat_lines);

         // TODO: shadow.

         return fat_lines;
      }

      interlace_t::fat_lines_t interlace_t::combine_continuations(const interlace_t::fat_lines_t& fat_lines)
      {
         interlace_t::fat_lines_t combined(fat_lines);

         std::map<size_t, std::vector<size_t>> combined_with;

         constexpr double angle_tolerance = 0.05;

         // First fill the merged fat lines. We need to do it first to know which fat lines
         // won't be merged afterward and will just be used as-is.
         const auto& edges = map().all();
         for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
         {
            const edge_t& edge = edges[edge_index];
            if (!edge.is_canonical())
               continue;

            const edge_t twin = edge.twin();
            const size_t twin_index = std::lower_bound(edges.begin(), edges.end(), twin) - edges.begin();

            const bool is_not_a_crossing[2] = { (map().outbounds(edge.p1).size() == 2), (map().outbounds(twin.p1).size() == 2) };
            const bool is_over[2] = { my_is_p1_over[edge_index], my_is_p1_over[twin_index] };
            if (!(is_over[0] || is_over[1] || is_not_a_crossing[0] || is_not_a_crossing[1]))
               continue;

            for (int which_over = 0; which_over < 2; ++which_over)
            {
               if (!(is_over[which_over] || is_not_a_crossing[which_over]))
                  continue;

               const bool is_first_over = (which_over == 0);

               const edge_t& continuation_edge = map().continuation(is_first_over ? twin : edge);
               if (continuation_edge.is_invalid())
                  continue;

               const edge_t other_edge = continuation_edge.is_canonical()
                  ? continuation_edge
                  : continuation_edge.twin();
               const size_t other_index = std::lower_bound(edges.begin(), edges.end(), other_edge) - edges.begin();

               const double angle = edge.angle(other_edge);
               if (!utility::near(angle, 0.0, angle_tolerance) && !utility::near(angle, geometry::PI, angle_tolerance))
                  continue;

               // Combine the two edges contour.

               // Use the edge fat-line as the basis.
               fat_line_t& fat_line = combined[edge_index];

               const size_t index_0 = is_first_over ? 0 : 3;
               const size_t index_1 = is_first_over ? 1 : 4;
               const size_t index_2 = is_first_over ? 2 : 5;

               if (continuation_edge.is_canonical())
               {
                  fat_line.hexagon.points[index_0] = combined[other_index].hexagon.points[3];
                  fat_line.hexagon.points[index_1] = combined[other_index].hexagon.points[4];
                  fat_line.hexagon.points[index_2] = combined[other_index].hexagon.points[5];
               }
               else
               {
                  fat_line.hexagon.points[index_0] = combined[other_index].hexagon.points[0];
                  fat_line.hexagon.points[index_1] = combined[other_index].hexagon.points[1];
                  fat_line.hexagon.points[index_2] = combined[other_index].hexagon.points[2];
               }

               combined[other_index] = fat_line;

               combined_with[edge_index].push_back(other_index);
               combined_with[other_index].push_back(edge_index);

               for (size_t index : combined_with[edge_index])
               {
                  if (index != edge_index && index != other_index)
                  {
                     combined[index] = fat_line;
                     combined_with[other_index].push_back(index);
                  }
               }

               for (size_t index : combined_with[other_index])
               {
                  if (index != edge_index && index != other_index)
                  {
                     combined[index] = fat_line;
                     combined_with[edge_index].push_back(index);
                  }
               }
            }
         }

         // Reduce the size of combined to keep only canonical and only
         // one copy of each combined fat line. We also only keep the fat
         // lines owned by the unit, the others are drawn by other copies.
         //
         // Note: which edge of a pair of twins is canonical is not the same for all
         //       copies when the tiling rotates its copies. So ownership is decided
         //       with both edges of the pair.
         const mosaic_unit_t& the_unit = unit();

         const auto find_twin_index = [&edges](size_t index) -> size_t
         {
            const size_t twin_index = std::lower_bound(edges.begin(), edges.end(), edges[index].twin()) - edges.begin();
            return twin_index < edges.size() ? twin_index : mosaic_unit_t::none;
         };

         interlace_t::fat_lines_t reduced_combined;
         reduced_combined.reserve(edges.size() / 2 + 1);

         for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
         {
            const edge_t& edge = edges[edge_index];
            if (!edge.is_canonical())
               continue;

            // Only keep if the edge index is the smallest index of edges
            // that have been combined.
            std::vector<size_t> combined_edges({ edge_index, find_twin_index(edge_index) });

            const auto iter = combined_with.find(edge_index);
            if (iter != combined_with.end())
            {
               size_t smallest_canonical_index = INT_MAX;
               for (size_t index : iter->second)
               {
                  //if (!edges[index].is_canonical())
                  //   continue;
                  smallest_canonical_index = std::min(smallest_canonical_index, index);
                  combined_edges.emplace_back(index);
                  combined_edges.emplace_back(find_twin_index(index));
               }
               if (smallest_canonical_index < edge_index)
                  continue;
            }

            if (!the_unit.owns_edges(combined_edges))
               continue;

            reduced_combined.push_back(combined[edge_index]);
         }

         return reduced_combined;
      }


      interlace_t::fat_lines_t interlace_t::combine_fat_lines(const interlace_t::fat_lines_t& fat_lines)
      {
         interlace_t::fat_lines_t combined;
         combined.reserve(fat_lines.size());

         const auto& edges = map().all();
         for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
         {
            const auto& edge = edges[edge_index];
            combined.emplace_back(fat_lines[edge_index]);
            if (!edge.is_canonical())
               continue;

            // Use the edge fat-line as the basis.
            auto& fat_line = combined.back();

            // Add the twin contour for the other end.
            const auto twin = edge.twin();
            const size_t twin_index = std::lower_bound(edges.begin(), edges.end(), twin) - edges.begin();

            fat_line.hexagon.points[3] = fat_lines[twin_index].hexagon.points[0];
            fat_line.hexagon.points[4] = fat_lines[twin_index].hexagon.points[1];
            fat_line.hexagon.points[5] = fat_lines[twin_index].hexagon.points[2];

            // Adjust mid-points to be properly placed.
            //
            // We find the outer point of the intersecting edge and if it falls between the other two points
            // we consider its position valid. Otherwise we use the mid-point of the other two-points.
            //
            // Do this for each end of the hexagon.

            const double max_width = std::min(total_width(), edge.p1.distance(edge.p2));

            if (!my_is_p1_over[edge_index] && map().outbounds(edge.p1).size() > 2)
            {
               const auto& intersecting_edge = map().before(twin);
               const size_t intersecting_edge_index = std::lower_bound(edges.begin(), edges.end(), intersecting_edge) - edges.begin();
               const auto intersecting_edge_outer_points = get_points_continuation(intersecting_edge.twin(), intersecting_edge_index, max_width, map().outbounds(edge.p1));
               const double proj_on_line = intersecting_edge_outer_points.first.parameterization_on_line(fat_line.hexagon.points[0], fat_line.hexagon.points[2]);
               if (utility::near_greater_or_equal(proj_on_line, 0.) && utility::near_less_or_equal(proj_on_line, 1.))
                  fat_line.hexagon.points[1] = intersecting_edge_outer_points.first;
               else
                  fat_line.hexagon.points[1] = fat_line.hexagon.points[0].convex_sum(fat_line.hexagon.points[2], 0.5);
            }

            if (!my_is_p1_over[twin_index] && map().outbounds(edge.p2).size() > 2)
            {
               const auto& intersecting_edge = map().after(edge);
               const size_t intersecting_edge_index = std::lower_bound(edges.begin(), edges.end(), intersecting_edge) - edges.begin();
               const auto intersecting_edge_outer_points = get_points_continuation(intersecting_edge.twin(), intersecting_edge_index, max_width, map().outbounds(edge.p2));
               const double proj_on_line = intersecting_edge_outer_points.second.parameterization_on_line(fat_line.hexagon.points[3], fat_line.hexagon.points[5]);
               if (utility::near_greater_or_equal(proj_on_line, 0.) && utility::near_less_or_equal(proj_on_line, 1.))
                  fat_line.hexagon.points[4] = intersecting_edge_outer_points.second;
               else
                  fat_line.hexagon.points[4] = fat_line.hexagon.points[3].convex_sum(fat_line.hexagon.points[5], 0.5);
            }
         }

         return combined;
      }

      std::pair<point_t, point_t> interlace_t::get_points_many_connections(const edge_t& an_edge, size_t index, double width, const geometry::edges_map_t::range_t& connections)
      {
         if (my_is_p1_over[index])
            return get_points_continuation(an_edge, index, width, connections);
         else
            // TODO: sometimes this moves the line outside the normal path (outward widening when meeting a corner).
            return get_points_intersection(an_edge, index, width, total_width(), connections);
      }

      void interlace_t::clear_cache()
      {
         outline_t::clear_cache();
         my_cached_shadow_width = NAN;
         my_cached_gap_width = NAN;
         my_is_over_under_cached = false;
         for (int is_odd_1 = 0; is_odd_1 < 2; ++is_odd_1)
         {
            for (int is_odd_2 = 0; is_odd_2 < 2; ++is_odd_2)
            {
               my_cached_alternated_fat_lines[is_odd_1][is_odd_2].clear();
               my_are_alternated_fat_lines_cached[is_odd_1][is_odd_2] = false;
            }
         }
      }

      bool interlace_t::is_cache_invalid() const
      {
         // Note: the fat lines are kept per alternation of the weaving,
         //       not in the cache of the outline style.
         return !my_is_over_under_cached
             || my_cached_width != width
             || my_cached_outline_width != outline_width
             || my_cached_shadow_width != shadow_width
             || my_cached_gap_width != gap_width;
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
