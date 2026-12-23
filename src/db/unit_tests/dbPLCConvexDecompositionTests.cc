
/*

  KLayout Layout Viewer
  Copyright (C) 2006-2026 Matthias Koefferlein

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA

*/


#include "dbPLCConvexDecomposition.h"
#include "dbWriter.h"
#include "dbReader.h"
#include "dbLayout.h"
#include "dbRegionProcessors.h"
#include "dbTestSupport.h"
#include "tlUnitTest.h"
#include "tlStream.h"
#include "tlFileUtils.h"

#include <set>
#include <vector>
#include <cstdlib>
#include <cmath>

class TestableConvexDecomposition
  : public db::plc::ConvexDecomposition
{
public:
  using db::plc::ConvexDecomposition::ConvexDecomposition;
};

TEST(basic)
{
  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  db::Point contour[] = {
    db::Point (0, 0),
    db::Point (0, 100),
    db::Point (1000, 100),
    db::Point (1000, 500),
    db::Point (1100, 500),
    db::Point (1100, 100),
    db::Point (2100, 100),
    db::Point (2100, 0)
  };

  db::Point contour2[] = {
    db::Point (4000, 0),
    db::Point (4000, 100),
    db::Point (5000, 100),
    db::Point (5000, 500),
    db::Point (5100, 500),
    db::Point (5100, 100),
    db::Point (6100, 100),
    db::Point (6100, -1000),
    db::Point (4150, -1000),
    db::Point (4150, 0)
  };

  db::Region region;

  db::Polygon poly;
  poly.assign_hull (contour + 0, contour + sizeof (contour) / sizeof (contour[0]));
  region.insert (poly);

  poly.clear ();
  poly.assign_hull (contour2 + 0, contour2 + sizeof (contour2) / sizeof (contour2[0]));
  region.insert (poly);

  double dbu = 0.001;

  db::plc::ConvexDecompositionParameters param;
  decomp.decompose (region, param, dbu);

  std::unique_ptr<db::Layout> ly (plc.to_layout ());
  db::compare_layouts (_this, *ly, tl::testdata () + "/algo/hm_decomposition_au1.gds");

  param.with_segments = true;
  param.split_edges = false;
  decomp.decompose (region, param, dbu);

  ly.reset (plc.to_layout ());
  db::compare_layouts (_this, *ly, tl::testdata () + "/algo/hm_decomposition_au2.gds");

  param.with_segments = false;
  param.split_edges = true;
  decomp.decompose (region, param, dbu);

  ly.reset (plc.to_layout ());
  db::compare_layouts (_this, *ly, tl::testdata () + "/algo/hm_decomposition_au3.gds");

  param.with_segments = true;
  param.split_edges = true;
  decomp.decompose (region, param, dbu);

  ly.reset (plc.to_layout ());
  db::compare_layouts (_this, *ly, tl::testdata () + "/algo/hm_decomposition_au4.gds");
}

TEST(problematic_polygon)
{
  db::Point contour[] = {
    db::Point (14590, 990),
    db::Point (6100, 990),
    db::Point (7360, 4450),
    db::Point (2280, 4450),
    db::Point (2280, 6120),
    db::Point (7360, 6120),
    db::Point (8760, 7490),
    db::Point (13590, 17100),
    db::Point (10280, 6120),
    db::Point (26790, 13060),
    db::Point (41270, 970)
  };

  db::Polygon poly;
  poly.assign_hull (contour + 0, contour + sizeof (contour) / sizeof (contour[0]));

  double dbu = 0.001;

  db::plc::ConvexDecompositionParameters param;
  param.with_segments = true;
  param.split_edges = false;

  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  decomp.decompose (poly, param, dbu);

  std::unique_ptr<db::Layout> ly (plc.to_layout ());
  db::compare_layouts (_this, *ly, tl::testdata () + "/algo/hm_decomposition_au5.gds");
}

