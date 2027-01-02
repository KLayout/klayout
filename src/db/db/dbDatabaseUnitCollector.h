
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


#ifndef HDR_dbDatabaseUnitCollector
#define HDR_dbDatabaseUnitCollector

#include "dbCommon.h"
#include "dbPoint.h"
#include "dbBox.h"
#include "dbEdge.h"
#include "dbEdgePair.h"
#include "dbPath.h"
#include "dbPolygon.h"
#include "dbText.h"

namespace db
{

/**
 *  @brief A utility class to guess a good DBU value
 *
 *  The procedure is: instantiate the DatabaseUnitCollector
 *  object, feed it coordinates, points or shapes and read a
 *  suitable DBU using the "dbu" method.
 *
 *  The DBU is the greatest common divisor of all coordinates,
 *  but not larger than 1 and not smaller than the coordinate
 *  precision.
 */
class DB_PUBLIC DatabaseUnitCollector
{
public:
  /**
   *  @brief Constructor
   */
  DatabaseUnitCollector ();

  /**
   *  @brief Adds a single coordinate value
   */
  DatabaseUnitCollector &operator+= (double coord);

  /**
   *  @brief Adds the coordinates of a point
   */
  DatabaseUnitCollector &operator+= (const db::DPoint &pt);

  /**
   *  @brief Adds the corners of a box
   *
   *  Empty boxes are ignored.
   */
  DatabaseUnitCollector &operator+= (const db::DBox &box);

  /**
   *  @brief Adds the end points of an edge
   */
  DatabaseUnitCollector &operator+= (const db::DEdge &edge);

  /**
   *  @brief Adds the end points of both edges of an edge pair
   */
  DatabaseUnitCollector &operator+= (const db::DEdgePair &edge_pair);

  /**
   *  @brief Adds the points of a path
   *
   *  The half width and the extensions count as coordinates too.
   */
  DatabaseUnitCollector &operator+= (const db::DPath &path);

  /**
   *  @brief Adds the hull and hole points of a polygon
   */
  DatabaseUnitCollector &operator+= (const db::DPolygon &poly);

  /**
   *  @brief Adds the hull points of a simple polygon
   */
  DatabaseUnitCollector &operator+= (const db::DSimplePolygon &poly);

  /**
   *  @brief Adds the position of a text
   *
   *  The position is the displacement of the text's transformation.
   */
  DatabaseUnitCollector &operator+= (const db::DText &text);

  /**
   *  @brief Gets the DBU value
   */
  double dbu () const;

private:
  double m_dbu;
};

}

#endif

