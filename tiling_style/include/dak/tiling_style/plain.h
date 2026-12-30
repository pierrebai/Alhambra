#pragma once

#ifndef DAK_TILING_STYLE_PLAIN_H
#define DAK_TILING_STYLE_PLAIN_H

#include <dak/tiling_style/colored.h>

namespace dak
{
   namespace tiling_style
   {
      ////////////////////////////////////////////////////////////////////////////
      //
      // Render the map as a collection of colored line segments.

      class plain_t : public colored_t
      {
      public:
         // Creation.
         plain_t() { }
         plain_t(const ui::color_t& c) : colored_t(c) { }

         // Copy a layer.
         std::shared_ptr<layer_t> clone() const override;

         // Retrieve a description of this style.
         std::wstring describe() const override;

      protected:
         // Draw one copy of the unit.
         void draw_unit(ui::drawing_t& drw, const tiling_placement_t& placement, int pass) override;
      };
   }
}

#endif

// vim: sw=3 : sts=3 : et : sta : 
