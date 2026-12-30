#pragma once

#ifndef DAK_TILING_TILING_H
#define DAK_TILING_TILING_H

#include <dak/geometry/point.h>
#include <dak/geometry/polygon.h>
#include <dak/geometry/transform.h>

#include <map>
#include <vector>
#include <string>
#include <functional>

namespace dak
{
   namespace tiling
   {
      using geometry::point_t;
      using geometry::polygon_t;
      using geometry::transform_t;
      using geometry::rectangle_t;

      ////////////////////////////////////////////////////////////////////////////
      //
      // One copy of the tiling base unit: the transform that places the copy
      // and the two integer indices that identify the copy.
      //
      // The meaning of the indices depends on the type of tiling, but the
      // copy at index (0, 0) is always the base unit itself and copies with
      // indices that differ by one are neighbours.

      struct tiling_placement_t
      {
         transform_t trf = transform_t::identity();
         int index_1 = 0;
         int index_2 = 0;
      };

      ////////////////////////////////////////////////////////////////////////////
      //
      // The common representation of a tiling, which will serve as the skeleton
      // for Islamic designs. A tiling has a set of placed tiles that make up
      // a base tiling unit.
      //
      // The idea is that the base tiling unit can be replicated across the plane
      // by following a recipe for the placement of each copies.
      //
      // The sub-classes of tiling_t provide the fill() function which does this
      // replication process for their particular duplication recipe.

      class tiling_t
      {
      public:
         // Callback receiving the placement of one copy of the tiling.
         typedef std::function<void(const tiling_t& tiling, const tiling_placement_t& placement)> placement_callback_t;

         // The polygonal tiles and where they are placed within the tiling.
         // This form the tiling base unit.
         std::map<polygon_t, std::vector<transform_t>> tiles;

         // Information about the tiling: name, description and author.
         std::wstring   name;
         std::wstring   description;
         std::wstring   author;

         // Empty tiling.
         tiling_t();

         // Tiling with a name.
         tiling_t(const std::wstring& name);

         // Swap two tilings.
         void swap(tiling_t& other);

         // Tiling comparison.
         virtual bool operator==(const tiling_t& other) const;
         virtual bool operator!=(const tiling_t& other) const { return !(*this == other); }

         // Calculate the bounds of the polygonal tiles of the tiling.
         rectangle_t bounds() const;

         // Verify if the tiling is invalid.
         virtual bool is_invalid() const;

         // Calculate the placement of the copy of the tiling with the given indices.
         virtual tiling_placement_t placement(int index_1, int index_2) const = 0;

         // Fill the given region with copies of the tiling,
         // calling the callback for each transform that place a copy of the tiling.
         virtual void fill(const rectangle_t& region, placement_callback_t fill_callback) const = 0;

         // Return the placements of all copies needed to fill the given region.
         std::vector<tiling_placement_t> placements(const rectangle_t& region) const;

         // Count the number of copies of the tiling will be required to fill the given region.
         virtual size_t count_fill_copies(const rectangle_t& region) const = 0;

         // Fill a region around one copy of the tiling,
         // calling the callback for each transform that place a copy of the tiling.
         virtual void surround(placement_callback_t fill_callback) const = 0;

         // Call the callback for the base unit and for each copy of the tiling
         // that is adjacent to it, on all sides. Each copy is given only once.
         //
         // Contrary to surround(), this describes what surrounds any copy of
         // the tiling, not only the copies that fill() would produce.
         virtual void neighbourhood(placement_callback_t fill_callback) const = 0;

      protected:
         // Call the callback for the base unit and for each of the given
         // candidate copies that touches the base unit.
         void keep_adjacent_copies(const std::vector<tiling_placement_t>& candidates, placement_callback_t fill_callback) const;
      };
   }
}

#endif

// vim: sw=3 : sts=3 : et : sta : 
