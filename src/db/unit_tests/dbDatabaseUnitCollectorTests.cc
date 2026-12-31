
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


#include "dbDatabaseUnitCollector.h"
#include "tlUnitTest.h"
#include "tlString.h"

TEST(1_Basic)
{
  db::DatabaseUnitCollector c;
  EXPECT_EQ (tl::to_string (c.dbu ()), "1");

  //  zero coordinates are ignored
  c += 0.0;
  c += db::DPoint (0.0, 0.0);
  EXPECT_EQ (tl::to_string (c.dbu ()), "1");

  //  integer coordinates do not change the DBU
  c += db::DPoint (2.0, 17.0);
  EXPECT_EQ (tl::to_string (c.dbu ()), "1");
}

TEST(2_Points)
{
  db::DatabaseUnitCollector c;
  c += db::DPoint (0.5, 1.5);
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.5");

  c += db::DPoint (-0.25, 0.0);
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.25");

  db::DatabaseUnitCollector c2;
  c2 += db::DPoint (0.1, 0.25);
  EXPECT_EQ (tl::to_string (c2.dbu ()), "0.05");
}

TEST(3_LowerLimit)
{
  db::DatabaseUnitCollector c;
  c += 0.1234567;
  EXPECT_EQ (tl::to_string (c.dbu ()), "1e-05");
}

TEST(4_Box)
{
  db::DatabaseUnitCollector c;
  c += db::DBox ();
  EXPECT_EQ (tl::to_string (c.dbu ()), "1");

  c += db::DBox (0.0, 0.0, 1.0, 2.5);
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.5");
}

TEST(5_Edge)
{
  db::DatabaseUnitCollector c;
  c += db::DEdge (db::DPoint (0.0, 0.0), db::DPoint (1.0, 0.2));
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.2");
}

TEST(6_Path)
{
  db::DPoint pts[] = { db::DPoint (0.0, 0.0), db::DPoint (1.0, 0.0), db::DPoint (1.0, 2.0) };

  //  half width counts
  db::DatabaseUnitCollector c;
  c += db::DPath (pts + 0, pts + 3, 0.2);
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.1");

  //  extensions count
  db::DatabaseUnitCollector c2;
  c2 += db::DPath (pts + 0, pts + 3, 2.0, 0.25, 0.0);
  EXPECT_EQ (tl::to_string (c2.dbu ()), "0.25");

  db::DatabaseUnitCollector c3;
  c3 += db::DPath (pts + 0, pts + 3, 2.0, 0.0, 0.125);
  EXPECT_EQ (tl::to_string (c3.dbu ()), "0.125");

  //  points count
  db::DPoint pts2[] = { db::DPoint (0.0, 0.0), db::DPoint (0.5, 0.0) };
  db::DatabaseUnitCollector c4;
  c4 += db::DPath (pts2 + 0, pts2 + 2, 2.0);
  EXPECT_EQ (tl::to_string (c4.dbu ()), "0.5");
}

TEST(7_Polygon)
{
  db::DPoint hull[] = { db::DPoint (0.0, 0.0), db::DPoint (0.0, 10.0), db::DPoint (10.0, 10.0), db::DPoint (10.0, 0.0) };
  db::DPoint hole[] = { db::DPoint (1.0, 1.0), db::DPoint (1.0, 2.0), db::DPoint (2.25, 2.0), db::DPoint (2.25, 1.0) };

  db::DPolygon poly;
  poly.assign_hull (hull + 0, hull + 4);

  db::DatabaseUnitCollector c;
  c += poly;
  EXPECT_EQ (tl::to_string (c.dbu ()), "1");

  //  the hole decides
  poly.insert_hole (hole + 0, hole + 4);

  db::DatabaseUnitCollector c2;
  c2 += poly;
  EXPECT_EQ (tl::to_string (c2.dbu ()), "0.25");
}

TEST(8_SimplePolygon)
{
  db::DPoint hull[] = { db::DPoint (0.0, 0.0), db::DPoint (0.0, 1.5), db::DPoint (1.0, 1.5), db::DPoint (1.0, 0.0) };

  db::DSimplePolygon poly;
  poly.assign_hull (hull + 0, hull + 4);

  db::DatabaseUnitCollector c;
  c += poly;
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.5");
}

TEST(9_EdgePair)
{
  //  both edges count
  db::DatabaseUnitCollector c;
  c += db::DEdgePair (db::DEdge (db::DPoint (0.0, 0.0), db::DPoint (1.0, 0.0)), db::DEdge (db::DPoint (0.0, 1.0), db::DPoint (1.0, 1.5)));
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.5");

  db::DatabaseUnitCollector c2;
  c2 += db::DEdgePair (db::DEdge (db::DPoint (0.0, 0.25), db::DPoint (1.0, 0.0)), db::DEdge (db::DPoint (0.0, 1.0), db::DPoint (1.0, 1.0)));
  EXPECT_EQ (tl::to_string (c2.dbu ()), "0.25");
}

TEST(10_Text)
{
  //  the position counts
  db::DatabaseUnitCollector c;
  c += db::DText ("ABC", db::DTrans (db::DVector (0.5, 2.0)));
  EXPECT_EQ (tl::to_string (c.dbu ()), "0.5");

  //  the rotation does not matter
  db::DatabaseUnitCollector c2;
  c2 += db::DText ("ABC", db::DTrans (db::DTrans::r90, db::DVector (1.0, 0.2)));
  EXPECT_EQ (tl::to_string (c2.dbu ()), "0.2");
}
