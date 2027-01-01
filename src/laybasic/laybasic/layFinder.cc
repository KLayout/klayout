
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


#include "tlProgress.h"
#include "layFinder.h"
#include "layTextInfo.h"

namespace lay
{

/** 
 *  @brief A pretty heuristic method to determine the "enclosing distance" of a polygon around a point
 */
template<class Iter, class Point, class Trans>
double poly_dist (Iter edge, const Point &pt, const Trans &t)
{
  double distance = std::numeric_limits<double>::max ();

  while (! edge.at_end ()) {
    std::pair <bool, Point> ret = (*edge).projected (pt);
    if (ret.first) {
      double d = t.ctrans (ret.second.distance (pt));
      if (d < distance) {
        distance = d;
      }
    }
    ++edge;
  }

  return distance;
}

/**
 *  @brief A pretty heuristic method to determine the "enclosing distance" of an edge around a point
 */
template<class Edge, class Point, class Trans>
double edge_dist (Edge edge, const Point &pt, const Trans &t)
{
  double distance = std::numeric_limits<double>::max ();
  std::pair <bool, Point> ret = edge.projected (pt);
  if (ret.first) {
    distance = t.ctrans (ret.second.distance (pt));
  }
  return distance;
}

// -------------------------------------------------------------

//  max. number of tries in single-click selection before giving up
static int point_sel_tests = 10000;

//  max. number of tries in single-click selection before giving up
static int inst_point_sel_tests = 10000;

// ----------------------------------------------------------------------
//  Finder implementation

Finder::Finder (bool point_mode, bool top_level_sel)
  : m_min_level (0), m_max_level (0),
    mp_layout (0), mp_view (0), m_cv_index (0), m_point_mode (point_mode), m_catch_all (false), m_consider_viewport (true), m_top_level_sel (top_level_sel)
{
  m_distance = std::numeric_limits<double>::max ();
}

Finder::~Finder ()
{
  //  .. nothing yet ..
}

bool 
Finder::closer (double d)
{
  //  the proximity is checked and delivered in micron units.
  d *= mp_view->cellview (m_cv_index)->layout ().dbu ();
  if (d <= m_distance) {
    m_distance = d;
    return true;
  } else {
    return false;
  }
}

void 
Finder::start (lay::LayoutViewBase *view, unsigned int cv_index, const std::vector<db::DCplxTrans> &trans, const db::DBox &region, const db::DBox &scan_region, int min_level, int max_level, const std::vector<unsigned int> &layers)
{
  const lay::CellView &cv = view->cellview (cv_index);

  reset_counter ();

  m_layers = layers;
  mp_layout = &cv->layout ();
  mp_view = view;
  m_cv_index = cv_index;
  m_min_level = std::max (0, min_level);
  m_max_level = std::max (m_min_level, std::min (max_level, m_top_level_sel ? ((int) cv.specific_path ().size () + 1) : max_level));

  if (layers.size () == 1) {

    m_box_convert = db::box_convert <db::CellInst, false> (*mp_layout, layers [0]);
    m_cell_box_convert = db::box_convert <db::Cell, false> (layers [0]);

  } else {

    m_box_convert = db::box_convert <db::CellInst, false> (*mp_layout);
    m_cell_box_convert = db::box_convert <db::Cell, false> ();

  }

  m_path.erase (m_path.begin (), m_path.end ());

  for (std::vector<db::DCplxTrans>::const_iterator t = trans.begin (); t != trans.end (); ++t) {

    db::VCplxTrans it = (*t * db::CplxTrans (mp_layout->dbu ())).inverted ();
    m_region = it * region;
    m_scan_region = it * scan_region;

    do_find (*cv.cell (), int (cv.specific_path ().size ()), view->viewport ().trans () * *t, cv.context_trans ());

  }
}

void
Finder::test_edge (const db::ICplxTrans &trans, const db::Edge &edge, double &distance, bool &match)
{
  if (test_edge (trans, edge, true, distance, match) == 0) {
    test_edge (trans, edge, false, distance, match);
  }
}

unsigned int
Finder::test_edge (const db::ICplxTrans &trans, const db::Edge &edg, bool points, double &distance, bool &match)
{
  db::Point p1 = trans * edg.p1 ();
  db::Point p2 = trans * edg.p2 ();

  unsigned int ret = 0;

  if (points) {

    //  we hit the region with the edge end points - take the closest vertex
    if (m_region.contains (p1) || m_region.contains (p2)) {

      double d1 = p1.double_distance (m_region.center ());
      double d2 = p2.double_distance (m_region.center ());
      if (d1 < d2) {
        ret = 1;
      } else {
        ret = 2;
      }

      double d = std::min (d1, d2);
      //  add a penalty of 1 DBU for being on the wrong
      //  side of the edge - this favors the right edge
      //  in case of butting corners
      if (ret == 1) {
        if (db::sprod_sign (m_region.center () - p1, p2 - p1) < 0) {
          d += trans.ctrans (1);
        }
      } else {
        if (db::sprod_sign (m_region.center () - p2, p1 - p2) < 0) {
          d += trans.ctrans (1);
        }
      }

      if (! match || d < distance) {
        distance = d;
      }

      match = true;

    }

  } else {
  
    //  if the edge cuts through the active region: test the
    //  edge as a whole
    db::Edge edg_trans (p1, p2);
    if (edg_trans.clipped (m_region).first) {

      double d = edg_trans.distance_abs (m_region.center ());
      if (! match || d < distance) {
        distance = d;
      }

      ret = 3;
      match = true;

    }

  }

  return ret;
}

void
Finder::do_find (const db::Cell &cell, int level, const db::DCplxTrans &vp, const db::ICplxTrans &t)
{
  if (level <= m_max_level /*take level of cell itself*/ 
      && cell.is_proxy () 
      && m_layers.size () == 1 
      && m_layers [0] == mp_layout->guiding_shape_layer ()) {

    //  when looking at the guiding shape layer, we can visit this cell as well allowing to find the guiding shapes

    db::ICplxTrans it = t.inverted ();
    db::Box scan_box (it * m_scan_region);
    db::Box hit_box (it * m_region);

    if (level >= m_min_level) {
      visit_cell (cell, hit_box, scan_box, vp, t, level);
    }

  } else if (level < m_max_level 
      && (t * m_cell_box_convert (cell)).touches (m_scan_region)
      && (mp_view->select_inside_pcells_mode () || !cell.is_proxy ()) 
      && !mp_view->is_cell_hidden (cell.cell_index (), m_cv_index)
      && !cell.is_real_ghost_cell ()) {

    db::ICplxTrans it = t.inverted ();
    db::Box scan_box (it * m_scan_region);
    db::Box hit_box (it * m_region);

    if (level >= m_min_level) {
      visit_cell (cell, hit_box, scan_box, vp, t, level);
    }

    db::Cell::touching_iterator inst = cell.begin_touching (scan_box);
    while (! inst.at_end ()) {

      const db::CellInstArray &cell_inst = inst->cell_inst ();
      for (db::CellInstArray::iterator p = cell_inst.begin_touching (scan_box, m_box_convert); ! p.at_end (); ++p) {

        m_path.push_back (db::InstElement (*inst, p));

        checkpoint ();

        do_find (mp_layout->cell (cell_inst.object ().cell_index ()), 
                 level + 1,
                 vp,
                 t * cell_inst.complex_trans (*p));

        m_path.pop_back ();

      }

      ++inst;

    }

  }
}

// -------------------------------------------------------------
//  ShapeFinder implementation

ShapeFinder::ShapeFinder (bool point_mode, bool top_level_sel, db::ShapeIterator::flags_type flags, const std::set<lay::ObjectInstPath> *excludes, bool capture_all_shapes)
  : Finder (point_mode, top_level_sel), 
    mp_excludes ((excludes && !excludes->empty ()) ? excludes : 0),
    m_flags (flags), m_cv_index (0), m_topcell (0), 
    mp_text_info (0),
    mp_prop_sel (0), m_inv_prop_sel (false), mp_progress (0),
    m_capture_all_shapes (capture_all_shapes)
{
  m_try_counter = m_tries = point_sel_tests;
}

struct LPContextEqualOp
{
  bool operator() (const lay::LayerPropertiesConstIterator &a, const lay::LayerPropertiesConstIterator &b)
  {
    if (a->cellview_index () != b->cellview_index ()) {
      return false;
    }
    if (a->inverse_prop_sel () != b->inverse_prop_sel ()) {
      return false;
    }
    if (a->prop_sel () != b->prop_sel ()) {
      return false;
    }
    if (a->trans () != b->trans ()) {
      return false;
    }
    if (a->hier_levels () != b->hier_levels ()) {
      return false;
    }

    return true;
  }
};

struct LPContextCompareOp
{
  bool operator() (const lay::LayerPropertiesConstIterator &a, const lay::LayerPropertiesConstIterator &b)
  {
    if (a->cellview_index () != b->cellview_index ()) {
      return a->cellview_index () < b->cellview_index ();
    }
    if (a->inverse_prop_sel () != b->inverse_prop_sel ()) {
      return a->inverse_prop_sel () < b->inverse_prop_sel ();
    }
    if (a->prop_sel () != b->prop_sel ()) {
      return a->prop_sel () < b->prop_sel ();
    }
    if (a->trans () != b->trans ()) {
      return a->trans () < b->trans ();
    }
    if (a->hier_levels () != b->hier_levels ()) {
      return a->hier_levels () < b->hier_levels ();
    }

    return false;
  }
};

bool
ShapeFinder::find (LayoutViewBase *view, const db::DBox &region_mu)
{
  tl::AbsoluteProgress progress (tl::to_string (tr ("Selecting ...")));
  progress.set_unit (1000);
  progress.set_format ("");
  mp_progress = &progress;

  m_context_layers.clear ();
  m_cells_with_context.clear ();

  lay::TextInfo text_info (view);
  mp_text_info = (m_flags & db::ShapeIterator::Texts) != 0 && point_mode () ? &text_info : 0;

  std::vector<lay::LayerPropertiesConstIterator> lprops;
  for (lay::LayerPropertiesConstIterator lp = view->begin_layers (); ! lp.at_end (); ++lp) {
    if (lp->is_visual ()) {
      lprops.push_back (lp);
    }
  }

  std::sort (lprops.begin (), lprops.end (), LPContextCompareOp ());

  std::vector<unsigned int> layers;
  for (std::vector<lay::LayerPropertiesConstIterator>::const_iterator llp = lprops.begin (); llp != lprops.end (); ) {

    layers.clear ();

    lay::LayerPropertiesConstIterator lp0 = *llp;
    LPContextEqualOp eq;
    do {
      int li = (*llp)->layer_index ();
      if (li >= 0) {
        layers.push_back ((unsigned int) li);
      }
      ++llp;
    } while (llp != lprops.end () && eq(lp0, *llp));

    find_internal (view, lp0->cellview_index (), &lp0->prop_sel (), lp0->inverse_prop_sel (), lp0->hier_levels (), lp0->trans (), layers, region_mu);

  }

  //  search on the guiding shapes layer as well 
 
  //  Use the visible layers for the context: the guiding shape is only looked up for cells
  //  having one of these layers
  m_context_layers.clear ();
  for (std::vector<lay::LayerPropertiesConstIterator>::const_iterator llp = lprops.begin (); llp != lprops.end (); ++llp) {
    m_context_layers.push_back ((*llp)->layer_index ());
  }

  std::set< std::pair<db::DCplxTrans, int> > variants = view->cv_transform_variants ();
  for (std::set< std::pair<db::DCplxTrans, int> >::const_iterator v = variants.begin (); v != variants.end (); ++v) {

    layers.clear ();
    layers.push_back (view->cellview (v->second)->layout ().guiding_shape_layer ());

    std::vector<db::DCplxTrans> trans;
    trans.push_back (v->first);

    find_internal (view, (unsigned int) v->second, 0, false, lay::HierarchyLevelSelection (), trans, layers, region_mu);

  }

  mp_progress = 0;
  m_cells_with_context.clear ();
  m_context_layers.clear ();

  return ! m_founds.empty ();
}

bool 
ShapeFinder::find (lay::LayoutViewBase *view, const lay::LayerProperties &lprops, const db::DBox &region_mu)
{
  tl::AbsoluteProgress progress (tl::to_string (tr ("Selecting ...")));
  progress.set_unit (1000);
  progress.set_format ("");
  mp_progress = &progress;

  m_cells_with_context.clear ();
  m_context_layers.clear ();

  lay::TextInfo text_info (view);
  mp_text_info = (m_flags & db::ShapeIterator::Texts) != 0 ? &text_info : 0;

  std::vector<unsigned int> layers;
  int li = lprops.layer_index ();
  if (li >= 0) {
    layers.push_back ((unsigned int) li);
  }
  bool result = find_internal (view, lprops.cellview_index (), &lprops.prop_sel (), lprops.inverse_prop_sel (), lprops.hier_levels (), lprops.trans (), layers, region_mu);

  mp_progress = 0;
  return result;
}

bool
ShapeFinder::find_internal (lay::LayoutViewBase *view, unsigned int cv_index, const std::set<db::properties_id_type> *prop_sel, bool inv_prop_sel, const lay::HierarchyLevelSelection &hier_sel, const std::vector<db::DCplxTrans> &trans_mu, const std::vector<unsigned int> &layers, const db::DBox &region_mu)
{
  m_cv_index = cv_index;

  const lay::CellView &cv = view->cellview (m_cv_index);
  if (! cv.is_valid ()) {
    return false;
  }

  m_topcell = cv.cell_index ();

  mp_prop_sel = prop_sel;
  m_inv_prop_sel = inv_prop_sel;

  int ctx_path_length = int (cv.specific_path ().size ());

  int min_level = view->get_min_hier_levels ();
  int max_level = view->get_max_hier_levels ();
  if (hier_sel.has_from_level ()) {
    min_level = hier_sel.from_level (ctx_path_length, min_level);
  }
  if (hier_sel.has_to_level ()) {
    max_level = hier_sel.to_level (ctx_path_length, max_level);
  }

  auto flags_saved = m_flags;

  if ((m_flags & db::ShapeIterator::Texts) != 0 && mp_text_info && ! mp_text_info->point_mode ()) {

    m_flags = db::ShapeIterator::Texts;

    try {

      //  for catching all labels we search the whole view area
      db::DBox scan_region_mu = view->viewport ().box ();
      start (view, m_cv_index, trans_mu, region_mu, scan_region_mu, min_level, max_level, layers);

    } catch (StopException) {
      //  ...
    } catch (...) {
      m_flags = flags_saved;
      throw;
    }

    m_flags = db::ShapeIterator::flags_type (flags_saved - db::ShapeIterator::Texts);

  }

  try {

    //  another pass with tight search box and without texts
    start (view, m_cv_index, trans_mu, region_mu, region_mu, min_level, max_level, layers);

  } catch (StopException) {
    //  ...
  } catch (...) {
    m_flags = flags_saved;
    throw;
  }

  m_flags = flags_saved;

  //  return true if anything was found
  return ! m_founds.empty ();
}

void
ShapeFinder::checkpoint ()
{
  if (! point_mode ()) {
    ++*mp_progress;
  } else {
    if (--m_try_counter < 0) {
      throw StopException ();
    }
  }
}

void
ShapeFinder::reset_counter ()
{
  m_try_counter = m_tries;
}

void 
ShapeFinder::visit_cell (const db::Cell &cell, const db::Box &hit_box, const db::Box &scan_box, const db::DCplxTrans &vp, const db::ICplxTrans &t, int /*level*/)
{
  checkpoint ();

  //  Viewport in current cell coordinate space (DBU)
  db::Box viewport_box;
  if (consider_viewport ()) {
    viewport_box = (vp * db::CplxTrans (layout ().dbu ()) * t).inverted () * db::DBox (0, 0, view ()->viewport ().width (), view ()->viewport ().height ());
  }

  if (! m_context_layers.empty ()) {

    std::map<db::cell_index_type, bool>::const_iterator ctx = m_cells_with_context.find (cell.cell_index ());
    if (ctx == m_cells_with_context.end ()) {

      bool has_context = false;
      for (std::vector<int>::const_iterator l = m_context_layers.begin (); l != m_context_layers.end () && ! has_context; ++l) {
        if (! cell.bbox ((unsigned int) *l).empty ()) {
          has_context = true;
        }
      }

      ctx = m_cells_with_context.insert (std::make_pair (cell.cell_index (), has_context)).first;

    }

    if (! ctx->second) {
      return;
    }

  }

  if (! point_mode ()) {

    for (std::vector<unsigned int>::const_iterator l = layers ().begin (); l != layers ().end (); ++l) {

      if (layers ().size () == 1 || (layers ().size () > 1 && cell.bbox (*l).touches (scan_box))) {

        checkpoint ();

        const db::Shapes &shapes = cell.shapes (*l);

        db::ShapeIterator shape = shapes.begin_touching (scan_box, m_flags, mp_prop_sel, m_inv_prop_sel);
        while (! shape.at_end ()) {

          checkpoint ();

          db::Box bbox;
          if (! view ()->text_visible () && shape->is_text ()) {
            //  ignore texts if the view does not show them
          } else if (text_info () && shape->is_text ()) {
            db::CplxTrans t_dbu = db::CplxTrans (layout ().dbu ()) * t;
            db::Text text;
            shape->text (text);
            bbox = t_dbu.inverted () * text_info ()->bbox (t_dbu * text, vp);
          } else {
            bbox = shape->bbox ();
          }

          //  in box mode, just test the boxes
          if (bbox.inside (hit_box)) {

            m_founds.push_back (lay::ObjectInstPath ());
            m_founds.back ().set_cv_index (m_cv_index);
            m_founds.back ().set_topcell (m_topcell);
            m_founds.back ().assign_path (path ().begin (), path ().end ());
            m_founds.back ().set_layer (*l);
            m_founds.back ().set_shape (*shape);

            //  Remove the selection if it's part of the excluded set
            if (mp_excludes != 0 && mp_excludes->find (m_founds.back ()) != mp_excludes->end ()) {
              m_founds.pop_back ();
            }

          }

          ++shape;

        } 

      }

    }

  } else {

    for (std::vector<unsigned int>::const_iterator l = layers ().begin (); l != layers ().end (); ++l) {

      if (layers ().size () == 1 || (layers ().size () > 1 && cell.bbox (*l).touches (scan_box))) {

        checkpoint ();

        const db::Shapes &shapes = cell.shapes (*l);

        db::ShapeIterator shape = shapes.begin_touching (scan_box, m_flags, mp_prop_sel, m_inv_prop_sel);
        while (! shape.at_end ()) {

          checkpoint ();

          bool match = false;
          double d = std::numeric_limits<double>::max ();

          db::Point point (hit_box.center ());

          //  in point mode, test the edges and use a "closest" criterion
          if (shape->is_polygon ()) {

            bool any_valid_edge = m_capture_all_shapes;
            for (db::Shape::polygon_edge_iterator e = shape->begin_edge (); ! e.at_end (); ++e) {
              if (viewport_box.empty () || (*e).clipped (viewport_box).first) {
                any_valid_edge = true;
                test_edge (t, *e, d, match);
              }
            }

            //  test if inside the polygon
            if (! match && any_valid_edge && inside_poly (shape->begin_edge (), point) >= 0) {
              d = poly_dist (shape->begin_edge (), point, t);
              match = true;
            }

          } else if (shape->is_path ()) {

            bool any_valid_edge = m_capture_all_shapes;

            //  test the "spine"
            db::Shape::point_iterator pt = shape->begin_point ();
            if (pt != shape->end_point ()) {
              db::Point p (*pt);
              ++pt;
              for (; pt != shape->end_point (); ++pt) {
                db::Edge e (p, *pt);
                if (viewport_box.empty () || e.clipped (viewport_box).first) {
                  any_valid_edge = true;
                  test_edge (t, e, d, match);
                }
                p = *pt;
              }
            }

            //  convert to polygon and test those edges
            db::Polygon poly;
            shape->polygon (poly);
            for (db::Polygon::polygon_edge_iterator e = poly.begin_edge (); ! e.at_end (); ++e) {
              if (viewport_box.empty () || (*e).clipped (viewport_box).first) {
                any_valid_edge = true;
                test_edge (t, *e, d, match);
              }
            }

            //  test if inside the polygon
            if (! match && any_valid_edge && inside_poly (poly.begin_edge (), point) >= 0) {
              d = poly_dist (poly.begin_edge (), point, t);
              match = true;
            }

          } else if (shape->is_edge ()) {

            db::Edge edge = shape->edge ();

            bool any_valid_edge = m_capture_all_shapes;
            if (viewport_box.empty () || edge.clipped (viewport_box).first) {
              any_valid_edge = true;
              test_edge (t, edge, d, match);
            }

            //  test if inside the polygon
            if (! match && any_valid_edge) {
              d = edge_dist (edge, point, t);
              match = true;
            }

          } else if (shape->is_edge_pair ()) {

            db::EdgePair ep = shape->edge_pair ();

            bool any_valid_edge = m_capture_all_shapes;
            if (viewport_box.empty () || ep.first ().clipped (viewport_box).first) {
              any_valid_edge = true;
              test_edge (t, ep.first (), d, match);
            }
            if (viewport_box.empty () || ep.second ().clipped (viewport_box).first) {
              any_valid_edge = true;
              test_edge (t, ep.second (), d, match);
            }

            //  test if inside the polygon formed by the edge pair
            auto poly = ep.to_polygon (0);
            if (! match && any_valid_edge && inside_poly (poly.begin_edge (), point) >= 0) {
              d = std::min (edge_dist (ep.first (), point, t), edge_dist (ep.second (), point, t));
              match = true;
            }

          } else if (shape->is_box () || shape->is_point () || (shape->is_text () && view ()->text_visible ())) {

            db::Box box = shape->bbox ();
            if (text_info () && shape->is_text ()) {
              db::CplxTrans t_dbu = db::CplxTrans (layout ().dbu ()) * t;
              db::Text text;
              shape->text (text);
              box = t_dbu.inverted () * text_info ()->bbox (t_dbu * text, vp);
            }

            //  point-like boxes are handles which attract the finder
            if (box.width () == 0 && box.height () == 0) {
              d = 0.0;
              match = true;
            } else {

              bool any_valid_edge = m_capture_all_shapes;

              //  convert to polygon and test those edges
              db::Polygon poly (box);
              for (db::Polygon::polygon_edge_iterator e = poly.begin_edge (); ! e.at_end (); ++e) {
                if (viewport_box.empty () || (*e).clipped (viewport_box).first) {
                  any_valid_edge = true;
                  test_edge (t, *e, d, match);
                }
              }

              if (! match && any_valid_edge && box.contains (hit_box.center ())) {
                d = poly_dist (poly.begin_edge (), point, t);
                match = true;
              }

            }

          }

          if (match) {

            lay::ObjectInstPath found;
            found.set_cv_index (m_cv_index);
            found.set_topcell (m_topcell);
            found.assign_path (path ().begin (), path ().end ());
            found.set_layer (*l);
            found.set_shape (*shape);

            if (mp_excludes) {

              //  with an exclude list first create the selection item so we can check
              //  if it's part of the exclude set.

              //  in point mode just store the found object that has the least "distance" and is
              //  not in the exclude set
              match = (mp_excludes->find (found) == mp_excludes->end ());

            }

            if (match && (catch_all () || closer (d))) {

              //  in point mode just store that found that has the least "distance"
              if (m_founds.empty () || catch_all ()) {
                m_founds.push_back (found);
              }

              m_founds.back () = found;

            }

          }

          ++shape;

        }

      }

    }

  }

}

// -------------------------------------------------------------
//  InstFinder implementation

InstFinder::InstFinder (bool point_mode, bool top_level_sel, bool full_arrays, bool enclose_inst, const std::set<lay::ObjectInstPath> *excludes, bool visible_layers)
  : Finder (point_mode, top_level_sel), 
    m_cv_index (0), m_topcell (0), 
    mp_excludes ((excludes && !excludes->empty ()) ? excludes : 0),
    m_full_arrays (full_arrays), 
    m_enclose_insts (enclose_inst), 
    m_visible_layers (visible_layers),
    m_consider_ghost_cells (true),
    m_consider_normal_cells (true),
    mp_view (0), 
    mp_progress (0)
{
  m_tries = inst_point_sel_tests;
}

bool
InstFinder::find (lay::LayoutViewBase *view, const db::DBox &region_mu)
{
  tl::AbsoluteProgress progress (tl::to_string (tr ("Selecting ...")));
  progress.set_unit (1000);
  progress.set_format ("");
  mp_progress = &progress;

  std::set< std::pair<db::DCplxTrans, int> > variants = view->cv_transform_variants_with_empty ();
  for (std::set< std::pair<db::DCplxTrans, int> >::const_iterator v = variants.begin (); v != variants.end (); ++v) {
    find (view, v->second, v->first, region_mu);
  }

  mp_progress = 0;
  return ! m_founds.empty ();
}

bool 
InstFinder::find (LayoutViewBase *view, unsigned int cv_index, const db::DCplxTrans &trans_mu, const db::DBox &region_mu)
{
  tl::AbsoluteProgress progress (tl::to_string (tr ("Selecting ...")));
  progress.set_unit (1000);
  progress.set_format ("");
  mp_progress = &progress;

  bool result = find_internal (view, cv_index, trans_mu, region_mu);

  mp_progress = 0;
  return result;
}

bool 
InstFinder::find_internal (LayoutViewBase *view, unsigned int cv_index, const db::DCplxTrans &trans_mu, const db::DBox &region_mu)
{
  const lay::CellView &cv = view->cellview (cv_index);
  if (! cv.is_valid ()) {
    return false;
  }

  m_visible_layer_indexes.clear ();
  if (m_visible_layers) {
    for (lay::LayerPropertiesConstIterator l = view->begin_layers (); !l.at_end (); ++l) {
      if (! l->has_children () && l->visible (true /*real*/) && l->valid (true /*real*/) && l->cellview_index () == int (cv_index)) {
        m_visible_layer_indexes.push_back (l->layer_index ());
      }
    }
    //  add guiding shape and error layers so we can select cells by error markers or guiding shapes
    if (view->guiding_shapes_visible ()) {
      m_visible_layer_indexes.push_back (cv->layout ().guiding_shape_layer ());
    }
    m_visible_layer_indexes.push_back (cv->layout ().error_layer ());
  }

  m_cv_index = cv_index;
  m_topcell = cv.cell ()->cell_index ();
  mp_view = view;

  //  actually find
  try {
    std::vector<db::DCplxTrans> tv;
    tv.push_back (trans_mu);
    start (view, cv_index, tv, region_mu, region_mu, view->get_min_hier_levels (), view->get_max_hier_levels (), std::vector<unsigned int> ());
  } catch (StopException) {
    // ..
  }

  //  return true if anything was found
  return ! m_founds.empty ();
}

void
InstFinder::checkpoint ()
{
  if (! point_mode ()) {
    ++*mp_progress;
  } else {
    if (--m_try_counter < 0) {
      throw StopException ();
    }
  }
}

void
InstFinder::reset_counter ()
{
  m_try_counter = m_tries;
}

bool
InstFinder::consider_cell (const db::Cell &cell) const
{
  return cell.is_real_ghost_cell () ? m_consider_ghost_cells : m_consider_normal_cells;
}

void 
InstFinder::visit_cell (const db::Cell &cell, const db::Box &search_box, const db::Box & /*scan_box*/, const db::DCplxTrans &vp, const db::ICplxTrans &t, int level)
{
  checkpoint ();

  //  Viewport in current cell coordinate space (DBU)
  db::Box viewport_box;
  if (consider_viewport ()) {
    viewport_box = (vp * db::CplxTrans (layout ().dbu ()) * t).inverted () * db::DBox (0, 0, view ()->viewport ().width (), view ()->viewport ().height ());
  }

  if (! point_mode ()) {

    //  look for instances to check here ..
    for (db::Cell::touching_iterator inst = cell.begin_touching (search_box); ! inst.at_end (); ++inst) {

      const db::CellInstArray &cell_inst = inst->cell_inst ();
      const db::Cell &inst_cell = layout ().cell (cell_inst.object ().cell_index ());

      checkpoint ();

      if (! consider_cell (inst_cell)) {
        continue;
      }

      //  just consider the instances exactly at the last level of
      //  hierarchy (this is where the boxes are drawn) or of cells that
      //  are hidden.
      if (level == max_level () - 1 || inst_cell.is_proxy () || inst_cell.is_real_ghost_cell () || mp_view->is_cell_hidden (inst_cell.cell_index (), m_cv_index)) {

        db::box_convert <db::CellInst, false> bc (layout ());
        for (db::CellInstArray::iterator p = cell_inst.begin_touching (search_box, bc); ! p.at_end (); ++p) {
        
          checkpoint ();

          db::Box ibox;
          if (! m_visible_layers || level == mp_view->get_max_hier_levels () - 1 || inst_cell.is_real_ghost_cell () || mp_view->is_cell_hidden (inst_cell.cell_index (), m_cv_index)) {
            ibox = inst_cell.bbox_with_empty ();
          } else if (inst_cell.bbox ().empty ()) {
            //  empty cells cannot be found by visible layers, so we always select them here
            ibox = inst_cell.bbox_with_empty ();
          } else {
            for (std::vector<int>::const_iterator l = m_visible_layer_indexes.begin (); l != m_visible_layer_indexes.end (); ++l) {
              ibox += inst_cell.bbox (*l);
            }
          }

          if (! ibox.empty ()) {

            db::Box box = cell_inst.complex_trans (*p) * ibox;

            //  in box mode, just test the boxes
            if (! m_enclose_insts || box.inside (search_box)) {

              //  in point mode just store that found that has the least "distance"
              m_founds.push_back (lay::ObjectInstPath ());
              m_founds.back ().set_cv_index (m_cv_index);
              m_founds.back ().set_topcell (m_topcell);
              m_founds.back ().assign_path (path ().begin (), path ().end ());

              //  add the selected instance as the last element of the path
              db::InstElement el;
              el.inst_ptr = *inst;
              if (! m_full_arrays) {
                el.array_inst = p;
              }
              m_founds.back ().add_path (el);

              //  Remove the selection if it's part of the excluded set
              if (mp_excludes != 0 && mp_excludes->find (m_founds.back ()) != mp_excludes->end ()) {
                m_founds.pop_back ();
              }

              //  in "full arrays" mode, a single reference to that array is sufficient
              if (m_full_arrays) {
                break;
              }

            }

          }

        }

      }

    }

  } else {

    //  look for instances to check here ..
    for (db::Cell::touching_iterator inst = cell.begin_touching (search_box); ! inst.at_end (); ++inst) {

      checkpoint ();

      const db::CellInstArray &cell_inst = inst->cell_inst ();
      const db::Cell &inst_cell = layout ().cell (cell_inst.object ().cell_index ());

      if (! consider_cell (inst_cell)) {
        continue;
      }

      //  just consider the instances exactly at the last level of 
      //  hierarchy (this is where the boxes are drawn) or if of cells that
      //  are hidden.
      if (level == max_level () - 1 || inst_cell.is_proxy () || inst_cell.is_real_ghost_cell () || mp_view->is_cell_hidden (inst_cell.cell_index (), m_cv_index)) {

        db::box_convert <db::CellInst, false> bc (layout ());
        for (db::CellInstArray::iterator p = cell_inst.begin_touching (search_box, bc); ! p.at_end (); ++p) {

          checkpoint ();

          bool match = false;
          double d = std::numeric_limits<double>::max ();

          db::Box ibox;
          if (! m_visible_layers || level == mp_view->get_max_hier_levels () - 1 || inst_cell.is_real_ghost_cell () || mp_view->is_cell_hidden (inst_cell.cell_index (), m_cv_index)) {
            ibox = inst_cell.bbox_with_empty ();
          } else if (inst_cell.bbox ().empty ()) {
            //  empty cells cannot be found by visible layers, so we always select them here
            ibox = inst_cell.bbox_with_empty ();
          } else {
            for (std::vector<int>::const_iterator l = m_visible_layer_indexes.begin (); l != m_visible_layer_indexes.end (); ++l) {
              ibox += inst_cell.bbox (*l);
            }
          }

          if (! ibox.empty ()) {

            if (ibox.width () == 0 && ibox.height () == 0) {
              match = true;
              d = 0.0;
            } else {

              //  convert to polygon and test those edges
              db::Polygon poly (cell_inst.complex_trans (*p) * db::Polygon (ibox));

              bool any_valid_edge = false;
              for (db::Polygon::polygon_edge_iterator e = poly.begin_edge (); ! e.at_end (); ++e) {
                //  only consider edges that cut through the viewport
                if (viewport_box.empty () || (*e).clipped (viewport_box).first) {
                  any_valid_edge = true;
                  test_edge (t, *e, d, match);
                }
              }

              if (! match && any_valid_edge && db::inside_poly (poly.begin_edge (), search_box.center ())) {
                d = poly_dist (poly.begin_edge (), search_box.center (), t);
                match = true;
              }

            }

            d += 1; // the instance has a small penalty so that shapes win over instances

          }

          if (match) {

            lay::ObjectInstPath found;
            found.set_cv_index (m_cv_index);
            found.set_topcell (m_topcell);
            found.assign_path (path ().begin (), path ().end ());

            //  add the selected instance as the last element of the path
            db::InstElement el;
            el.inst_ptr = *inst;
            if (! m_full_arrays) {
              el.array_inst = p;
            }
            found.add_path (el);

            if (mp_excludes) {

              //  with an exclude list first create the selection item so we can check
              //  if it's part of the exclude set.

              //  in point mode just store the found object that has the least "distance" and is
              //  not in the exclude set
              match = (mp_excludes->find (found) == mp_excludes->end ());

            }

            if (match && (catch_all () || closer (d))) {

              //  in point mode just store that found that has the least "distance"
              if (m_founds.empty () || catch_all ()) {
                m_founds.push_back (lay::ObjectInstPath ());
              }

              m_founds.back () = found;

            }

          }

        }

      }

    }

  }

}

} // namespace lay

