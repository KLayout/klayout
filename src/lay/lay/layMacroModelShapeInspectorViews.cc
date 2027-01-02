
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
#include "dbDatabaseUnitCollector.h"
#include "dbLayout.h"
#include "dbBox.h"
#include "dbPolygon.h"
#include "dbPath.h"
#include "dbEdge.h"
#include "dbEdgePair.h"
#include "dbText.h"
#include "dbTrans.h"
#include "gsiDecl.h"
#include "tlClassRegistry.h"

namespace lay
{

/**
 *  @brief An inspector view for single shapes
 *
 *  Sh is the integer type of the shape (e.g. db::Box) and DSh the
 *  floating-point type (e.g. db::DBox). Objects of both types are
 *  accepted. Floating-point shapes are converted to integer shapes
 *  using a DBU derived from their coordinates. Integer shapes use
 *  a DBU of 1.
 */
template <class Sh, class DSh>
class MacroModelShapeInspectorView
  : public MacroModelLayoutBasedInspectorView
{
public:
  MacroModelShapeInspectorView ()
    : MacroModelLayoutBasedInspectorView ()
  {
    //  .. nothing yet ..
  }

  virtual bool accepts (const gsi::ClassBase *cls) const
  {
    return cls == gsi::cls_decl<Sh> () || cls == gsi::cls_decl<DSh> ();
  }

  virtual void show (void *value, const gsi::ClassBase *cls, QWidget *parent) const
  {
    db::DatabaseUnitCollector dbu_collector;

    Sh shape;
    bool unit_is_dbu;
    if (cls == gsi::cls_decl<DSh> ()) {
      const DSh *dshape = static_cast<const DSh *> (value);
      dbu_collector += *dshape;
      shape = dshape->transformed (db::CplxTrans (dbu_collector.dbu ()).inverted ());
      unit_is_dbu = false;
    } else {
      shape = *static_cast<const Sh *> (value);
      unit_is_dbu = true;
    }

    db::Layout layout;
    layout.dbu (dbu_collector.dbu ());

    db::cell_index_type ci = layout.add_cell ("TOP");
    unsigned int li = layout.insert_layer (db::LayerProperties (1, 0));

    layout.cell (ci).shapes (li).insert (shape);

    show_layout (layout, parent, unit_is_dbu);
  }
};

static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> box_inspector_view (new MacroModelShapeInspectorView<db::Box, db::DBox> (), 1000, "MacroModelBoxInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> polygon_inspector_view (new MacroModelShapeInspectorView<db::Polygon, db::DPolygon> (), 1000, "MacroModelPolygonInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> simple_polygon_inspector_view (new MacroModelShapeInspectorView<db::SimplePolygon, db::DSimplePolygon> (), 1000, "MacroModelSimplePolygonInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> path_inspector_view (new MacroModelShapeInspectorView<db::Path, db::DPath> (), 1000, "MacroModelPathInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> edge_inspector_view (new MacroModelShapeInspectorView<db::Edge, db::DEdge> (), 1000, "MacroModelEdgeInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> edge_pair_inspector_view (new MacroModelShapeInspectorView<db::EdgePair, db::DEdgePair> (), 1000, "MacroModelEdgePairInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> text_inspector_view (new MacroModelShapeInspectorView<db::Text, db::DText> (), 1000, "MacroModelTextInspectorView");

}