TEST(problematic_polygon2)
{
  db::Point contour[] = {
    db::Point (-2100, 200),
    db::Point (-2100, 2000),
    db::Point (-500, 2000),
    db::Point (-500, 1700),
    db::Point (-849, 1700),
    db::Point (-947, 1690),
    db::Point (-1043, 1671),
    db::Point (-1137, 1643),
    db::Point (-1228, 1605),
    db::Point (-1315, 1559),
    db::Point (-1396, 1504),
    db::Point (-1472, 1442),
    db::Point (-1542, 1372),
    db::Point (-1604, 1296),
    db::Point (-1659, 1215),
    db::Point (-1705, 1128),
    db::Point (-1743, 1037),
    db::Point (-1771, 943),
    db::Point (-1790, 847),
    db::Point (-1800, 749),
    db::Point (-1800, 200)
  };

  db::Polygon poly;
  poly.assign_hull (contour + 0, contour + sizeof (contour) / sizeof (contour[0]));

  double dbu = 0.001;

  db::plc::ConvexDecompositionParameters param;
  param.with_segments = false;
  param.split_edges = false;
  param.tri_param.max_area = 1000000;
  param.tri_param.min_b = 0.5;

  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  decomp.decompose (poly, param, dbu);

  std::unique_ptr<db::Layout> ly (plc.to_layout ());
  db::compare_layouts (_this, *ly, tl::testdata () + "/algo/hm_decomposition_au6.gds");
}

TEST(polygon_with_holes)
{
  db::Layout ly;
  tl::InputStream s (tl::testdata () + "/algo/hm_decomposition_7.gds");
  db::Reader reader (s);
  reader.read (ly);

  unsigned int l1 = ly.get_layer (db::LayerProperties (1, 0));
  const db::Cell &top = ly.cell (*ly.begin_top_down ());

  db::Region r (db::RecursiveShapeIterator (ly, top, l1));
  r.merge ();
  db::Polygon poly = *r.begin ();

  double dbu = 0.001;

  db::plc::ConvexDecompositionParameters param;
  param.with_segments = false;
  param.split_edges = false;
  param.tri_param.max_area = 1000000;
  param.tri_param.min_b = 0.5;

  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  decomp.decompose (poly, param, dbu);

  std::unique_ptr<db::Layout> ly_out (plc.to_layout ());
  db::compare_layouts (_this, *ly_out, tl::testdata () + "/algo/hm_decomposition_au7.gds");
}

TEST(issue_2574)
{
  //  This is rather a smoke test. The results are not very exciting ...

  std::vector<db::Point> pts1 = { db::Point (-9, -16), db::Point (2, 5), db::Point (16, -12) };
  std::vector<db::Point> pts2 = { db::Point (2, 5), db::Point (-11, 15), db::Point (4, 10) };

  db::Region region;
  db::Polygon poly;
  poly.assign_hull (pts1.begin (), pts1.end ());
  region.insert (poly);
  poly.assign_hull (pts2.begin (), pts2.end ());
  region.insert (poly);

  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  double dbu = 0.001;

  db::plc::ConvexDecompositionParameters param;

  param.with_segments = false;
  decomp.decompose (region, param, dbu);

  {
    std::unique_ptr<db::Layout> ly_out (plc.to_layout ());
    db::compare_layouts (_this, *ly_out, tl::testdata () + "/algo/hm_decomposition_au8.gds");
  }

  param.with_segments = true;
  decomp.decompose (region, param, dbu);

  {
    std::unique_ptr<db::Layout> ly_out (plc.to_layout ());
    db::compare_layouts (_this, *ly_out, tl::testdata () + "/algo/hm_decomposition_au8.gds");
  }
}

TEST(issue_2575)
{
  //  This is rather a smoke test. The results are not very exciting ...

  std::vector<db::Point> pts1 = { db::Point (-33, -36), db::Point (-27, 48), db::Point (2, 43), db::Point (-18, 37), db::Point (-22, 22) };

  db::Region region;
  db::Polygon poly;
  poly.assign_hull (pts1.begin (), pts1.end ());
  region.insert (poly);

  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  double dbu = 0.001;

  db::plc::ConvexDecompositionParameters param;

  param.with_segments = false;
  decomp.decompose (region, param, dbu);

  {
    std::unique_ptr<db::Layout> ly_out (plc.to_layout ());
    db::compare_layouts (_this, *ly_out, tl::testdata () + "/algo/hm_decomposition_au9.gds");
  }
}

