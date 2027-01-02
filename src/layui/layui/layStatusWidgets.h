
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

#if defined(HAVE_QT)

#ifndef HDR_layStatusWidgets
#define HDR_layStatusWidgets

#include "layuiCommon.h"

#include <QFrame>
#include <QLabel>
#include <QTimer>

#include <map>
#include <string>

namespace lay
{

/**
 *  @brief A widget displaying the current coordinates
 */
class LAYUI_PUBLIC CoordinateStatusWidget
  : public QFrame
{
Q_OBJECT

public:
  CoordinateStatusWidget (QWidget *parent);

public slots:
  void current_pos (double x, double y, bool dbu_units);
  void clear_current_pos ();

private:
  QLabel *mp_cpx_label, *mp_cpy_label;
};

/**
 *  @brief A widget displaying the current coordinates
 */
class LAYUI_PUBLIC MessageStatusWidget
  : public QFrame
{
Q_OBJECT

public:
  MessageStatusWidget (QWidget *parent);

public slots:
  void message (const std::string &msg, int timeout_ms, int prio);
  void clear_messages ();

private slots:
  void message_timer ();

protected:
  void resizeEvent (QResizeEvent *event);

private:
  QLabel *mp_msg_label;
  QTimer m_message_timer;
  int m_message_timer_priority;
  std::map<int, std::string> m_messages;

  void format_message ();
};

/**
 *  @brief A widget displaying the technology
 */
class LAYUI_PUBLIC TechnologyStatusWidget
  : public QFrame
{
Q_OBJECT

public:
  TechnologyStatusWidget (QWidget *parent);

public slots:
  void tech_message (const std::string &s);

private:
  QLabel *mp_tech_status_label;
};

}

#endif

#endif
