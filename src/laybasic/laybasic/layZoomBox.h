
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



#ifndef HDR_layZoomBox
#define HDR_layZoomBox

#include "layViewObject.h"
#include "layPlugin.h"

namespace lay
{

class LayoutViewBase;
class LayoutCanvas;
class RubberBox;

class LAYBASIC_PUBLIC ZoomService
  : public lay::ViewService, public lay::Plugin
{
public: 
  ZoomService (lay::LayoutViewBase *view);
  ~ZoomService ();

  void set_colors (tl::Color background, tl::Color text);
  void begin (const db::DPoint &pos);
  void begin_pan (const db::DPoint &pos);

  /**
   *  @brief Enables or disables temporary Spacebar hand-pan mode
   *
   *  Returns true if the state changed or the key event was handled.
   */
  bool set_space_pan_mode (bool active);

  /**
   *  @brief Cancels temporary Spacebar hand-pan mode unconditionally (e.g. on focus loss)
   */
  void cancel_space_pan ();

  lay::ViewService *view_service_interface ()
  {
    return this;
  }

private:
  enum ScrollGestureMode {
    ScrollModeNone = 0,
    ScrollModePan = 1,
    ScrollModeZoom = 2
  };

  virtual bool mouse_move_event (const db::DPoint &p, unsigned int buttons, bool prio);
  virtual bool mouse_release_event (const db::DPoint &p, unsigned int buttons, bool prio);
  virtual bool mouse_press_event (const db::DPoint &p, unsigned int buttons, bool prio);
  virtual bool mouse_click_event (const db::DPoint &p, unsigned int buttons, bool prio);
  virtual bool wheel_event (int delta, bool horizontal, const db::DPoint &p, unsigned int buttons, bool prio);
  virtual bool pixel_wheel_event (const db::DPoint &pixel_delta, ScrollPhase phase, const db::DPoint &p, unsigned int buttons, bool prio);
  virtual bool native_gesture_event (NativeGestureType type, double value, const db::DPoint &p, unsigned int buttons, bool prio);
  virtual void drag_cancel ();

  void zoom_at (const db::DPoint &p, double f, bool replace_state);

  db::DPoint m_p1, m_p2;
  db::DBox m_vp;
  lay::LayoutViewBase *mp_view;
  lay::RubberBox *mp_box;
  unsigned int m_color;
  bool m_panning;
  bool m_space_pan_active;
  bool m_space_pan_dragging;
  ScrollGestureMode m_scroll_mode;
  bool m_scroll_state_pushed;
  bool m_pinch_state_pushed;
};

}

#endif