bool run_basic_decomposition_test (tl::TestBase *_this, const db::Polygon &poly, double dbu, const std::string &res, bool with_segments = false, double min_b = 0.0, double max_area = 0.0)
{
  bool ok = true;

  db::VCplxTrans from_dbu = db::CplxTrans (dbu).inverted ();

  db::plc::ConvexDecompositionParameters param;
  param.tri_param.min_b = min_b;
  param.tri_param.max_area = max_area;

  db::plc::Graph plc;
  TestableConvexDecomposition decomp (&plc);

  param.with_segments = with_segments;

  std::set<db::Point> vertexes;
  for (auto e = poly.begin_edge (); !e.at_end (); ++e) {
    vertexes.insert ((*e).p1 ());
  }

  db::Region region (poly);
  decomp.decompose (region, param, dbu);

  //  for debugging:
  //  plc.dump ("debug.gds");

  double a = 0;

  for (auto t = plc.begin (); t != plc.end (); ++t) {

    db::DPolygon p = t->polygon ();
    a += double (p.area2 ()) * 0.5 / (dbu * dbu);

    if (! db::is_convex (p)) {
      EXPECT_EQ (db::is_convex (p), true);
      tl::info << "Failing polygon: " << p.to_string ();
      ok = false;
    }

    if (p.area2 () < db::epsilon * db::epsilon) {
      EXPECT_GE (p.area2 (), 0.0);
      tl::info << "Failing polygon: " << p.to_string ();
      ok = false;
    }

    if (! param.with_segments && min_b == 0.0) {
      //  only original vertexes need to be in the output with segments off
      bool new_vertexes = false;
      for (auto e = p.begin_edge (); !e.at_end (); ++e) {
        db::Point pt = from_dbu * (*e).p1 ();
        if (vertexes.find (pt) == vertexes.end ()) {
          new_vertexes = true;
          tl::info << "Unexpected new vertex: " << pt.to_string ();
        }
      }
      if (new_vertexes) {
        tl::info << "Failing polygon: " << p.to_string ();
        EXPECT_EQ (new_vertexes, false);
        ok = false;
      }
    }

  }

  if (! res.empty ()) {
    if (plc.to_string () != res) {
      EXPECT_EQ (plc.to_string (), res);
      ok = false;
    }
  }

  if (! param.with_segments && min_b == 0.0) {
    if (tl::to_string (double (poly.area2 ()) * 0.5) != tl::to_string (a)) {
      EXPECT_EQ (tl::to_string (double (poly.area2 ()) * 0.5), tl::to_string (a));
      ok = false;
    }
  }

  return ok;
}

bool run_basic_decomposition_test (tl::TestBase *_this, const std::vector<db::Point> &contour, double dbu, const std::string &res, bool with_segments = false, double min_b = 0.0, double max_area = 0.0)
{
  db::Polygon poly;
  poly.assign_hull (contour.begin (), contour.end ());
  return run_basic_decomposition_test (_this, poly, dbu, res, with_segments, min_b, max_area);
}

TEST(decompose_many_simple)
{
  db::Layout ly;

  {
    std::string fn (tl::testdata ());
    fn += "/algo/plc_polygons.gds.gz";
    tl::InputStream stream (fn);
    db::Reader reader (stream);
    reader.read (ly);
  }

  db::cell_index_type top_cell_index = *ly.begin_top_down ();
  db::Cell &top_cell = ly.cell (top_cell_index);

  unsigned int l1 = ly.get_layer (db::LayerProperties (1, 0));

  size_t n = 0;
  size_t fails = 0;

  for (auto p = top_cell.shapes (l1).begin (db::ShapeIterator::Polygons); ! p.at_end (); ++p) {
    db::Polygon poly;
    p->polygon (poly);
    db::Region r (poly);
    for (auto pr = r.begin_merged (); ! pr.at_end (); ++pr) {
      if (! run_basic_decomposition_test (_this, *pr, 0.001, "", false, 0.0)) {
        tl::info << "Failed on polygon: " << pr->to_string ();
        ++fails;
      }
      ++n;
    }
  }

  tl::info << "Tested " << n << " polygons with b_min=0/no segments with " << fails << " fails.";
}

