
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


#include "layPlugin.h"
#include "layConverters.h"
#include "layDispatcher.h"
#include "layAbstractMenu.h"
#include "layLayoutViewBase.h"
#include "tlColor.h"
#include "tlLog.h"
#if defined(HAVE_QT)
#  include "layConfigurationDialog.h"
#endif
#include "antConfig.h"
#if defined(HAVE_QT)
#  include "antConfigPage.h"
#endif
#include "antPlugin.h"

#if defined(HAVE_QT)
#  include <QApplication>
#endif

namespace ant
{

static const std::string s_templates_info_key ("ant:templates");
static const std::string s_current_template_info_key ("ant:current-template");
static const std::string s_actions_info_key ("ant:actions");
static const std::string s_current_template_updated_info_key ("ant:current-template-updated");
static const std::string s_templates_updated_info_key ("ant:templates-updated");

static PluginDeclaration *sp_instance = 0;

static std::vector<ant::Template> make_standard_templates ()
{
  std::vector<ant::Template> templates;

  templates.push_back (ant::Template (tl::to_string (tr ("Ruler")), "$X", "$Y", "$D", ant::Object::STY_ruler, ant::Object::OL_diag, true, lay::AC_Global, "_ruler"));

  templates.push_back (ant::Template (tl::to_string (tr ("Multi-ruler")), "$X", "$Y", "$D", ant::Object::STY_ruler, ant::Object::OL_diag, true, lay::AC_Global, "_multi_ruler"));
  templates.back ().set_mode (ant::Template::RulerMultiSegment);

  templates.push_back (ant::Template (tl::to_string (tr ("Cross")), "", "", "$U,$V", ant::Object::STY_cross_both, ant::Object::OL_diag, true, lay::AC_Global, "_cross"));
  templates.back ().set_mode (ant::Template::RulerSingleClick);

  templates.push_back (ant::Template (tl::to_string (tr ("Measure")), "$X", "$Y", "$D", ant::Object::STY_ruler, ant::Object::OL_diag, true, lay::AC_Global, "_measure"));
  templates.back ().set_mode (ant::Template::RulerAutoMetric);

  templates.push_back (ant::Template (tl::to_string (tr ("Measure edge")), "$X", "$Y", "$D", ant::Object::STY_ruler, ant::Object::OL_diag, true, lay::AC_Global, "_measure_edge"));
  templates.back ().set_mode (ant::Template::RulerAutoMetricEdge);

  templates.push_back (ant::Template (tl::to_string (tr ("Angle")), "", "", "$(sprintf('%.5g',G))°", ant::Object::STY_line, ant::Object::OL_angle, true, lay::AC_Any, "_angle"));
  templates.back ().set_mode (ant::Template::RulerThreeClicks);

  templates.push_back (ant::Template (tl::to_string (tr ("Radius")), "", "", "R=$D", ant::Object::STY_arrow_end, ant::Object::OL_radius, true, lay::AC_Any, "_radius"));
  templates.back ().set_mode (ant::Template::RulerThreeClicks);
  templates.back ().set_main_position (ant::Object::POS_center);

  templates.push_back (ant::Template (tl::to_string (tr ("Ellipse")), "W=$(abs(X))", "H=$(abs(Y))", "", ant::Object::STY_line, ant::Object::OL_ellipse, true, lay::AC_Any, std::string ()));

  templates.push_back (ant::Template (tl::to_string (tr ("Box")), "W=$(abs(X))", "H=$(abs(Y))", "", ant::Object::STY_line, ant::Object::OL_box, true, lay::AC_Any, std::string ()));

  return templates;
}

static tl::Variant templates_to_var (const std::vector<ant::Template> &templates)
{
  tl::Variant list = tl::Variant::empty_list ();
  for (auto t = templates.begin (); t != templates.end (); ++t) {
    list.push (*t);
  }
  return list;
}

static std::vector<ant::Template> templates_from_var (const tl::Variant &var)
{
  std::vector<ant::Template> res;

  if (var.is_list ()) {
    for (auto v = var.begin (); v != var.end (); ++v) {
      if (v->is_user () && dynamic_cast<const tl::VariantUserClass<ant::Template> *> (v->user_cls ())) {
        res.push_back (v->to_user<ant::Template> ());
      }
    }
  }

  return res;
}

static tl::Variant actions_to_var (const std::vector<lay::ConfigureAction *> &actions)
{
  tl::Variant list = tl::Variant::empty_list ();
  for (auto t = actions.begin (); t != actions.end (); ++t) {
    list.push (*t);
  }
  return list;
}

static std::vector<lay::ConfigureAction *> actions_from_var (const tl::Variant &var)
{
  std::vector<lay::ConfigureAction *> res;

  if (var.is_list ()) {
    for (auto v = var.begin (); v != var.end (); ++v) {
      if (v->is_user () && dynamic_cast<const tl::VariantUserClass<lay::ConfigureAction> *> (v->user_cls ())) {
        tl_assert (v->user_is_ref ());
        res.push_back (const_cast<lay::ConfigureAction *> (& v->to_user<lay::ConfigureAction> ()));
      }
    }
  }

  return res;
}

PluginDeclaration::PluginDeclaration ()
{
  if (lay::Dispatcher::instance ()) {
    lay::Dispatcher::instance ()->set_info (s_current_template_updated_info_key, true);
    lay::Dispatcher::instance ()->set_info (s_templates_updated_info_key, true);
    lay::Dispatcher::instance ()->set_info (s_current_template_info_key, 0);
  }
}

PluginDeclaration::~PluginDeclaration ()
{
  sp_instance = 0;
}

PluginDeclaration *
PluginDeclaration::instance ()
{
  return sp_instance;
}

void 
PluginDeclaration::get_options (std::vector < std::pair<std::string, std::string> > &options) const
{
  options.push_back (std::pair<std::string, std::string> (cfg_max_number_of_rulers, "-1"));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_snap_range, "8"));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_color, lay::ColorConverter ().to_string (tl::Color ())));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_halo, "true"));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_snap_mode, lay::ACConverter ().to_string (lay::AC_Any)));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_obj_snap, tl::to_string (true)));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_grid_snap, tl::to_string (false)));
  options.push_back (std::pair<std::string, std::string> (cfg_ruler_templates, std::string ()));
  options.push_back (std::pair<std::string, std::string> (cfg_current_ruler_template, "0"));
  //  grid-micron is not configured here since some other entity is supposed to do this.
}

