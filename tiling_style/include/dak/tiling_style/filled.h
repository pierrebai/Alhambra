#pragma once

#ifndef DAK_TILING_STYLE_FILLED_H
#define DAK_TILING_STYLE_FILLED_H

#include <dak/tiling_style/colored.h>

#include <dak/geometry/face.h>
#include <dak/geometry/utility.h>

namespace dak
{
   namespace tiling_style
   {
      using geometry::polygon_t;

      ////////////////////////////////////////////////////////////////////////////
      //
      // A rendering style that converts the map to a collection of 
      // polygonal faces.  The faces are divided into two groups according to
      // a two-colouring of the map (which is always possible for the
      // kinds of Islamic designs we're building).

      class filled_t : public colored_t
      {
      public:
         // Control what gets drawn.
         bool draw_inside = true;
         bool draw_outside = false;

         // Creation.
         filled_t() { }
         filled_t(const ui::color_t& c) : colored_t(c) {}

         // Copy a layer.
         std::shared_ptr<layer_t> clone() const override;
         void make_similar(const layer_t& other) override;

         // Retrieve a description of this style.
         std::wstring describe() const override;

         // Comparison.
         bool operator==(const layer_t& other) const override;

         // Set the mosaic unit used as the basis to build the style.
         void set_unit(const std::shared_ptr<const mosaic_unit_t>& unit) override;

      protected:
         // Draw one copy of the unit.
         void draw_unit(ui::drawing_t& drw, const tiling_placement_t& placement, int pass) override;

         // A face that the unit must draw.
         //
         // The two-colouring of the faces can be the opposite in the next
         // copy of the unit, like the squares of a checker-board. So we keep
         // if the face is inside in the unit itself and if that alternates
         // along each of the two tiling indices of the copies.
         struct owned_face_t
         {
            polygon_t face;
            bool is_inside = true;
            bool alternates_1 = false;
            bool alternates_2 = false;
         };

         // Find the faces that the unit must draw.
         void update_cached_faces();

         std::vector<owned_face_t> my_cached_faces;
         bool my_are_faces_cached = false;
      };
   }
}

#endif

// vim: sw=3 : sts=3 : et : sta : 
