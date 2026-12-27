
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
#include "dbLayout.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QSplitter>
#include <QVBoxLayout>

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

void
MacroModelLayoutBasedInspectorView::show_layout (const db::Layout &layout, QWidget *parent) const
{
  QDialog dialog (parent);
  dialog.setWindowTitle (QObject::tr ("Inspector View"));

  QVBoxLayout *dialog_layout = new QVBoxLayout (&dialog);

  QSplitter *splitter = new QSplitter (Qt::Horizontal, &dialog);
  dialog_layout->addWidget (splitter, 1);

  //  NOTE: without a plugin parent, the view acts as its own dispatcher. This way, the context
  //  menus belong to the view widget and not to the main window. Otherwise they are not
  //  positioned correctly on Wayland, where popups are placed relative to their parent's window.
  unsigned int options = lay::LayoutView::LV_ForModalView | lay::LayoutView::LV_NoLibrariesView | lay::LayoutView::LV_NoEditorOptionsPanel | lay::LayoutView::LV_NoBookmarksView;
  lay::LayoutViewWidget *view_widget = new lay::LayoutViewWidget (0, false, 0, 0, options);
  lay::LayoutView *view = view_widget->view ();

  //  inherit the user's configuration from the main dispatcher
  lay::Dispatcher *main_dispatcher = lay::Dispatcher::instance ();
  if (main_dispatcher && main_dispatcher != view) {

    std::vector<std::string> names;
    main_dispatcher->get_config_names (names);

    std::string value;
    for (std::vector<std::string>::const_iterator n = names.begin (); n != names.end (); ++n) {
      if (main_dispatcher->config_get (*n, value)) {
        view->config_set (*n, value);
      }
    }

    view->config_end ();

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

  QDialogButtonBox *button_box = new QDialogButtonBox (QDialogButtonBox::Close, Qt::Horizontal, &dialog);
  dialog_layout->addWidget (button_box);
  QObject::connect (button_box, SIGNAL (rejected ()), &dialog, SLOT (reject ()));

  //  NOTE: the layout view takes ownership of the layout, hence we need a copy.
  view->add_layout (new lay::LayoutHandle (new db::Layout (layout), std::string ()), true);
  view->max_hier ();
  view->zoom_fit ();

  dialog.resize (800, 600);
  dialog.exec ();
}

}
