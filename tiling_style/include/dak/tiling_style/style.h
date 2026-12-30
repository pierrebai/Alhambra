#pragma once

#ifndef DAK_TILING_STYLE_STYLE_H
#define DAK_TILING_STYLE_STYLE_H

#include <dak/tiling/mosaic_unit.h>

#include <dak/geometry/edges_map.h>
#include <dak/geometry/rectangle.h>
#include <dak/ui/layer.h>

#include <memory>
#include <vector>

namespace dak
{
   namespace tiling_style
   {
      using ui::layer_t;
      using geometry::point_t;
      using geometry::edges_map_t;
      using geometry::rectangle_t;
      using tiling::mosaic_unit_t;
      using tiling::tiling_placement_t;

      ////////////////////////////////////////////////////////////////////////////
      //
      // A style encapsulates drawing a mosaic with some interesting style.
      //
      // A mosaic is one unit repeated many times. The style only receives
      // the edges of one unit and the placements where the unit is repeated.
      // The sub-classes draw the unit and the style repeats that drawing for
      // each placement. This way, whatever a style needs to calculate from
      // the edges is only calculated for one unit.
      //
      // The placements are found when drawing, to fill the area that the drawing
      // shows. That way the mosaic always fills the view, even after moving or
      // zooming it.

      class style_t : public layer_t
      {
      public:
         // Create an empty style.
         style_t() { }

         // Retrieve a description of this style.
         virtual std::wstring describe() const = 0;

         // Set or access the mosaic unit used as the basis to build the style.
         const std::shared_ptr<const mosaic_unit_t>& get_unit() const { return my_unit; }
         virtual void set_unit(const std::shared_ptr<const mosaic_unit_t>& unit);

         // Set or access the area to fill, in the coordinates of the layer, when
         // the drawing does not know the area it shows, as is the case for file formats.
         // When drawing on the screen, the area shown by the drawing is used instead.
         const rectangle_t& get_region() const { return my_region; }
         void set_region(const rectangle_t& region);

         // Copy a layer.
         void make_similar(const layer_t& other) override;

         // Comparison.
         virtual bool operator==(const layer_t& other) const { return layer_t::operator==(other); }

      protected:
         // Draw the unit for each placement.
         // The internal draw is called with the layer transform already applied.
         void internal_draw(ui::drawing_t& drw) override final;

         // How many times each copy of the unit is drawn.
         //
         // Some styles need to draw everything of one kind before drawing something else on top.
         // For example, all the outlines must be drawn before the colored strokes, otherwise the outline
         // of one copy hides the strokes of the adjacent copy. The style draws every copy
         // once for each pass before going to the next pass.
         virtual int get_pass_count() const { return 1; }

         // Draw one copy of the unit for the given pass.
         // It is called with the transform of the placement already applied.
         //
         // The sub-class must only draw what the unit owns. The placement is given
         // for styles that draw differently depending on which copy is drawn.
         virtual void draw_unit(ui::drawing_t& drw, const tiling_placement_t& placement, int pass) = 0;

         // The mosaic unit. It is empty if no unit was set.
         const mosaic_unit_t& unit() const;

         // The map of the unit and its neighbourhood, used to find how edges are connected.
         const edges_map_t& map() const { return unit().neighbourhood_map; }

      private:
         // Find the placements needed to fill the area of the drawing.
         const std::vector<tiling_placement_t>& find_placements(ui::drawing_t& drw);

         std::shared_ptr<const mosaic_unit_t> my_unit;
         rectangle_t my_region;

         // The placements and the area they were found for, to find them again only when the area changes.
         std::vector<tiling_placement_t> my_placements;
         rectangle_t my_placements_region;
         bool my_are_placements_valid = false;
      };
   }
}

#endif

// vim: sw=3 : sts=3 : et : sta : 
