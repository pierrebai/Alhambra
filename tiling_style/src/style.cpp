#include <dak/tiling_style/style.h>

#include <dak/ui/drawing.h>

namespace dak
{
   namespace tiling_style
   {
      void style_t::set_unit(const std::shared_ptr<const mosaic_unit_t>& unit)
      {
         my_unit = unit;
         my_are_placements_valid = false;
      }

      void style_t::set_region(const rectangle_t& region)
      {
         my_region = region;
         my_are_placements_valid = false;
      }

      const mosaic_unit_t& style_t::unit() const
      {
         static const mosaic_unit_t empty_unit;
         return my_unit ? *my_unit : empty_unit;
      }

      const std::vector<tiling_placement_t>& style_t::find_placements(ui::drawing_t& drw)
      {
         // The area shown by the drawing, in the coordinates of the layer.
         // The drawing transform already contains the transform of the layer.
         rectangle_t region = my_region;
         const geometry::transform_t to_layer = drw.get_transform().invert();
         if (!to_layer.is_invalid())
         {
            const rectangle_t shown = drw.get_bounds().apply(to_layer);
            if (!shown.is_invalid() && shown.width > 0. && shown.height > 0.)
               region = shown;
         }

         const bool is_same_region = (region.x == my_placements_region.x && region.y == my_placements_region.y
                                   && region.width == my_placements_region.width && region.height == my_placements_region.height);
         if (my_are_placements_valid && is_same_region)
            return my_placements;

         my_placements.clear();
         if (const auto& tiling = unit().tiling)
         {
            if (!region.is_invalid())
               my_placements = tiling->placements(region);
         }
         else
         {
            // Without a tiling, the unit is the whole mosaic.
            my_placements.emplace_back();
         }

         my_placements_region = region;
         my_are_placements_valid = true;
         return my_placements;
      }

      void style_t::internal_draw(ui::drawing_t& drw)
      {
         if (unit().is_empty())
            return;

         const std::vector<tiling_placement_t>& placements = find_placements(drw);

         const int pass_count = get_pass_count();
         for (int pass = 0; pass < pass_count; ++pass)
         {
            for (const tiling_placement_t& placement : placements)
            {
               drw.push_transform();
               drw.compose(placement.trf);
               draw_unit(drw, placement, pass);
               drw.pop_transform();
            }
         }
      }

      void style_t::make_similar(const layer_t& other)
      {
         layer_t::make_similar(other);

         if (const style_t* other_style = dynamic_cast<const style_t*>(&other))
         {
            set_unit(other_style->my_unit);
            set_region(other_style->my_region);
         }
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
