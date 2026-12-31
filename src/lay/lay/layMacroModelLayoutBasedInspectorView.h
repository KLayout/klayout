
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


#ifndef HDR_layMacroModelLayoutBasedInspectorView
#define HDR_layMacroModelLayoutBasedInspectorView

#include "layCommon.h"
#include "layMacroModelInspectorViewProvider.h"
#include "dbPoint.h"
#include "tlMath.h"

namespace db
{
  class Layout;
}

namespace lay
{

/**
 *  @brief A utiliy class to guess a good DBU value
 *
 *  The procedure is: instantiate the DatabaseUnitCollector
 *  object, feed it points and read a suitable DBU using the
 *  "dbu" method.
 */
class LAY_PUBLIC DatabaseUnitCollector
{
public:
  DatabaseUnitCollector ()
    : m_dbu (1.0)
  {
    //  .. nothing yet ..
  }

  DatabaseUnitCollector &operator+= (double coord)
  {
    if (fabs (coord) > db::epsilon) {
      m_dbu = tl::gcd (m_dbu, fabs (coord));
    }
    return *this;
  }

  DatabaseUnitCollector &operator+= (const db::DPoint &pt)
  {
    *this += pt.x ();
    *this += pt.y ();
    return *this;
  }

  double dbu () const
  {
    return std::max (m_dbu, db::coord_traits<double>::prec ());
  }

private:
  double m_dbu;
};

/**
 *  @brief A base class for inspector views based on a layout view
 *
 *  Derived classes implement "accepts" and "show". "show" is supposed to
 *  convert the object into a layout and call "show_layout".
 */
class LAY_PUBLIC MacroModelLayoutBasedInspectorView
  : public MacroModelInspectorViewProvider
{
public:
  /**
   *  @brief Constructor
   */
  MacroModelLayoutBasedInspectorView ();

  /**
   *  @brief Destructor
   */
  virtual ~MacroModelLayoutBasedInspectorView ();

protected:
  /**
   *  @brief Shows the given layout in a modal dialog with a layout view
   *
   *  The dialog shows a copy of the layout. This method returns when the
   *  user closes the dialog.
   *
   *  @param layout The layout to show
   *  @param parent The parent widget for the dialog
   */
  void show_layout (const db::Layout &layout, QWidget *parent) const;
};

}

#endif

