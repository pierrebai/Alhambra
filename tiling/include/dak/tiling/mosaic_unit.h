#pragma once

#ifndef DAK_TILING_MOSAIC_UNIT_H
#define DAK_TILING_MOSAIC_UNIT_H

#include <dak/tiling/tiling.h>

#include <dak/geometry/edges_map.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace dak
{
   namespace tiling
   {
      using geometry::edge_t;
      using geometry::edges_map_t;

      ////////////////////////////////////////////////////////////////////////////
      //
      // The edges of one copy of a mosaic: one tiling unit filled with its
      // figures, plus the copies of that unit that are adjacent to it.
      //
      // A mosaic is the same unit repeated over and over, so anything that
      // is calculated from the edges only needs to be calculated for one unit
      // and can then be reused for every copy.
      //
      // The neighbourhood is needed because the edges on the border of the
      // unit connect to edges of the adjacent copies. Calculations look at
      // the neighbourhood map to see these connections, but only keep the
      // results for what the unit owns. That way, when every copy draws what
      // it owns, everything gets drawn exactly once.

      class mosaic_unit_t
      {
      public:
         // Value returned when an edge or a copy is not found.
         static constexpr size_t none = size_t(-1);

         // The tiling that says how the unit is repeated.
         std::shared_ptr<const tiling_t> tiling;

         // The edges of the unit itself.
         edges_map_t unit_map;

         // The edges of the unit and of all its adjacent copies.
         edges_map_t neighbourhood_map;

         // The copies that make up the neighbourhood, including the unit itself.
         std::vector<tiling_placement_t> copies;

         // Which of the copies is the unit itself.
         size_t unit_copy = 0;

         // Empty unit.
         mosaic_unit_t() : my_copied_edges(1) { }

         // Unit with the given edges, repeated following the given tiling.
         mosaic_unit_t(const std::shared_ptr<const tiling_t>& tiling, const edges_map_t& unit_map);

         // Verify if the unit has no edges.
         bool is_empty() const { return unit_map.all().empty(); }

         // Find the index of an edge in the neighbourhood map.
         size_t find_edge(const edge_t& edge) const;

         // Find the indices, in the neighbourhood map, of the edges going around
         // a polygon, from each point to the next. Edges not found are set to none.
         std::vector<size_t> find_polygon_edges(const polygon_t& polygon) const;

         // Find which copy has the given tiling indices.
         size_t find_copy(int index_1, int index_2) const;

         // Find the index, in the neighbourhood map, of the copy of a neighbourhood edge
         // found in another copy of the unit. The other copy is given relative
         // to the copy containing the edge. For example, (1, 0) is the next
         // copy along the first direction of the tiling.
         size_t find_edge_in_relative_copy(size_t edge_index, int relative_index_1, int relative_index_2) const;

         // Retrieve the indices, in the neighbourhood map, of the edges of the unit itself.
         const std::vector<size_t>& get_owned_edges() const { return my_copied_edges[unit_copy]; }

         // The following all receive the index of an edge in the neighbourhood map.

         // Verify if the edge is part of the unit itself.
         bool owns_edge(size_t edge_index) const { return my_edge_copies[edge_index] == unit_copy; }

         // Retrieve which copy the edge is part of.
         size_t get_edge_copy(size_t edge_index) const { return my_edge_copies[edge_index]; }

         // Retrieve the index, in the unit map, of the edge it is a copy of.
         size_t get_unit_edge(size_t edge_index) const { return my_unit_edges[edge_index]; }

         // Retrieve how many edges start at the first point of the edge
         // in the complete mosaic.
         //
         // This can be more than what the neighbourhood map contains for the edges
         // that are on the outer border of the neighbourhood.
         size_t get_connection_count(size_t edge_index) const { return my_connection_counts[edge_index]; }

         // Verify if the unit owns a group of edges that can overlap multiple copies,
         // like the edges going around a face.
         //
         // Only the copies that can see the whole group can own it: the group must
         // only have edges from the copy and from the copies adjacent to it. Among
         // these, the group is owned by the copy that contains the edge of the group
         // that is a copy of the unit edge with the lowest index. All copies agree on
         // which edge that is, so the group is owned by exactly one copy as long
         // as the same unit edge is not found twice in the group.
         bool owns_edges(const std::vector<size_t>& edge_indices) const;

         // Find how a two-state property of an edge alternates from copy to copy.
         //
         // Some properties, like which edge goes over the other in a weave, can be
         // in the opposite state in the next copy of the unit. This compares the state
         // of the edge to its state in the other copies of the neighbourhood.
         //
         // The function receives the index of an edge and returns its state: zero or
         // one, or a negative value if the state of that edge is not known.
         //
         // Returns if the state alternates along each of the two tiling indices.
         // That is, the state in the copy at indices (i, j) is the state of the edge
         // in the unit, flipped if (i * first + j * second) is odd.
         std::pair<bool, bool> find_alternation(size_t edge_index, const std::function<int(size_t)>& get_state) const;

      private:
         // Per edge of the neighbourhood map.
         std::vector<size_t> my_edge_copies;
         std::vector<size_t> my_unit_edges;
         std::vector<size_t> my_connection_counts;

         // Per copy, per edge of the unit map: the index of the edge in the neighbourhood map.
         std::vector<std::vector<size_t>> my_copied_edges;

         // Per copy, per other copy: if the other copy is the copy itself or is adjacent to it.
         std::vector<std::vector<bool>> my_copy_sees_copy;
      };
   }
}

#endif

// vim: sw=3 : sts=3 : et : sta :
