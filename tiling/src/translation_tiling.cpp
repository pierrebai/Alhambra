#include <dak/tiling/translation_tiling.h>

#include <dak/geometry/utility.h>

#include <algorithm>
#include <cmath>

namespace dak
{
   namespace tiling
   {
      translation_tiling_t::translation_tiling_t()
      {
      }

      translation_tiling_t::translation_tiling_t(const std::wstring& name, const point_t& t1, const point_t& t2)
         : tiling_t(name), t1(t1), t2(t2)
      {
      }

      void translation_tiling_t::swap(translation_tiling_t& other)
      {
         t1.swap(other.t1);
         t2.swap(other.t2);
         return tiling_t::swap(other);
      }

      bool translation_tiling_t::is_invalid() const
      {
         return tiling_t::is_invalid() || t1.is_invalid() || t1 == point_t(0., 0.) || t2.is_invalid() || t2 == point_t(0., 0.);
      }

      bool translation_tiling_t::operator==(const tiling_t& other) const
      {
         if (!tiling_t::operator==(other))
            return false;

         if (auto other_tt = dynamic_cast<const translation_tiling_t*>(&other))
            return t1 == other_tt->t1 && t2 == other_tt->t2;

         return false;
      }

      tiling_placement_t translation_tiling_t::placement(int index_1, int index_2) const
      {
         return tiling_placement_t{ transform_t::translate(t1.scale(index_1) + t2.scale(index_2)), index_1, index_2 };
      }

      void translation_tiling_t::fill(const rectangle_t& region, placement_callback_t fill_callback) const
      {
         // The tiles are not necessarily near the origin. A copy translated by T covers the
         // unit bounds moved by T, so it touches the region when T is in the region grown
         // by the unit bounds. Without this, copies at the edge of the region would be missed.
         rectangle_t fill_region = region;
         const rectangle_t unit_bounds = bounds();
         if (!region.is_invalid() && !unit_bounds.is_invalid())
         {
            fill_region = rectangle_t(
               region.x - (unit_bounds.x + unit_bounds.width),
               region.y - (unit_bounds.y + unit_bounds.height),
               region.width + unit_bounds.width,
               region.height + unit_bounds.height);
         }

         geometry::fill(fill_region, t1, t2, [self=this, fill_callback](int index_1, int index_2) {
            fill_callback(*self, self->placement(index_1, index_2));
         });
      }

      size_t translation_tiling_t::count_fill_copies(const rectangle_t& region) const
      {
         return count_fill_replications(region, t1, t2);
      }

      void translation_tiling_t::surround(placement_callback_t fill_callback) const
      {
         // I'm going to generate all the tiles in the translational units
         // (x,y) where -1 <= x, y <= 1.  This is guaranteed to surround
         // every tile in the (0,0) unit by tiles, unless the base unit
         // is very degenerate with very distant tiles that don't touch
         // each other.
         for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x)
               fill_callback(*this, placement(x, y));
      }

      void translation_tiling_t::neighbourhood(placement_callback_t fill_callback) const
      {
         // The copies that touch the unit are not always the ones at indices -1 to 1:
         // it depends on the shape of the unit and on how the two translations were chosen.
         //
         // A copy can only touch the unit if it is translated by less than the size
         // of the unit. So we find the range of indices that produce such translations
         // and then keep the copies that really touch the unit.
         const rectangle_t unit_bounds = bounds();
         const transform_t to_indices = transform_t::to_basis(t1, t2);
         if (unit_bounds.is_invalid() || to_indices.is_invalid())
            return surround(fill_callback);

         const double w = unit_bounds.width * 1.01;
         const double h = unit_bounds.height * 1.01;

         double max_index_1 = 1.;
         double max_index_2 = 1.;
         for (const point_t& corner : { point_t(w, h), point_t(w, -h) })
         {
            const point_t indices = corner.apply(to_indices);
            max_index_1 = std::max(max_index_1, std::abs(indices.x));
            max_index_2 = std::max(max_index_2, std::abs(indices.y));
         }

         // Note: limit the range in case the translations are nearly parallel.
         const int range_1 = int(std::min(std::ceil(max_index_1), 20.));
         const int range_2 = int(std::min(std::ceil(max_index_2), 20.));

         std::vector<tiling_placement_t> candidates;
         for (int index_2 = -range_2; index_2 <= range_2; ++index_2)
         {
            for (int index_1 = -range_1; index_1 <= range_1; ++index_1)
            {
               const tiling_placement_t candidate = placement(index_1, index_2);
               if (std::abs(candidate.trf.trans_x) <= w && std::abs(candidate.trf.trans_y) <= h)
                  candidates.emplace_back(candidate);
            }
         }

         keep_adjacent_copies(candidates, fill_callback);
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
