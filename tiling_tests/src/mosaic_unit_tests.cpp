#include <dak/tiling/known_tilings.h>
#include <dak/tiling/mosaic.h>
#include <dak/tiling/rosette.h>
#include <dak/tiling/irregular_figure.h>
#include <dak/tiling/translation_tiling.h>

#include <dak/geometry/face.h>
#include <dak/geometry/utility.h>

#include <algorithm>
#include <cmath>

#include "CppUnitTest.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace dak::geometry;
using namespace dak::tiling;

namespace tiling_tests
{
   TEST_CLASS(mosaic_unit_tests)
   {
   public:
      #define KNOWN_TILINGS_DIR L"../../../tiling/tilings"

      // Create a mosaic with rosettes in regular tiles and inferred girih in the others.
      static std::shared_ptr<mosaic_t> make_mosaic(const std::shared_ptr<tiling_t>& tiling)
      {
         auto mo = std::make_shared<mosaic_t>(tiling);

         for (const auto& placed : mo->tiling->tiles)
         {
            const polygon_t& tile = placed.first;
            if (tile.is_regular())
               mo->tile_figures[tile] = std::make_shared<rosette_t>(int(tile.points.size()), 0.1, int(tile.points.size()) / 4);
         }

         for (const auto& placed : mo->tiling->tiles)
         {
            const polygon_t& tile = placed.first;
            if (!tile.is_regular())
               mo->tile_figures[tile] = std::make_shared<irregular_figure_t>(mo, tile);
         }

         return mo;
      }

      // A region centered on the tiling unit that is a few units wide.
      static rectangle_t make_region(const tiling_t& tiling)
      {
         const rectangle_t bounds = tiling.bounds();
         const double size = std::max(bounds.width, bounds.height) * 3;
         const point_t center = bounds.center();
         return rectangle_t(center.x - size, center.y - size, size * 2, size * 2);
      }

      static std::wstring message(const tiling_t& tiling, const wchar_t* text)
      {
         return tiling.name + L": " + text;
      }

      TEST_METHOD(mosaic_unit_repeated_is_same_as_constructed_region)
      {
         std::vector<std::wstring> errors;
         known_tilings_t tilings = read_tilings(KNOWN_TILINGS_DIR, errors);
         Assert::IsFalse(tilings.empty());

         for (const auto& name_and_tiling : tilings)
         {
            const auto& tiling = name_and_tiling.second;
            const auto mo = make_mosaic(tiling);
            const rectangle_t region = make_region(*tiling);

            const edges_map_t expected_map = mo->construct(region);

            const mosaic_unit_t unit = mo->construct_unit();
            const auto placements = mo->placements(region);
            Assert::AreEqual(tiling->count_fill_copies(region) > 0, placements.size() > 0, message(*tiling, L"no placement").c_str());

            edges_map_t repeated_map;
            repeated_map.reserve(unit.unit_map.all().size() * placements.size());
            repeated_map.begin_merge_non_overlapping();
            for (const auto& placement : placements)
               repeated_map.merge_non_overlapping(unit.unit_map.apply(placement.trf));
            repeated_map.end_merge_non_overlapping();

            Assert::AreEqual(expected_map.all().size(), repeated_map.all().size(), message(*tiling, L"different number of edges").c_str());
            for (const edge_t& edge : expected_map.all())
               Assert::IsTrue(repeated_map.contains(edge), message(*tiling, L"missing edge").c_str());
         }
      }

      TEST_METHOD(mosaic_unit_neighbourhood_is_valid)
      {
         std::vector<std::wstring> errors;
         known_tilings_t tilings = read_tilings(KNOWN_TILINGS_DIR, errors);

         for (const auto& name_and_tiling : tilings)
         {
            const auto& tiling = name_and_tiling.second;
            const auto mo = make_mosaic(tiling);
            const mosaic_unit_t unit = mo->construct_unit();

            if (unit.is_empty())
               continue;

            Assert::IsTrue(unit.unit_copy < unit.copies.size(), message(*tiling, L"no unit copy").c_str());
            Assert::AreEqual(0, unit.copies[unit.unit_copy].index_1, message(*tiling, L"unit copy is not at zero").c_str());
            Assert::AreEqual(0, unit.copies[unit.unit_copy].index_2, message(*tiling, L"unit copy is not at zero").c_str());

            const auto map_errors = unit.neighbourhood_map.verify();
            Assert::AreEqual<size_t>(0, map_errors.size(), map_errors.size() > 0 ? message(*tiling, map_errors[0].c_str()).c_str() : L"no error");

            const auto& edges = unit.neighbourhood_map.all();
            Assert::AreEqual(unit.unit_map.all().size() * unit.copies.size(), edges.size(), message(*tiling, L"wrong number of edges in the neighbourhood").c_str());

            // Every edge is a copy of a unit edge and the unit owns exactly its own edges.
            size_t owned_count = 0;
            for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
            {
               Assert::AreNotEqual(mosaic_unit_t::none, unit.get_edge_copy(edge_index), message(*tiling, L"edge without a copy").c_str());
               Assert::AreNotEqual(mosaic_unit_t::none, unit.get_unit_edge(edge_index), message(*tiling, L"edge without a unit edge").c_str());
               if (unit.owns_edge(edge_index))
               {
                  owned_count += 1;
                  Assert::IsTrue(unit.unit_map.contains(edges[edge_index]), message(*tiling, L"owned edge not in the unit").c_str());
               }
            }
            Assert::AreEqual(unit.unit_map.all().size(), owned_count, message(*tiling, L"wrong number of owned edges").c_str());
         }
      }

      TEST_METHOD(mosaic_unit_connections_are_same_as_constructed_region)
      {
         std::vector<std::wstring> errors;
         known_tilings_t tilings = read_tilings(KNOWN_TILINGS_DIR, errors);

         for (const auto& name_and_tiling : tilings)
         {
            // Note: inflation tilings do not fill toward the center, so the unit is
            //       on the border of the constructed region and cannot be compared.
            const auto& tiling = name_and_tiling.second;
            if (!std::dynamic_pointer_cast<translation_tiling_t>(tiling))
               continue;

            const auto mo = make_mosaic(tiling);
            const edges_map_t expected_map = mo->construct(make_region(*tiling));
            const mosaic_unit_t unit = mo->construct_unit();

            const auto& edges = unit.neighbourhood_map.all();
            for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
            {
               if (!unit.owns_edge(edge_index))
                  continue;

               const edge_t& edge = edges[edge_index];
               Assert::AreEqual(expected_map.outbounds(edge.p1).size(), unit.get_connection_count(edge_index), message(*tiling, L"different number of connections").c_str());
               Assert::AreEqual(expected_map.outbounds(edge.p1).size(), unit.neighbourhood_map.outbounds(edge.p1).size(), message(*tiling, L"different number of connections in the neighbourhood").c_str());
               Assert::IsTrue(expected_map.continuation(edge) == unit.neighbourhood_map.continuation(edge), message(*tiling, L"different continuation").c_str());
            }
         }
      }

      TEST_METHOD(mosaic_unit_edges_are_found_in_relative_copies)
      {
         std::vector<std::wstring> errors;
         known_tilings_t tilings = read_tilings(KNOWN_TILINGS_DIR, errors);

         for (const auto& name_and_tiling : tilings)
         {
            const auto& tiling = name_and_tiling.second;
            const auto mo = make_mosaic(tiling);
            const mosaic_unit_t unit = mo->construct_unit();

            const auto& edges = unit.neighbourhood_map.all();
            for (size_t edge_index = 0; edge_index < edges.size(); ++edge_index)
            {
               if (!unit.owns_edge(edge_index))
                  continue;

               Assert::AreEqual(edge_index, unit.find_edge_in_relative_copy(edge_index, 0, 0), message(*tiling, L"edge not found in its own copy").c_str());

               for (const auto& copy : unit.copies)
               {
                  const size_t other_index = unit.find_edge_in_relative_copy(edge_index, copy.index_1, copy.index_2);
                  Assert::AreNotEqual(mosaic_unit_t::none, other_index, message(*tiling, L"edge not found in another copy").c_str());
                  Assert::IsTrue(edges[edge_index].apply(copy.trf) == edges[other_index], message(*tiling, L"wrong edge found in another copy").c_str());
                  Assert::AreEqual(edge_index, unit.find_edge_in_relative_copy(other_index, -copy.index_1, -copy.index_2), message(*tiling, L"edge not found back from another copy").c_str());
               }
            }
         }
      }

      TEST_METHOD(mosaic_unit_faces_have_one_owner)
      {
         std::vector<std::wstring> errors;
         known_tilings_t tilings = read_tilings(KNOWN_TILINGS_DIR, errors);

         for (const auto& name_and_tiling : tilings)
         {
            // Note: inflation tilings do not fill toward the center, so the unit is
            //       on the border of the constructed region and cannot be compared.
            const auto& tiling = name_and_tiling.second;
            if (!std::dynamic_pointer_cast<translation_tiling_t>(tiling))
               continue;

            const auto mo = make_mosaic(tiling);
            const mosaic_unit_t unit = mo->construct_unit();
            if (unit.is_empty())
               continue;

            // The faces owned by the unit, repeated for each placement...
            std::vector<point_t> repeated_centers;
            {
               face_t::faces_t white, black, red, exteriors;
               face_t::make_faces(unit.neighbourhood_map, white, black, red, exteriors);

               std::vector<point_t> owned_centers;
               for (const face_t::faces_t* faces : { &white, &black, &red })
                  for (const polygon_t& face : *faces)
                     if (unit.owns_edges(unit.find_polygon_edges(face)))
                        owned_centers.emplace_back(face.center());

               Assert::IsFalse(owned_centers.empty(), message(*tiling, L"no owned face").c_str());

               const rectangle_t region = make_region(*tiling);
               for (const auto& placement : mo->placements(region))
                  for (const point_t& center : owned_centers)
                     repeated_centers.emplace_back(center.apply(placement.trf));
            }
            std::sort(repeated_centers.begin(), repeated_centers.end(), [](const point_t& a, const point_t& b) { return a.x < b.x; });

            // ... must be the faces of the mosaic constructed for the same region.
            // We only compare the faces near the unit to avoid the incomplete faces
            // on the border of the region.
            const rectangle_t region = make_region(*tiling);
            const rectangle_t tiling_bounds = tiling->bounds();
            const double tolerance = std::max(tiling_bounds.width, tiling_bounds.height) * 1e-5;

            const edges_map_t expected_map = mo->construct(region);
            face_t::faces_t white, black, red, exteriors;
            face_t::make_faces(expected_map, white, black, red, exteriors);

            // Note: some figures inferred for this test extend outside their tile and
            //       cross the figures of other tiles without being connected to them.
            //       The faces of such a mosaic are not valid and cannot be compared.
            if (face_t::verify(expected_map, white, black, red, exteriors).size() > 0)
               continue;

            std::vector<point_t> expected_centers;
            for (const face_t::faces_t* faces : { &white, &black, &red })
               for (const polygon_t& face : *faces)
                  expected_centers.emplace_back(face.center());
            std::sort(expected_centers.begin(), expected_centers.end(), [](const point_t& a, const point_t& b) { return a.x < b.x; });

            auto count_centers = [tolerance](const std::vector<point_t>& centers, const point_t& center) -> int
            {
               int count = 0;
               auto iter = std::lower_bound(centers.begin(), centers.end(), center.x - tolerance, [](const point_t& a, double x) { return a.x < x; });
               for (; iter != centers.end() && iter->x <= center.x + tolerance; ++iter)
                  if (std::abs(iter->y - center.y) <= tolerance)
                     count += 1;
               return count;
            };

            // Note: different faces can have the same center, for example when
            //       a face surrounds another, so we compare how many there are.
            size_t compared_count = 0;
            for (const point_t& center : expected_centers)
            {
               if (std::abs(center.x - region.center().x) > region.width / 6 || std::abs(center.y - region.center().y) > region.height / 6)
                  continue;

               Assert::AreEqual(count_centers(expected_centers, center), count_centers(repeated_centers, center), message(*tiling, L"face not owned exactly once").c_str());
               compared_count += 1;
            }

            Assert::IsTrue(compared_count > 0, message(*tiling, L"no face compared").c_str());
         }
      }

      TEST_METHOD(mosaic_unit_alternation_is_found)
      {
         std::vector<std::wstring> errors;
         known_tilings_t tilings = read_tilings(KNOWN_TILINGS_DIR, errors);

         for (const auto& name_and_tiling : tilings)
         {
            const auto& tiling = name_and_tiling.second;
            const auto mo = make_mosaic(tiling);
            const mosaic_unit_t unit = mo->construct_unit();
            if (unit.is_empty())
               continue;

            // Verify with made-up states that alternate with the indices of the copies.
            for (const auto& expected : { std::pair<bool, bool>(false, false), std::pair<bool, bool>(true, false),
                                          std::pair<bool, bool>(false, true),  std::pair<bool, bool>(true, true) })
            {
               auto get_state = [&unit, &expected](size_t edge_index) -> int
               {
                  const tiling_placement_t& copy = unit.copies[unit.get_edge_copy(edge_index)];
                  return ((copy.index_1 & 1) && expected.first) != ((copy.index_2 & 1) && expected.second) ? 1 : 0;
               };

               // Note: the alternation can only be seen if the neighbourhood
               //       contains copies with odd indices in that direction.
               bool has_odd_1 = false;
               bool has_odd_2 = false;
               for (const auto& copy : unit.copies)
               {
                  has_odd_1 |= (copy.index_1 & 1) && !(copy.index_2 & 1);
                  has_odd_2 |= (copy.index_2 & 1) && !(copy.index_1 & 1);
               }
               if (!has_odd_1 || !has_odd_2)
                  continue;

               const size_t edge_index = unit.find_edge(unit.unit_map.all().front());
               Assert::AreNotEqual(mosaic_unit_t::none, edge_index);
               Assert::IsTrue(expected == unit.find_alternation(edge_index, get_state), message(*tiling, L"wrong alternation").c_str());
            }
         }
      }
   };
}

// vim: sw=3 : sts=3 : et : sta :
