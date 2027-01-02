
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


#include "layMacroModelLayoutBasedInspectorView.h"
#include "dbLayout.h"
#include "dbShapes.h"
#include "gsiDecl.h"
#include "tlClassRegistry.h"

namespace lay
{

/**
 *  @brief An inspector view for db::Shapes objects
 *
 *  The shapes are copied into a single layer of a layout with a DBU of 1.
 */
class MacroModelShapesInspectorView
  : public MacroModelLayoutBasedInspectorView
{
public:
  MacroModelShapesInspectorView ()
    : MacroModelLayoutBasedInspectorView ()
  {
    //  .. nothing yet ..
  }

  virtual bool accepts (const gsi::ClassBase *cls) const
  {
    return cls == gsi::cls_decl<db::Shapes> ();
  }

  virtual void show (void *value, const gsi::ClassBase * /*cls*/, QWidget *parent) const
  {
    const db::Shapes *shapes = static_cast<const db::Shapes *> (value);

    db::Layout layout;
    layout.dbu (1.0);

    db::cell_index_type ci = layout.add_cell ("TOP");
    unsigned int li = layout.insert_layer (db::LayerProperties (1, 0));

    layout.cell (ci).shapes (li) = *shapes;

    show_layout (layout, parent, true);
  }
};

static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> shapes_inspector_view (new MacroModelShapesInspectorView (), 1000, "MacroModelShapesInspectorView");

}
