#include <dak/tiling_style/filled.h>

#include <dak/ui/drawing.h>

#include <dak/utility/text.h>

namespace dak
{
   namespace tiling_style
   {
      using utility::L;

      std::shared_ptr<layer_t> filled_t::clone() const
      {
         return std::make_shared<filled_t>(*this);
      }

      void filled_t::make_similar(const layer_t& other)
      {
         colored_t::make_similar(other);

         if (const filled_t* other_filled = dynamic_cast<const filled_t*>(&other))
         {
            draw_inside  = other_filled->draw_inside;
            draw_outside = other_filled->draw_outside;
         }
      }

      bool filled_t::operator==(const layer_t& other) const
      {
         if (!colored_t::operator==(other))
            return false;


         if (const filled_t* other_filled = dynamic_cast<const filled_t*>(&other))
         {
            return draw_inside == other_filled->draw_inside &&
                   draw_outside == other_filled->draw_outside;
         }

         return false;
      }

      std::wstring filled_t::describe() const
      {
         return L::t(L"Filled");
      }

      void filled_t::set_unit(const std::shared_ptr<const mosaic_unit_t>& unit)
      {
         my_cached_faces.clear();
         my_are_faces_cached = false;
         colored_t::set_unit(unit);
      }

      void filled_t::update_cached_faces()
      {
         my_cached_faces.clear();
         my_are_faces_cached = true;

         // Note: the faces on the border of the unit are made with edges of the
         //       adjacent copies, so the faces are made from the neighbourhood.
         const mosaic_unit_t& the_unit = unit();

         geometry::face_t::faces_t inside, outside, odd, exteriors;
         geometry::face_t::make_faces(the_unit.neighbourhood_map, inside, outside, odd, exteriors);

         // Keep on which side each edge is, to be able to compare
         // each face with the same face in the other copies.
         struct face_edges_t
         {
            const polygon_t* face;
            std::vector<size_t> edge_indices;
            bool is_inside;
         };

         std::vector<face_edges_t> faces_edges;
         faces_edges.reserve(inside.size() + outside.size());
         for (const polygon_t& face : inside)
            faces_edges.emplace_back(face_edges_t{ &face, the_unit.find_polygon_edges(face), true });
         for (const polygon_t& face : outside)
            faces_edges.emplace_back(face_edges_t{ &face, the_unit.find_polygon_edges(face), false });

         std::vector<int> edge_states(the_unit.neighbourhood_map.all().size(), -1);
         for (const face_edges_t& face_edges : faces_edges)
            for (const size_t edge_index : face_edges.edge_indices)
               if (edge_index != mosaic_unit_t::none)
                  edge_states[edge_index] = face_edges.is_inside ? 1 : 0;

         const auto get_edge_state = [&edge_states](size_t edge_index) -> int { return edge_states[edge_index]; };

         for (const face_edges_t& face_edges : faces_edges)
         {
            if (!the_unit.owns_edges(face_edges.edge_indices))
               continue;

            owned_face_t owned_face;
            owned_face.face = *face_edges.face;
            owned_face.is_inside = face_edges.is_inside;

            for (const size_t edge_index : face_edges.edge_indices)
            {
               if (edge_index == mosaic_unit_t::none || !the_unit.owns_edge(edge_index))
                  continue;

               const auto alternation = the_unit.find_alternation(edge_index, get_edge_state);
               owned_face.alternates_1 = alternation.first;
               owned_face.alternates_2 = alternation.second;
               break;
            }

            my_cached_faces.emplace_back(std::move(owned_face));
         }
      }

      void filled_t::draw_unit(ui::drawing_t& drw, const tiling_placement_t& placement, int)
      {
         if (!my_are_faces_cached)
            update_cached_faces();

         const bool is_odd_1 = (placement.index_1 & 1) != 0;
         const bool is_odd_2 = (placement.index_2 & 1) != 0;

         drw.set_color(color);
         for (const owned_face_t& owned_face : my_cached_faces)
         {
            const bool is_flipped = (owned_face.alternates_1 && is_odd_1) != (owned_face.alternates_2 && is_odd_2);
            const bool is_inside = (owned_face.is_inside != is_flipped);
            if (is_inside ? draw_inside : draw_outside)
               drw.fill_polygon(owned_face.face);
         }
      }
   }
}

// vim: sw=3 : sts=3 : et : sta : 
