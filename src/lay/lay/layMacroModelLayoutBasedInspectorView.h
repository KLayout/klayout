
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

namespace db
{
  class Layout;
}

namespace lay
{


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
   *  @param unit_is_dbu If true, the view shows "DBU" as unit instead of micrometers (used for DBU = 1)
   */
  void show_layout (const db::Layout &layout, QWidget *parent, bool unit_is_dbu) const;
};

}

#endif

