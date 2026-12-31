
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
#include "layLayoutView.h"
#include "layLayoutHandle.h"
#include "layDispatcher.h"
#include "layLayerControlPanel.h"
#include "layAbstractMenu.h"
#include "layStatusWidgets.h"
#include "laybasicConfig.h"
#include "tlSleep.h"
#include "dbLayout.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QSplitter>
#include <QVBoxLayout>
#include <QToolBar>
#include <QCoreApplication>

namespace lay
{

MacroModelLayoutBasedInspectorView::MacroModelLayoutBasedInspectorView ()
  : MacroModelInspectorViewProvider ()
{
  //  .. nothing yet ..
}

MacroModelLayoutBasedInspectorView::~MacroModelLayoutBasedInspectorView ()
{
  //  .. nothing yet ..
}

static void add_actions_to_widget (const lay::AbstractMenuItem &item, QWidget *widget)
{
  if (item.action ()->qaction ()) {
    widget->addAction (item.action ()->qaction ());
  }
  for (auto c = item.children.begin (); c != item.children.end (); ++c) {
    add_actions_to_widget (*c, widget);
  }
}

void
MacroModelLayoutBasedInspectorView::show_layout (const db::Layout &layout, QWidget *parent, bool unit_is_dbu) const
{
  db::Manager manager;

  QDialog dialog (parent);
  dialog.setWindowTitle (QObject::tr ("Inspector View"));
  dialog.setModal (true);

  QVBoxLayout *dialog_layout = new QVBoxLayout (&dialog);
  dialog_layout->setContentsMargins (QMargins (6, 0, 6, 6));

  QToolBar *tbar = new QToolBar (&dialog);
  dialog_layout->addWidget (tbar);
  tbar->setToolButtonStyle (Qt::ToolButtonTextUnderIcon);

  QSplitter *splitter = new QSplitter (Qt::Horizontal, &dialog);
  dialog_layout->addWidget (splitter, 1);

  unsigned int options = lay::LayoutView::LV_PrivateConfiguration | lay::LayoutView::LV_NoPlugins | lay::LayoutView::LV_NoLibrariesView | lay::LayoutView::LV_NoEditorOptionsPanel | lay::LayoutView::LV_NoBookmarksView;
  lay::LayoutViewWidget *view_widget = new lay::LayoutViewWidget (&manager, false, lay::Dispatcher::instance (), 0, options);
  lay::LayoutView *view = view_widget->view ();

  //  enable text rendering in views based on some heuristics
  if (layout.cells () == 1) {
    //  specifically for single-text views
    view->text_lazy_rendering (false);
  }
  view->text_visible (true);

  if (unit_is_dbu) {
    view->config_set (lay::cfg_grid_unit_is_dbu, tl::to_string (true));
  }

  lay::AbstractMenu *menu = view->menu ();
  if (menu) {
    add_actions_to_widget (menu->root (), &dialog);
    menu->build ((QMenuBar *) 0, tbar);
  }

  //  the side panels are separate widgets - put them left and right of the canvas
  if (view_widget->hierarchy_control_frame ()) {
    splitter->addWidget (view_widget->hierarchy_control_frame ());
  }
  splitter->addWidget (view_widget);

  QSplitter *layer_splitter = new QSplitter (Qt::Vertical, &dialog);
  splitter->addWidget (layer_splitter);

  if (view_widget->layer_control_frame ()) {
    layer_splitter->addWidget (view_widget->layer_control_frame ());
  }
  if (view_widget->layer_toolbox_frame ()) {
    layer_splitter->addWidget (view_widget->layer_toolbox_frame ());
  }

  layer_splitter->setStretchFactor (0, 1);

  splitter->setStretchFactor (splitter->indexOf (view_widget), 1);

  QHBoxLayout *status_bar_layout = new QHBoxLayout ();
  dialog_layout->addLayout (status_bar_layout);

  lay::MessageStatusWidget *msg_status = new lay::MessageStatusWidget (&dialog);
  status_bar_layout->addWidget (msg_status);
  status_bar_layout->setStretchFactor (msg_status, 1);
  QObject::connect (view_widget, SIGNAL (show_message (const std::string &, int, int)), msg_status, SLOT (message (const std::string &, int, int)));

  lay::CoordinateStatusWidget *coord_status = new lay::CoordinateStatusWidget (&dialog);
  status_bar_layout->addWidget (coord_status);
  QObject::connect (view_widget, SIGNAL (current_pos_changed (double, double, bool)), coord_status, SLOT (current_pos (double, double, bool)));
  QObject::connect (view_widget, SIGNAL (clear_current_pos ()), coord_status, SLOT (clear_current_pos ()));

  status_bar_layout->addSpacing (10);

  QDialogButtonBox *button_box = new QDialogButtonBox (QDialogButtonBox::Close, Qt::Horizontal, &dialog);
  status_bar_layout->addWidget (button_box);
  QObject::connect (button_box, SIGNAL (rejected ()), &dialog, SLOT (reject ()));

  lay::LayoutHandle *lh = lay::LayoutHandle::find_layout (&layout);
  if (lh) {
    view->add_layout (lh, true);
  } else {
    //  NOTE: ugly const case, but we don't plan to modify the layout nor will we delete it
    //  as the ownership is not transferred to the LayoutHandle.
    view->add_layout (new lay::LayoutHandle (const_cast<db::Layout *> (&layout), std::string (), false), true);
  }

  view->max_hier ();
  view->zoom_fit ();
  view->mode (-1); // forces an update after
  view->select_mode (lay::LayoutViewBase::default_mode ());

  dialog.resize (800, 600);

  dialog.show ();

  while (dialog.isVisible ()) {
    view->tick ();
    QCoreApplication::processEvents (QEventLoop::AllEvents);
    tl::msleep (10);
  }
}

}
