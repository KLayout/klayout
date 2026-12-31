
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


#include "layMacroModelInspectorViewProvider.h"
#include "tlClassRegistry.h"
#include "tlVariant.h"
#include "tlUnitTest.h"
#include "gsiDecl.h"
#include "dbBox.h"
#include "dbPoint.h"
#include "dbPolygon.h"
#include "dbPath.h"
#include "dbEdge.h"
#include "dbEdgePair.h"
#include "dbText.h"
#include "dbLayout.h"
#include "dbRegion.h"
#include "dbEdges.h"
#include "dbEdgePairs.h"
#include "dbTexts.h"
#include "dbShapes.h"

namespace
{

static std::string s_shown;

/**
 *  @brief A dummy provider for testing: accepts db::Box and records what it is asked to show
 *
 *  NOTE: this provider is registered before the real ones, so it is found first for db::Box.
 */
class TestInspectorViewProvider
  : public lay::MacroModelInspectorViewProvider
{
public:
  virtual bool accepts (const gsi::ClassBase *cls) const
  {
    return cls == gsi::cls_decl<db::Box> ();
  }

  virtual void show (void *value, const gsi::ClassBase *cls, QWidget * /*parent*/) const
  {
    s_shown = cls->name () + ":" + static_cast<const db::Box *> (value)->to_string ();
  }
};

static tl::RegisteredClass<lay::MacroModelInspectorViewProvider> test_provider (new TestInspectorViewProvider (), 0, "TestInspectorViewProvider");

}

TEST(1_Find)
{
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (0) == 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Box> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Point> ()) == 0, true);
}

TEST(2_ShowFromVariant)
{
  s_shown.clear ();

  //  same logic as in MacroVariableView
  tl::Variant v (db::Box (0, 0, 100, 200));
  EXPECT_EQ (v.is_user (), true);

  const gsi::ClassBase *cls = v.gsi_cls ();
  const lay::MacroModelInspectorViewProvider *provider = lay::MacroModelInspectorViewProvider::find (cls);
  EXPECT_EQ (provider != 0, true);

  if (provider) {
    provider->show (v.to_user (), cls, 0);
  }
  EXPECT_EQ (s_shown, "Box:(0,0;100,200)");

  //  non-user type or class without provider
  EXPECT_EQ (tl::Variant (42).gsi_cls () == 0, true);
  tl::Variant p (db::Point (100, 200));
  EXPECT_EQ (p.is_user (), true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (p.gsi_cls ()) == 0, true);
}

TEST(3_ShapeProviders)
{
  //  the shape inspector views are registered for integer and floating-point types
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DBox> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Polygon> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DPolygon> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::SimplePolygon> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DSimplePolygon> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Path> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DPath> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Edge> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DEdge> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::EdgePair> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DEdgePair> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Text> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DText> ()) != 0, true);

  //  each provider accepts its pair of types only
  const lay::MacroModelInspectorViewProvider *pp = lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Polygon> ());
  EXPECT_EQ (pp == lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::DPolygon> ()), true);
  EXPECT_EQ (pp == lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Path> ()), false);
}

TEST(4_LayoutProvider)
{
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Layout> ()) != 0, true);
}

TEST(5_ContainerProviders)
{
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Region> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Edges> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::EdgePairs> ()) != 0, true);
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Texts> ()) != 0, true);
}

TEST(6_ShapesProvider)
{
  EXPECT_EQ (lay::MacroModelInspectorViewProvider::find (gsi::cls_decl<db::Shapes> ()) != 0, true);
}
