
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


#include "edtEdgePairService.h"

#include "layLayoutViewBase.h"

#if defined(HAVE_QT)
#  include "edtPropertiesPages.h"
#endif

namespace edt
{

// -----------------------------------------------------------------------------
//  EdgePairService implementation

EdgePairService::EdgePairService (db::Manager *manager, lay::LayoutViewBase *view)
  : ShapeEditService (manager, view, db::ShapeIterator::EdgePairs)
{
  //  .. nothing yet ..
}

#if defined(HAVE_QT)
std::vector<lay::PropertiesPage *>
EdgePairService::properties_pages (db::Manager *manager, QWidget *parent)
{
  std::vector<lay::PropertiesPage *> pages;
  pages.push_back (new edt::EdgePairPropertiesPage (this, manager, parent));
  return pages;
}
#endif

void
EdgePairService::do_begin_edit (const db::DPoint &)
{
  //  Editing not supported yet
}

void
EdgePairService::do_mouse_move_inactive (const db::DPoint &)
{
  //  Editing not supported yet
}

void
EdgePairService::do_mouse_move (const db::DPoint &)
{
  //  Editing not supported yet
}

bool
EdgePairService::do_mouse_click (const db::DPoint &p)
{
  do_mouse_move (p);
  return true;
}

void
EdgePairService::do_finish_edit (bool /*accept*/)
{
  //  Editing not supported yet
}

void
EdgePairService::do_cancel_edit ()
{
  //  Editing not supported yet
}

bool
EdgePairService::selection_applies (const lay::ObjectInstPath &sel) const
{
  return !sel.is_cell_inst () && sel.shape ().is_edge_pair ();
}

} // namespace edt