#if defined(HAVE_QT)
std::vector<std::pair <std::string, lay::ConfigPage *> > 
PluginDeclaration::config_pages (QWidget *parent) const 
{
  std::vector<std::pair <std::string, lay::ConfigPage *> > pages;
  pages.push_back (std::make_pair (tl::to_string (tr ("Rulers And Annotations|Snapping")), new ant::ConfigPage (parent)));
  pages.push_back (std::make_pair (tl::to_string (tr ("Rulers And Annotations|Appearance")), new ant::ConfigPage2 (parent)));
  pages.push_back (std::make_pair (tl::to_string (tr ("Rulers And Annotations|Angle")), new ant::ConfigPage3 (parent)));
  pages.push_back (std::make_pair (tl::to_string (tr ("Rulers And Annotations|Templates")), new ant::ConfigPage4 (parent)));
  return pages;
}
#endif

void 
PluginDeclaration::get_menu_entries (std::vector<lay::MenuEntry> &menu_entries) const
{
  lay::PluginDeclaration::get_menu_entries (menu_entries);
  menu_entries.push_back (lay::separator ("rulers_group", "edit_menu.end"));
  menu_entries.push_back (lay::menu_item ("ant::clear_all_rulers", "clear_all_rulers:edit", "edit_menu.end", tl::to_string (tr ("Clear All Rulers And Annotations(Ctrl+K)"))));
  menu_entries.push_back (lay::menu_item ("ant::configure", "configure_rulers", "edit_menu.end", tl::to_string (tr ("Ruler And Annotation Setup"))));
}

lay::Plugin *
PluginDeclaration::create_plugin (db::Manager *manager, lay::Dispatcher *, lay::LayoutViewBase *view) const
{
  return new ant::Service (manager, view);
}

std::vector<std::string>
PluginDeclaration::additional_editor_options_pages (lay::LayoutViewBase * /*view*/) const
{
  std::vector<std::string> names;
  names.push_back ("ant::RulerOptions");
  return names;
}

bool 
PluginDeclaration::menu_activated (const std::string &symbol) const
{
  if (symbol == "ant::configure") {

#if defined(HAVE_QT)
    lay::ConfigurationDialog config_dialog (QApplication::activeWindow (), lay::Dispatcher::instance (), "ant::Plugin");
    config_dialog.exec ();
#endif

    return true;

  } else {
    return lay::PluginDeclaration::menu_activated (symbol);
  }
}

bool 
PluginDeclaration::implements_editable (std::string &title) const
{
  title = tl::to_string (tr ("Rulers And Annotations"));
  return true;
}

bool 
PluginDeclaration::implements_mouse_mode (std::string &title) const
{
  title = "ruler:ruler_mode_group:ruler_templates_group\t" + tl::to_string (tr ("Ruler{Add rulers and annotations}")) + "<:ruler_24px.png>";
  return true;
}

