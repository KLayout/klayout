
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
#include "tlMath.h"

#include <algorithm>
#include <cmath>

namespace db
{

DatabaseUnitCollector::DatabaseUnitCollector ()
  : m_dbu (1.0)
{
  //  .. nothing yet ..
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (double coord)
{
  if (fabs (coord) > db::epsilon) {
    m_dbu = tl::gcd (m_dbu, fabs (coord));
  }
  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DPoint &pt)
{
  *this += pt.x ();
  *this += pt.y ();
  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DBox &box)
{
  if (! box.empty ()) {
    *this += box.p1 ();
    *this += box.p2 ();
  }
  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DEdge &edge)
{
  *this += edge.p1 ();
  *this += edge.p2 ();
  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DEdgePair &edge_pair)
{
  *this += edge_pair.first ();
  *this += edge_pair.second ();
  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DPath &path)
{
  for (db::DPath::iterator p = path.begin (); p != path.end (); ++p) {
    *this += *p;
  }

  //  the path's outline is at half the width from the spine
  *this += 0.5 * path.width ();
  *this += path.bgn_ext ();
  *this += path.end_ext ();

  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DPolygon &poly)
{
  for (db::DPolygon::polygon_contour_iterator p = poly.begin_hull (); p != poly.end_hull (); ++p) {
    *this += *p;
  }

  for (unsigned int h = 0; h < poly.holes (); ++h) {
    for (db::DPolygon::polygon_contour_iterator p = poly.begin_hole (h); p != poly.end_hole (h); ++p) {
      *this += *p;
    }
  }

  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DSimplePolygon &poly)
{
  for (db::DSimplePolygon::polygon_contour_iterator p = poly.begin_hull (); p != poly.end_hull (); ++p) {
    *this += *p;
  }

  return *this;
}

DatabaseUnitCollector &
DatabaseUnitCollector::operator+= (const db::DText &text)
{
  *this += text.trans ().disp ().x ();
  *this += text.trans ().disp ().y ();
  return *this;
}

double
DatabaseUnitCollector::dbu () const
{
  return std::max (m_dbu, db::coord_traits<double>::prec ());
}

}
