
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
#include "dbRegion.h"
#include "dbEdges.h"
#include "dbEdgePairs.h"
#include "dbTexts.h"
#include "dbRecursiveShapeIterator.h"
#include "gsiDecl.h"
#include "tlClassRegistry.h"

namespace lay
{

/**
 *  @brief An inspector view for shape containers
 *
 *  C is the container type (e.g. db::Region). The container is placed
 *  into a single layer of a layout using "insert_into". The DBU is taken
 *  from the container's original layout if there is one. Otherwise
 *  a DBU of 1 is used.
 */
template <class C>
class MacroModelContainerInspectorView
  : public MacroModelLayoutBasedInspectorView
{
public:
  MacroModelContainerInspectorView ()
    : MacroModelLayoutBasedInspectorView ()
  {
    //  .. nothing yet ..
  }

  virtual bool accepts (const gsi::ClassBase *cls) const
  {
    return cls == gsi::cls_decl<C> ();
  }

  virtual void show (void *value, const gsi::ClassBase * /*cls*/, QWidget *parent) const
  {
    const C *container = static_cast<const C *> (value);

    //  take the DBU from the original layout if there is one
    double dbu = 1.0;
    bool unit_is_dbu = true;
    std::pair<db::RecursiveShapeIterator, db::ICplxTrans> iter = container->begin_iter ();
    if (iter.first.layout ()) {
      dbu = iter.first.layout ()->dbu ();
      unit_is_dbu = false;
    }

    db::Layout layout;
    layout.dbu (dbu);

    db::cell_index_type ci = layout.add_cell ("TOP");
    unsigned int li = layout.insert_layer (db::LayerProperties (1, 0));

    container->insert_into (&layout, ci, li);

    show_layout (layout, parent, unit_is_dbu);
  }
};

static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> region_inspector_view (new MacroModelContainerInspectorView<db::Region> (), 1000, "MacroModelRegionInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> edges_inspector_view (new MacroModelContainerInspectorView<db::Edges> (), 1000, "MacroModelEdgesInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> edge_pairs_inspector_view (new MacroModelContainerInspectorView<db::EdgePairs> (), 1000, "MacroModelEdgePairsInspectorView");
static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> texts_inspector_view (new MacroModelContainerInspectorView<db::Texts> (), 1000, "MacroModelTextsInspectorView");

}
