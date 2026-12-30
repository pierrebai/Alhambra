#pragma once

#ifndef DAK_TILING_INFLATION_TILING_H
#define DAK_TILING_INFLATION_TILING_H

#include <dak/tiling/tiling.h>

#include <dak/geometry/edge.h>

namespace dak
{
   namespace tiling
   {
      using geometry::edge_t;

      // A inflation tiling has two scaling vectors meeting at the inflation center
      // and a scaling factor to create outward rings.
      //
      // Places copy of the tiling unit at every multiple of the circle fraction, around
      // the inflation center. It also places scaled versions both outward and inward
      // of the initial ring of tiling units.

      class inflation_tiling_t : public tiling_t
      {
      public:
         // Translations to tile the plane by scaling.
         edge_t s1;
         edge_t s2;
         transform_t inflation;

         // Empty tiling.
         inflation_tiling_t();

         // Tiling with a name.
         inflation_tiling_t(const std::wstring& name, const edge_t& s1, const edge_t& s2, const transform_t& inflation);

         // Swap two tilings.
         void swap(inflation_tiling_t& other);

         // Tiling comparison.
         bool operator==(const tiling_t& other) const override;
         bool operator!=(const tiling_t& other) const override { return !(*this == other); }

         // Verify if the tiling is invalid.
         bool is_invalid() const override;

         // Calculate the tiling center fro the translation edges.
         point_t get_center() const;

         // Calculate how many copies are needed to go once around the center.
         // Returns zero if the tiling is degenerate.
         int get_sector_count() const;

         // Calculate the placement of the copy of the tiling with the given indices.
         // The first index is the sector around the center, the second is the ring.
         // Rings with negative indices are closer to the center than the base unit.
         tiling_placement_t placement(int index_1, int index_2) const override;

         // Fill the given region with copies of the tiling,
         // calling the callback for each transform that place a copy of the tiling.
         // There are always at least a few rings. More are added to reach the region.
         void fill(const rectangle_t& region, placement_callback_t fill_callback) const override;

         // Count the number of copies of the tiling will be required to fill the given region.
         size_t count_fill_copies(const rectangle_t& region) const override;

         // Fill a region around one copy of the tiling,
         // calling the callback for each transform that place a copy of the tiling.
         void surround(placement_callback_t fill_callback) const override;

         // Call the callback for the base unit and for each adjacent copy,
         // including the copies in the ring closer to the center.
         void neighbourhood(placement_callback_t fill_callback) const override;

         // Fill the given region with copies of the tiling,
         // calling the callback for each transform that place a copy of the tiling.
         void fill_rings(int rings_count, placement_callback_t fill_callback) const;

      private:
         // Calculate the smallest angle between the two edges.
         double get_sector_angle() const;

         // Calculate how many rings are needed to fill the given region.
         int get_ring_count(const rectangle_t& region) const;
      };
   }
}

#endif

// vim: sw=3 : sts=3 : et : sta : 
