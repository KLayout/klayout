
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


#include "layZoomBox.h"
#include "layRubberBox.h"
#include "layLayoutViewBase.h"

#include <algorithm>
#include <cmath>

namespace lay
{

// -------------------------------------------------------------
//  ZoomService implementation

ZoomService::ZoomService (lay::LayoutViewBase *view)
  : lay::ViewService (view->canvas ()), lay::Plugin (view),
    mp_view (view),
    mp_box (0),
    m_color (0),
    m_panning (false),
    m_space_pan_active (false),
    m_space_pan_dragging (false),
    m_scroll_mode (ScrollModeNone),
    m_scroll_state_pushed (false),
    m_pinch_state_pushed (false)
{ }

ZoomService::~ZoomService ()
{
  drag_cancel ();
}

void
ZoomService::drag_cancel ()
{
  if (mp_box) {
    delete mp_box;
    mp_box = 0;
  }
  m_panning = false;
  m_space_pan_active = false;
  m_space_pan_dragging = false;
  m_scroll_mode = ScrollModeNone;
  m_scroll_state_pushed = false;
  m_pinch_state_pushed = false;
  if (ui ()) {
    ui ()->ungrab_mouse (this);
    set_cursor (lay::Cursor::none);
  }
}

bool
ZoomService::set_space_pan_mode (bool active)
{
  if (active) {
    if (m_space_pan_active || mp_box || m_panning) {
      return m_space_pan_active;
    }
    m_space_pan_active = true;
    m_space_pan_dragging = false;
    if (ui ()) {
      //  Temporarily grab mouse at the front of the grabber stack without
      //  deactivating or cancelling the active editing tool or selection.
      ui ()->grab_mouse (this, false);
      set_cursor (lay::Cursor::open_hand);
    }
    return true;
  } else {
    if (! m_space_pan_active) {
      return false;
    }
    m_space_pan_active = false;
    if (! m_space_pan_dragging && ui ()) {
      ui ()->ungrab_mouse (this);
      set_cursor (lay::Cursor::none);
    }
    return true;
  }
}

void
ZoomService::cancel_space_pan ()
{
  if (m_space_pan_active || m_space_pan_dragging) {
    m_space_pan_active = false;
    m_space_pan_dragging = false;
    m_panning = false;
    if (ui ()) {
      ui ()->ungrab_mouse (this);
      set_cursor (lay::Cursor::none);
    }
  }
}

void 
ZoomService::set_colors (tl::Color /*background*/, tl::Color color)
{
  m_color = color.rgb ();
  if (mp_box) {
    mp_box->set_color (m_color);
  }
}

bool 
ZoomService::mouse_move_event (const db::DPoint &p, unsigned int /*buttons*/, bool prio) 
{
  if (prio) {

    if (mp_box) {

      m_p2 = p;
      mp_box->set_points (m_p1, m_p2);

      mp_view->message ("w: " + tl::micron_to_string (fabs (m_p2.x () - m_p1.x ())) + "  h: " + tl::micron_to_string (fabs (m_p2.y () - m_p1.y ())));

    } else if (m_panning && mp_view) {

      if (m_space_pan_dragging) {
        set_cursor (lay::Cursor::closed_hand);
      }
      m_vp.move (m_p1 - p);
      mp_view->pop_state ();  //  we will overwrite the previous state so we don't collect tiny move events
      mp_view->zoom_box (m_vp);

    } else if (m_space_pan_active) {

      set_cursor (lay::Cursor::open_hand);

    }

    return true;

  } else {
    return false;
  }
}

bool 
ZoomService::mouse_press_event (const db::DPoint &p, unsigned int buttons, bool prio)
{
  if (prio) {

    if (m_space_pan_active && ! m_panning && ! mp_box && (buttons & lay::LeftButton) != 0) {
      m_space_pan_dragging = true;
      mp_view->stop_redraw ();
      begin_pan (p);
      set_cursor (lay::Cursor::closed_hand);
      return true;
    } else if (m_space_pan_active) {
      set_cursor (lay::Cursor::open_hand);
      return true;
    }

  } else if ((buttons & lay::RightButton) != 0) {

    mp_view->stop_redraw (); // TODO: how to restart if zoom is aborted?
    if ((buttons & lay::ShiftButton) != 0) {
      begin_pan (p);
    } else {
      begin (p);
    }

    return true;

  } else if ((buttons & lay::MidButton) != 0) {

    mp_view->stop_redraw (); // TODO: how to restart if zoom is aborted?
    begin_pan (p);
    return true;

  }

  return false;
}

bool 
ZoomService::mouse_click_event (const db::DPoint &p, unsigned int buttons, bool prio) 
{ 
  if (prio && m_space_pan_active) {
    set_cursor (lay::Cursor::open_hand);
    return true;
  }

  if (! prio && (buttons & lay::RightButton) != 0) {
    db::DBox vp = ui ()->mouse_event_viewport ();
    if (mp_view && vp.contains (p)) {
      db::DVector d = (vp.p2 () - vp.p1 ()) * 0.5;
      mp_view->zoom_box (db::DBox (p - d, p + d));
    }
  }
  return false;
}

bool 
ZoomService::mouse_release_event (const db::DPoint & /*p*/, unsigned int /*buttons*/, bool prio) 
{ 
  if (prio) {

    if (m_space_pan_dragging) {

      m_space_pan_dragging = false;
      m_panning = false;
      if (m_space_pan_active) {
        set_cursor (lay::Cursor::open_hand);
      } else {
        ui ()->ungrab_mouse (this);
        set_cursor (lay::Cursor::none);
      }
      return true;

    } else if (m_space_pan_active && ! mp_box && ! m_panning) {

      set_cursor (lay::Cursor::open_hand);
      return true;

    }

    m_panning = false;
    ui ()->ungrab_mouse (this);

    if (mp_box) {

      delete mp_box;
      mp_box = 0;

      db::DBox vp = ui ()->mouse_event_viewport ();
      db::DVector d = (vp.p2 () - vp.p1 ()) * 0.5;

      if (mp_view) {

        //  we need to use the original screen coordinate to find the move direction
        db::DPoint p1s = ui ()->mouse_event_trans ().trans (m_p1);
        db::DPoint p2s = ui ()->mouse_event_trans ().trans (m_p2);

        if (p2s.x () > p1s.x () && p1s.y () < p2s.y ()) {

          //  upward right: zoom fit
          mp_view->zoom_fit ();

        } else {

          double fx = fabs (m_p2.x () - m_p1.x ()) / vp.width ();
          double fy = fabs (m_p2.y () - m_p1.y ()) / vp.height ();
          double f = std::max (0.001, std::max (fx, fy));

          if (p1s.x () > p2s.x () || p1s.y () < p2s.y ()) {
            // zoom out
            f = 1.0 / f;
          }

          db::DPoint c = m_p1 + (m_p2 - m_p1) * 0.5;
          db::DBox b (c - d * f, c + d * f);
          mp_view->zoom_box (b);

        }

      }

    }

  }

  return false;
}

bool 
ZoomService::wheel_event (int delta, bool /*horizontal*/, const db::DPoint &p, unsigned int buttons, bool prio)
{
  //  Only act without the mouse being grabbed.
  if (! prio) {

    db::DBox vp = ui ()->mouse_event_viewport ();
    if (mp_view && vp.contains (p) && vp.width () > 0 && vp.height () > 0) {

      enum { horizontal, vertical, zoom } direction = zoom;
      if (mp_view->mouse_wheel_mode () == 0) {

        if ((buttons & lay::ShiftButton) != 0) {
          direction = vertical;
        } else if ((buttons & lay::ControlButton) != 0) {
          direction = horizontal;
        } else {
          direction = zoom;
        }

      } else {

        if ((buttons & lay::ShiftButton) != 0) {
          direction = horizontal;
        } else if ((buttons & lay::ControlButton) != 0) {
          direction = zoom;
        } else {
          direction = vertical;
        }

      }

      if (direction == vertical) {

        if (delta > 0) {
          mp_view->pan_up ();
        } else {
          mp_view->pan_down ();
        }

      } else if (direction == horizontal) {

        if (delta > 0) {
          mp_view->pan_left ();
        } else {
          mp_view->pan_right ();
        }

      } else {

        double zoom_step = 0.25; // TODO: make variable?

        double f;
        if (delta > 0) {
          f = 1.0 / (1.0 + zoom_step * (delta / 120.0));
        } else {
          f = 1.0 + zoom_step * (-delta / 120.0);
        }

        mp_view->zoom_box (db::DBox (p.x () - (p.x () - vp.left ()) * f, 
                                     p.y () - (p.y () - vp.bottom ()) * f,
                                     p.x () - (p.x () - vp.right ()) * f, 
                                     p.y () - (p.y () - vp.top ()) * f));

      }

    }

  }
  return false;
}

void
ZoomService::zoom_at (const db::DPoint &p, double f, bool replace_state)
{
  db::DBox vp = ui ()->mouse_event_viewport ();
  if (mp_view && vp.width () > 0.0 && vp.height () > 0.0) {
    db::DBox new_vp (p.x () - (p.x () - vp.left ()) * f,
                     p.y () - (p.y () - vp.bottom ()) * f,
                     p.x () - (p.x () - vp.right ()) * f,
                     p.y () - (p.y () - vp.top ()) * f);
    if (new_vp.width () > 1e-9 && new_vp.height () > 1e-9) {
      if (replace_state) {
        mp_view->pop_state ();
      }
      mp_view->zoom_box (new_vp);
    }
  }
}

bool
ZoomService::pixel_wheel_event (const db::DPoint &pixel_delta, ScrollPhase phase, const db::DPoint &p, unsigned int buttons, bool prio)
{
  if (! mp_view || ! mp_view->mac_trackpad_gestures ()) {
    return false;
  }

  //  Act when not grabbed by another service (or while hovering in Space-pan mode)
  if (! prio || (m_space_pan_active && ! m_panning)) {

    bool zoom_mod = (buttons & (lay::AltButton | lay::ControlButton | lay::MetaButton)) != 0;

    if (phase == lay::ScrollPhaseBegin) {
      m_scroll_mode = zoom_mod ? ScrollModeZoom : ScrollModePan;
      m_scroll_state_pushed = false;
      if (pixel_delta.x () == 0.0 && pixel_delta.y () == 0.0) {
        return true;
      }
    } else if (phase == lay::ScrollPhaseEnd) {
      m_scroll_mode = ScrollModeNone;
      m_scroll_state_pushed = false;
      return true;
    } else if (phase == lay::ScrollPhaseMomentum) {
      //  Momentum-phase lock guard: never allow modifier keys pressed during
      //  coasting inertia (Qt::ScrollMomentum) to switch pan into zoom.
      if (m_scroll_mode == ScrollModeNone) {
        m_scroll_mode = ScrollModePan;
      } else if (m_scroll_mode == ScrollModeZoom) {
        //  Stop zoom crisply once fingers leave the surface instead of coasting.
        return true;
      }
    } else {
      //  Active ScrollUpdate or unphased pixel-delta event
      m_scroll_mode = zoom_mod ? ScrollModeZoom : ScrollModePan;
      if (phase == lay::ScrollPhaseNone) {
        m_scroll_state_pushed = false;
      }
    }

    //  Magic Mouse click micro-slip guard: ignore sub-4pt touch jitter while a
    //  mouse button is held down so clicks do not drift the canvas.
    if ((buttons & lay::MouseButtonMask) != 0 &&
        std::fabs (pixel_delta.x ()) < 4.0 &&
        std::fabs (pixel_delta.y ()) < 4.0) {
      return true;
    }

    if (pixel_delta.x () == 0.0 && pixel_delta.y () == 0.0) {
      return true;
    }

    db::DBox vp = ui ()->mouse_event_viewport ();
    if (vp.width () > 0.0 && vp.height () > 0.0) {

      m_pinch_state_pushed = false;

      if (m_scroll_mode == ScrollModeZoom) {

        double dy = pixel_delta.y () != 0.0 ? pixel_delta.y () : pixel_delta.x ();
        if (dy != 0.0) {
          double f = std::exp (-dy * 0.005);
          f = std::max (0.1, std::min (10.0, f));
          zoom_at (p, f, m_scroll_state_pushed);
          m_scroll_state_pushed = true;
        }

      } else {

        //  Convert logical-point pixel delta via pixel_to_um so Retina DPR and
        //  arbitrary global_trans (rotations / mirrors) are respected 1:1.
        db::DVector delta_um = ui ()->pixel_to_um (db::DPoint (0.0, 0.0)) - ui ()->pixel_to_um (pixel_delta);
        vp.move (delta_um);
        if (m_scroll_state_pushed) {
          mp_view->pop_state ();
        }
        mp_view->zoom_box (vp);
        m_scroll_state_pushed = true;

      }

    }

    return true;
  }

  return false;
}

bool
ZoomService::native_gesture_event (NativeGestureType type, double value, const db::DPoint &p, unsigned int /*buttons*/, bool prio)
{
  if (! mp_view || ! mp_view->mac_trackpad_gestures ()) {
    return false;
  }

  if (! prio || (m_space_pan_active && ! m_panning)) {

    if (type == lay::GestureBegin) {
      m_pinch_state_pushed = false;
      return true;
    } else if (type == lay::GestureEnd) {
      m_pinch_state_pushed = false;
      return true;
    } else if (type == lay::GestureZoom) {
      if (value != 0.0) {
        m_scroll_state_pushed = false;
        //  Cocoa magnification value > 0 zooms in (shrinks viewport box).
        //  Exponential mapping ensures pinch-in + pinch-out is exact inverse.
        double f = std::exp (-value);
        f = std::max (0.1, std::min (10.0, f));
        zoom_at (p, f, m_pinch_state_pushed);
        m_pinch_state_pushed = true;
      }
      return true;
    } else if (type == lay::GestureSmartZoom) {
      mp_view->zoom_fit ();
      return true;
    }

  }

  return false;
}

void 
ZoomService::begin_pan (const db::DPoint &pos)
{ 
  if (mp_box) {
    delete mp_box;
  }
  mp_box = 0;

  m_panning = true;
  m_p1 = pos;
  m_vp = ui ()->mouse_event_viewport ();

  //  store one state which we are going to update
  mp_view->zoom_box (m_vp);

  ui ()->grab_mouse (this, true);
}

void 
ZoomService::begin (const db::DPoint &pos)
{ 
  if (mp_box) {
    delete mp_box;
  }

  m_panning = false;
  m_p1 = pos;
  m_p2 = pos;
  mp_box = new lay::RubberBox (ui (), m_color, pos, pos);

  ui ()->grab_mouse (this, true);
}

// ----------------------------------------------------------------------------

class ZoomServiceDeclaration
  : public lay::PluginDeclaration
{
public:
  ZoomServiceDeclaration ()
  {
    // .. nothing yet ..
  }

  virtual lay::Plugin *create_plugin (db::Manager * /*manager*/, lay::Dispatcher * /*dispatcher*/, lay::LayoutViewBase *view) const
  {
    return new ZoomService (view);
  }
};

static tl::RegisteredClass<lay::PluginDeclaration> zoom_service_decl (new ZoomServiceDeclaration (), -990, "laybasic::ZoomServicePlugin");

}