bool 
PluginDeclaration::configure (const std::string &name, const std::string &value)
{
  if (name == cfg_ruler_templates) {

    lay::Dispatcher *mp = lay::Dispatcher::instance (); // @@@ pass configure?
    if (mp) {
      mp->set_info (s_templates_info_key, templates_to_var (ant::Template::from_string (value)));
      mp->set_info (s_templates_updated_info_key, true);
    }

  } else if (name == cfg_current_ruler_template) {
    
    lay::Dispatcher *mp = lay::Dispatcher::instance (); // @@@ pass configure?
    if (mp) {

      int n = 0;
      tl::from_string (value, n);

      if (n != mp->info (s_current_template_info_key).to_int ()) {
        mp->set_info (s_current_template_info_key, n);
        mp->set_info (s_current_template_updated_info_key, true);
      }

    }

  }
  return false;
}

void 
PluginDeclaration::config_finalize ()
{
  lay::Dispatcher *mp = lay::Dispatcher::instance (); // @@@ pass from config_finalize
  if (!mp) {
    return;
  }

  if (mp->info (s_templates_updated_info_key).to_bool ()) {

    update_menu (mp);

  } else if (mp->info (s_current_template_updated_info_key).to_bool ()) {

    update_current_template (mp);

  }
}

void 
PluginDeclaration::initialized (lay::Dispatcher *root)
{
  auto templates = templates_from_var (root->info (s_templates_info_key));

  //  Check if we already have templates (initial setup)
  //  NOTE: this is not done by using a default value for the configuration item but dynamically.
  //  This provides a migration path from earlier versions (not having templates) to recent ones.
  std::map<std::string, const ant::Template *> cat_names;
  for (auto i = templates.begin (); i != templates.end (); ++i) {
    if (i->category ().find ("_") == 0) {
      cat_names.insert (std::make_pair (i->category (), i.operator-> ()));
    }
  }

  bool any_missing = false;
  auto std_templates = make_standard_templates ();
  for (auto t = std_templates.begin (); ! any_missing && t != std_templates.end (); ++t) {
    if (! t->category ().empty () &&
        (cat_names.find (t->category ()) == cat_names.end () || cat_names.find (t->category ())->second->version () != ant::Template::current_version ())) {
      any_missing = true;
    }
  }

  if (cat_names.empty ()) {

    //  full initial configuration
    if (tl::verbosity () >= 20) {
      tl::info << "Resetting annotation templates";
    }
    root->config_set (cfg_ruler_templates, ant::TemplatesConverter ().to_string (make_standard_templates ()));
    root->config_end ();

  } else if (any_missing) {

    //  some standard templates are missing - add them now (migration path for later versions)
    decltype (templates) new_templates;
    for (auto t = std_templates.begin (); t != std_templates.end (); ++t) {
      if (! t->category ().empty ()) {
        auto tt = cat_names.find (t->category ());
        if (tt != cat_names.end () && tt->second->version () == ant::Template::current_version ()) {
          new_templates.push_back (*tt->second);
        } else {
          if (tl::verbosity () >= 20) {
            tl::info << "Resetting annotation template: " << t->title ();
          }
          new_templates.push_back (*t);
        }
      }
    }
    for (auto i = templates.begin (); i != templates.end (); ++i) {
      if (i->category ().empty ()) {
        new_templates.push_back (*i);
      }
    }

    //  upgrade
    for (auto i = new_templates.begin (); i != new_templates.end (); ++i) {
      i->version (ant::Template::current_version ());
    }

    root->config_set (cfg_ruler_templates, ant::TemplatesConverter ().to_string (new_templates));
    root->config_end ();

  }
}

void 
PluginDeclaration::uninitialize (lay::Dispatcher *dispatcher)
{
  dispatcher->remove_info (s_actions_info_key);
}

void 
PluginDeclaration::update_current_template (lay::Dispatcher *dispatcher)
{
  if (! dispatcher || ! dispatcher->has_ui ()) {
    return;
  }

  auto templates = templates_from_var (dispatcher->info (s_templates_info_key));
  int current_template = dispatcher->info (s_current_template_info_key).to_int ();

  std::vector<std::string> menu_entries = dispatcher->menu ()->group ("ruler_mode_group");
  for (std::vector<std::string>::const_iterator m = menu_entries.begin (); m != menu_entries.end (); ++m) {
    lay::Action *action = dispatcher->menu ()->action (*m);
    if (current_template >= 0 && current_template < int (templates.size ())) {
      action->set_title (templates [current_template].title ());
    } else {
      action->set_title (std::string ());
    }
  }

  if (templates.size () > 1) {
    auto actions = actions_from_var (dispatcher->info (s_actions_info_key));
    auto it = actions.begin ();
    int index = 0;
    for (std::vector<Template>::const_iterator tt = templates.begin (); tt != templates.end () && it != actions.end (); ++tt, ++it, ++index) {
      (*it)->set_checked (index == current_template);
    }
  }

  dispatcher->remove_info (s_current_template_updated_info_key);
}

