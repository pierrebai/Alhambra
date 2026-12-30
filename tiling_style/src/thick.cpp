#include <dak/tiling_style/thick.h>

#include <dak/utility/text.h>

#include <dak/ui/drawing.h>

namespace dak
{
   namespace tiling_style
   {
      using ui::stroke_t;
      using utility::L;

      std::shared_ptr<layer_t> thick_t::clone() const
      {
         return std::make_shared<thick_t>(*this);
      }

      void thick_t::make_similar(const layer_t& other)
      {
         colored_t::make_similar(other);

         if (const thick_t* other_thick = dynamic_cast<const thick_t*>(&other))
         {
            width         = other_thick->width;
            outline_width = other_thick->outline_width;
            outline_color = other_thick->outline_color;
            join          = other_thick->join;
         }
      }

      bool thick_t::operator==(const layer_t& other) const
      {
         if (!colored_t::operator==(other))
            return false;

         if (const thick_t* other_thick = dynamic_cast<const thick_t*>(&other))
         {
            return dak::utility::near(width, other_thick->width)
                && dak::utility::near(outline_width, other_thick->outline_width)
                && outline_color == other_thick->outline_color
                && join == other_thick->join;
         }

         return false;
      }

      std::wstring thick_t::describe() const
      {
         return L::t(L"Thick");
      }

      ui::stroke_t thick_t::get_stroke(ui::drawing_t& drw, double sw) const
      {
         const double w = drw.get_transform().dist_from_zero(sw);
         return stroke_t(w,
            join == stroke_t::join_style_t::round ? stroke_t::cap_style_t::round : stroke_t::cap_style_t::flat,
            join);
      }

      void thick_t::draw_edges(ui::drawing_t& drw, double width) const
      {
         // Note: the continuation of an edge can be in an adjacent copy
         //       of the unit, so we look for it in the neighbourhood.
         const geometry::edges_map_t& neighbourhood = map();
         const geometry::edges_map_t::edges_t& edges = neighbourhood.all();

         drw.set_stroke(get_stroke(drw, width));
         for (const size_t edge_index : unit().get_owned_edges())
         {
            if (edge_index == mosaic_unit_t::none)
               continue;

            const auto& e = edges[edge_index];
            const auto e2 = neighbourhood.continuation(e);
            if (e2.is_invalid())
            {
               drw.draw_line(e.p1, e.p2);
            }
            else
            {
               const auto p1 = e.p1.convex_sum(e.p2, 0.4);
               const auto p3 = e2.p1.convex_sum(e2.p2, 0.6);
               drw.draw_corner(p1, e.p2, p3);
            }
         }
      }

      int thick_t::get_pass_count() const
      {
         return utility::near_zero(outline_width) ? 1 : 2;
      }

      void thick_t::draw_unit(ui::drawing_t& drw, const tiling_placement_t&, int pass)
      {
         // Note: we multiply the width by two because all other styles using
         //       the width actully widen the drawing in both perpendicular
         //       directions by that width.
         const bool is_outline_pass = (get_pass_count() > 1 && pass == 0);
         if (is_outline_pass)
         {
            drw.set_color(outline_color);
            draw_edges(drw, outline_width + width * 2.);
         }
         else
         {
            drw.set_color(color);
            draw_edges(drw, width * 2);
         }
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
