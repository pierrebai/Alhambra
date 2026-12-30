#include <dak/tiling/tiling.h>

#include <dak/utility/text.h>

#include <algorithm>

namespace dak
{
   namespace tiling
   {
      using namespace dak::utility;

      tiling_t::tiling_t()
      {
      }

      tiling_t::tiling_t(const std::wstring& name)
         : name(name), description(L::t(L"(Description)")), author(L::t(L"(Author)"))
      {
      }

      void tiling_t::swap(tiling_t& other)
      {
         tiles.swap(other.tiles);
         name.swap(other.name);
         description.swap(other.description);
         author.swap(other.author);
      }

      bool tiling_t::operator==(const tiling_t& other) const
      {
         return tiles == other.tiles;
      }

      rectangle_t tiling_t::bounds() const
      {
         rectangle_t tiling_bounds;
         for (const auto& poly_trf : tiles)
         {
            for (const auto& trf : poly_trf.second)
            {
               const auto poly_bounds = poly_trf.first.apply(trf).bounds();
               if (tiling_bounds.is_invalid())
                  tiling_bounds = poly_bounds;
               else
                  tiling_bounds = tiling_bounds.combine(poly_bounds);
            }
         }
         return tiling_bounds;
      }

      std::vector<tiling_placement_t> tiling_t::placements(const rectangle_t& region) const
      {
         std::vector<tiling_placement_t> all_placements;
         all_placements.reserve(count_fill_copies(region));
         fill(region, [&all_placements](const tiling_t&, const tiling_placement_t& placement)
         {
            all_placements.emplace_back(placement);
         });
         return all_placements;
      }

      void tiling_t::keep_adjacent_copies(const std::vector<tiling_placement_t>& candidates, placement_callback_t fill_callback) const
      {
         // We compare the bounds of each tile instead of the bounds of the whole
         // unit because the unit can have a shape that fills its bounds poorly.
         auto get_tiles_bounds = [self = this](const transform_t& copy_trf, double margin) -> std::vector<rectangle_t>
         {
            std::vector<rectangle_t> tiles_bounds;
            for (const auto& poly_trf : self->tiles)
            {
               for (const auto& trf : poly_trf.second)
               {
                  const rectangle_t tile_bounds = poly_trf.first.apply(copy_trf.compose(trf)).bounds();
                  tiles_bounds.emplace_back(tile_bounds.x - margin, tile_bounds.y - margin, tile_bounds.width + margin * 2, tile_bounds.height + margin * 2);
               }
            }
            return tiles_bounds;
         };

         // Note: the margin makes sure tiles that only share an edge or a corner are seen as touching.
         const rectangle_t unit_bounds = bounds();
         const double margin = unit_bounds.is_invalid() ? 0. : std::max(unit_bounds.width, unit_bounds.height) * 1e-4;
         const std::vector<rectangle_t> unit_tiles_bounds = get_tiles_bounds(transform_t::identity(), margin);

         auto is_touching = [&unit_tiles_bounds](const std::vector<rectangle_t>& copy_tiles_bounds) -> bool
         {
            for (const rectangle_t& a : unit_tiles_bounds)
               for (const rectangle_t& b : copy_tiles_bounds)
                  if (a.x <= b.x + b.width && b.x <= a.x + a.width && a.y <= b.y + b.height && b.y <= a.y + a.height)
                     return true;
            return false;
         };

         fill_callback(*this, placement(0, 0));

         for (const tiling_placement_t& candidate : candidates)
         {
            if (candidate.index_1 == 0 && candidate.index_2 == 0)
               continue;

            if (is_touching(get_tiles_bounds(candidate.trf, 0.)))
               fill_callback(*this, candidate);
         }
      }

      bool tiling_t::is_invalid() const
      {
         return tiles.empty();
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