void 
PluginDeclaration::update_menu (lay::Dispatcher *dispatcher)
{
  if (! dispatcher || ! dispatcher->has_ui ()) {
    return;
  }

  auto templates = templates_from_var (dispatcher->info (s_templates_info_key));
  int current_template = dispatcher->info (s_current_template_info_key).to_int ();

  std::vector<std::string> menu_entries = dispatcher->menu ()->group ("ruler_mode_group");
  for (std::vector<std::string>::const_iterator m = menu_entries.begin (); m != menu_entries.end (); ++m) {
    lay::Action *action = dispatcher->menu ()->action (*m);
    if (current_template >= 0 && current_template < int (templates.size ())) {
      action->set_title (templates [current_template].title ());
    } else {
      action->set_title (std::string ());
    }
  }
  
  std::vector<std::string> tmpl_group = dispatcher->menu ()->group ("ruler_templates_group");
  for (std::vector<std::string>::const_iterator t = tmpl_group.begin (); t != tmpl_group.end (); ++t) {
    std::vector<std::string> items = dispatcher->menu ()->items (*t);
    for (std::vector<std::string>::const_iterator i = items.begin (); i != items.end (); ++i) {
      dispatcher->menu ()->delete_item (*i);
    }
  }
    
  dispatcher->remove_info (s_actions_info_key);
  std::vector<lay::ConfigureAction *> actions;

  if (templates.size () > 1) {
    int it = 0;
    for (std::vector<Template>::const_iterator tt = templates.begin (); tt != templates.end (); ++tt, ++it) {
      lay::ConfigureAction *action = new lay::ConfigureAction (tt->title (), cfg_current_ruler_template, tl::to_string (it));
      actions.push_back (action);
      action->set_checkable (true);
      action->set_checked (it == current_template);
      for (std::vector<std::string>::const_iterator t = tmpl_group.begin (); t != tmpl_group.end (); ++t) {
        dispatcher->menu ()->insert_item (*t + ".end", "ruler_template_" + tl::to_string (it), action);
      }
    }
  }

  dispatcher->set_info (s_actions_info_key, actions_to_var (actions));
  dispatcher->remove_info (s_templates_updated_info_key);
  dispatcher->remove_info (s_current_template_updated_info_key);
}

void
PluginDeclaration::register_annotation_template (const ant::Template &t, lay::Plugin *plugin)
{
  lay::Dispatcher *dispatcher = lay::Dispatcher::instance ();
  if (plugin) {
    dispatcher = plugin->dispatcher ();
  }
  if (! dispatcher) {
    return;
  }

  auto templates = templates_from_var (dispatcher->info (s_templates_info_key));

  if (t.category ().empty ()) {
    return;
  }

  for (std::vector<ant::Template>::iterator i = templates.begin (); i != templates.end (); ++i) {
    if (i->category () == t.category ()) {
      return;
    }
  }

  templates.push_back (t);
  dispatcher->set_info (s_templates_info_key, templates_to_var (templates));

  dispatcher->config_set (cfg_ruler_templates, ant::TemplatesConverter ().to_string (templates));
  dispatcher->config_end (); //  @@@ which dispatcher does this send to config_finalize? -> needs Dispatcher argument of finalize_config
}

void
PluginDeclaration::unregister_annotation_template (const std::string &category, lay::Plugin *plugin)
{
  lay::Dispatcher *dispatcher = lay::Dispatcher::instance ();
  if (plugin) {
    dispatcher = plugin->dispatcher ();
  }
  if (! dispatcher) {
    return;
  }

  auto templates = templates_from_var (dispatcher->info (s_templates_info_key));

  std::vector<ant::Template> tpl;

  if (! category.empty ()) {
    for (auto i = templates.begin (); i != templates.end (); ++i) {
      if (i->category () != category) {
        tpl.push_back (*i);
      }
    }
  }

  templates.swap (tpl);

  dispatcher->config_set (cfg_ruler_templates, ant::TemplatesConverter ().to_string (templates));
  dispatcher->config_end (); //  @@@ which dispatcher does this send to config_finalize? -> needs Dispatcher argument of finalize_config
}

static tl::RegisteredClass<lay::PluginDeclaration> config_decl (new ant::PluginDeclaration (), 3000, "ant::Plugin");

}

