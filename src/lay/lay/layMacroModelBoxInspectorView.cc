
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
#include "dbBox.h"
#include "dbTrans.h"
#include "gsiDecl.h"
#include "tlClassRegistry.h"

namespace lay
{

/**
 *  @brief An inspector view for db::Box and db::DBox objects
 */
class MacroModelBoxInspectorView
  : public MacroModelLayoutBasedInspectorView
{
public:
  virtual bool accepts (const gsi::ClassBase *cls) const
  {
    return cls == gsi::cls_decl<db::Box> () || cls == gsi::cls_decl<db::DBox> ();
  }

  virtual void show (void *value, const gsi::ClassBase *cls, QWidget *parent) const
  {
    DatabaseUnitCollector dbu_collector;

    db::Box box;
    if (cls == gsi::cls_decl<db::DBox> ()) {
      const db::DBox *dbox = static_cast<const db::DBox *> (value);
      dbu_collector += dbox->p1 ();
      dbu_collector += dbox->p2 ();
      box = static_cast<const db::DBox *> (value)->transformed (db::CplxTrans (dbu_collector.dbu ()).inverted ());
    } else {
      box = *static_cast<const db::Box *> (value);
    }

    db::Layout layout;
    layout.dbu (dbu_collector.dbu ());

    db::cell_index_type ci = layout.add_cell ("TOP");
    unsigned int li = layout.insert_layer (db::LayerProperties (1, 0));

    layout.cell (ci).shapes (li).insert (box);

    show_layout (layout, parent);
  }
};

static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> box_inspector_view (new MacroModelBoxInspectorView (), 1000, "MacroModelBoxInspectorView");

}