TEST(decompose_many_with_segments)
{
  db::Layout ly;

  {
    std::string fn (tl::testdata ());
    fn += "/algo/plc_polygons.gds.gz";
    tl::InputStream stream (fn);
    db::Reader reader (stream);
    reader.read (ly);
  }

  db::cell_index_type top_cell_index = *ly.begin_top_down ();
  db::Cell &top_cell = ly.cell (top_cell_index);

  unsigned int l1 = ly.get_layer (db::LayerProperties (1, 0));

  size_t n = 0;
  size_t fails = 0;

  for (auto p = top_cell.shapes (l1).begin (db::ShapeIterator::Polygons); ! p.at_end (); ++p) {
    db::Polygon poly;
    p->polygon (poly);
    db::Region r (poly);
    for (auto pr = r.begin_merged (); ! pr.at_end (); ++pr) {
      if (! run_basic_decomposition_test (_this, *pr, 0.001, "", true, 0.0)) {
        tl::info << "Failed on polygon: " << pr->to_string ();
        ++fails;
      }
      ++n;
    }
  }

  tl::info << "Tested " << n << " polygons with b_min=0/with segments with " << fails << " fails.";
}

TEST(decompose_many_with_bmin)
{
  db::Layout ly;

  {
    std::string fn (tl::testdata ());
    fn += "/algo/plc_polygons.gds.gz";
    tl::InputStream stream (fn);
    db::Reader reader (stream);
    reader.read (ly);
  }

  db::cell_index_type top_cell_index = *ly.begin_top_down ();
  db::Cell &top_cell = ly.cell (top_cell_index);

  unsigned int l1 = ly.get_layer (db::LayerProperties (1, 0));

  size_t n = 0;
  size_t fails = 0;

  for (auto p = top_cell.shapes (l1).begin (db::ShapeIterator::Polygons); ! p.at_end (); ++p) {
    db::Polygon poly;
    p->polygon (poly);
    db::Region r (poly);
    for (auto pr = r.begin_merged (); ! pr.at_end (); ++pr) {
      if (! run_basic_decomposition_test (_this, *pr, 0.001, "", false, 0.5)) {
        tl::info << "Failed on polygon: " << pr->to_string ();
        ++fails;
      }
      ++n;
    }
  }

  tl::info << "Tested " << n << " polygons with b_min=0.5/no segments with " << fails << " fails.";
}

TEST(decompose_many_with_both_bmin_and_segments)
{
  db::Layout ly;

  {
    std::string fn (tl::testdata ());
    fn += "/algo/plc_polygons.gds.gz";
    tl::InputStream stream (fn);
    db::Reader reader (stream);
    reader.read (ly);
  }

  db::cell_index_type top_cell_index = *ly.begin_top_down ();
  db::Cell &top_cell = ly.cell (top_cell_index);

  unsigned int l1 = ly.get_layer (db::LayerProperties (1, 0));

  size_t n = 0;
  size_t fails = 0;

  for (auto p = top_cell.shapes (l1).begin (db::ShapeIterator::Polygons); ! p.at_end (); ++p) {
    db::Polygon poly;
    p->polygon (poly);
    db::Region r (poly);
    for (auto pr = r.begin_merged (); ! pr.at_end (); ++pr) {
      if (! run_basic_decomposition_test (_this, *pr, 0.001, "", true, 0.5)) {
        tl::info << "Failed on polygon: " << pr->to_string ();
        ++fails;
      }
      ++n;
    }
  }

  tl::info << "Tested " << n << " polygons with b_min=0.5/with segments with " << fails << " fails.";
}

TEST(self_touching)
{
  db::Polygon p;
  tl::Extractor ex ("(2,0;2,5;6,2;2,3;8,0)");
  ex.read (p);


  run_basic_decomposition_test (_this, p, 0.001, "((0.006, 0.002), (0.002, 0.003), (0.002, 0.005)), ((0.002, 0.003), (0.008, 0), (0.002, 0))", false, 0.0);
  run_basic_decomposition_test (_this, p, 0.001, "((0.006, 0.002), (0.002, 0.003), (0.002, 0.005)), ((0.002, 0.003), (0.008, 0), (0.002, 0))", true, 0.0);
}
