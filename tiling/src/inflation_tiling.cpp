#include <dak/tiling/inflation_tiling.h>

#include <dak/geometry/intersect.h>

#include <cmath>

namespace dak
{
   namespace tiling
   {
      inflation_tiling_t::inflation_tiling_t()
      {
      }

      inflation_tiling_t::inflation_tiling_t(const std::wstring& name, const edge_t& a_s1, const edge_t& a_s2, const transform_t& an_inflation)
         : tiling_t(name), s1(a_s1), s2(a_s2), inflation(an_inflation)
      {
      }

      void inflation_tiling_t::swap(inflation_tiling_t& other)
      {
         s1.swap(other.s1);
         s2.swap(other.s2);
         std::swap(inflation, other.inflation);
         return tiling_t::swap(other);
      }

      bool inflation_tiling_t::is_invalid() const
      {
         return tiling_t::is_invalid() || s1.is_invalid() || s1.is_trivial() || s2.is_invalid() || s2.is_trivial() || inflation.is_invalid();
      }

      bool inflation_tiling_t::operator==(const tiling_t& other) const
      {
         if (!tiling_t::operator==(other))
            return false;

         if (auto other_tt = dynamic_cast<const inflation_tiling_t*>(&other))
            return s1 == other_tt->s1 && s2 == other_tt->s2 && inflation == other_tt->inflation;

         return false;
      }

      point_t inflation_tiling_t::get_center() const
      {
         const point_t center = geometry::intersect::intersect_anywhere(s1.p1, s1.p2, s2.p1, s2.p2);
         return center;
      }

      double inflation_tiling_t::get_sector_angle() const
      {
         // Get smallest angle betwen the edges. (That is why we limit it to be below PI.)
         double angle = s1.angle(s2);
         if (angle > geometry::PI)
            angle = 2 * geometry::PI - angle;
         return angle;
      }

      int inflation_tiling_t::get_sector_count() const
      {
         const double angle = get_sector_angle();

         // Edge too close together would be degenerate and cause too many copy, reject.
         if (angle <= geometry::PI / 100)
            return 0;

         // Calculate how many copies around a circle we need.
         //
         // While it seems impossible to have less than one since we limited
         // the angle to be between PI/100 and PI, so this should never be less than 1,
         // the vagaries of code changes being what they are, it costs little to verify.
         const int circle_fraction = int(std::round(2 * geometry::PI / angle));
         if (circle_fraction < 1)
            return 0;

         // Find where the edges meet.
         //
         // Again, due to the checks above, this should succeed, but better safe than sorry.
         if (get_center().is_invalid())
            return 0;

         return circle_fraction;
      }

      tiling_placement_t inflation_tiling_t::placement(int index_1, int index_2) const
      {
         const transform_t ring_inflation = (index_2 >= 0) ? inflation : inflation.invert();
         transform_t total_inflation = transform_t::identity();
         for (int s = std::abs(index_2); s > 0; --s)
            total_inflation = total_inflation.compose(ring_inflation);

         // Note: avoid introducing rounding errors for the copies that are not rotated.
         if (index_1 == 0)
            return tiling_placement_t{ total_inflation, index_1, index_2 };

         const transform_t rotation = transform_t::rotate(get_center(), get_sector_angle() * index_1);
         return tiling_placement_t{ rotation.compose(total_inflation), index_1, index_2 };
      }

      void inflation_tiling_t::fill_rings(int rings_count, placement_callback_t fill_callback) const
      {
         const int circle_fraction = get_sector_count();
         for (int s = 0; s < rings_count; ++s)
            for (int i = 0; i < circle_fraction; ++i)
               fill_callback(*this, placement(i, s));
      }

      int inflation_tiling_t::get_ring_count(const rectangle_t& region) const
      {
         constexpr int min_rings = 8;
         constexpr int max_rings = 64;

         if (region.is_invalid())
            return min_rings;

         const point_t center = get_center();
         if (center.is_invalid())
            return min_rings;

         // The farthest that the region reaches from the center.
         double farthest_2 = 0.;
         for (const point_t& corner : region.points())
            farthest_2 = std::max(farthest_2, center.distance_2(corner));
         const double farthest = std::sqrt(farthest_2);

         // Add rings as long as the next ring starts before the end of the region.
         // The rings are assumed to be moving away from the center.
         int ring_count = min_rings;
         for (int ring = min_rings; ring < max_rings; ++ring)
         {
            const transform_t ring_trf = placement(0, ring).trf;

            // Find the closest that the ring comes to the center. Since the tiles
            // are polygons, we take their corners and then allow for the points on
            // their edges to be closer by up to half the longest edge.
            double closest = 1.0e100;
            double longest_edge = 0.;
            for (const auto& tile_trfs : tiles)
            {
               for (const auto& trf : tile_trfs.second)
               {
                  const polygon_t placed = tile_trfs.first.apply(trf).apply(ring_trf);
                  const std::vector<point_t>& pts = placed.points;
                  for (size_t i = 0; i < pts.size(); ++i)
                  {
                     closest = std::min(closest, center.distance(pts[i]));
                     longest_edge = std::max(longest_edge, pts[i].distance(pts[(i + 1) % pts.size()]));
                  }
               }
            }

            if (closest - longest_edge / 2. > farthest)
               break;

            ring_count = ring + 1;
         }

         return ring_count;
      }

      void inflation_tiling_t::fill(const rectangle_t& region, placement_callback_t fill_callback) const
      {
         fill_rings(get_ring_count(region), fill_callback);
      }

      size_t inflation_tiling_t::count_fill_copies(const rectangle_t& region) const
      {
         // TODO: real number of inflation copies needed to fill a region.
         return 12;
      }

      void inflation_tiling_t::surround(placement_callback_t fill_callback) const
      {
         fill_rings(3, fill_callback);
      }

      void inflation_tiling_t::neighbourhood(placement_callback_t fill_callback) const
      {
         const int circle_fraction = get_sector_count();
         if (circle_fraction < 1)
            return;

         // The inflation can contain a rotation, so the copies that touch the unit
         // in the next ring are not always in the same sector. So we look at every
         // sector of the nearby rings and keep the copies that really touch the unit.
         //
         // Note: each sector must be given only once, so the sectors before the unit
         //       have negative indices and the ones after have positive indices.
         const int first_sector = -((circle_fraction - 1) / 2);
         const int last_sector  = circle_fraction / 2;

         const bool can_deflate = !inflation.invert().is_invalid();
         const int first_ring = can_deflate ? -2 : 0;

         std::vector<tiling_placement_t> candidates;
         for (int s = first_ring; s <= 2; ++s)
            for (int i = first_sector; i <= last_sector; ++i)
               candidates.emplace_back(placement(i, s));

         keep_adjacent_copies(candidates, fill_callback);
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
