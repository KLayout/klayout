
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

#include "layStatusWidgets.h"
#include "tlString.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QFontMetrics>

namespace lay
{

// --------------------------------------------------------------------------------

CoordinateStatusWidget::CoordinateStatusWidget (QWidget *parent)
  : QFrame (parent)
{
  QHBoxLayout *cp_frame_ly = new QHBoxLayout (this);
  cp_frame_ly->setContentsMargins (0, 0, 0, 0);

  QLabel *xy_status_icon = new QLabel (this);
  xy_status_icon->setText(QString::fromUtf8 ("<html><b>&nbsp;&nbsp;xy</b></html>"));
  cp_frame_ly->addWidget (xy_status_icon);

  mp_cpx_label = new QLabel (this);
  mp_cpx_label->setObjectName (QString::fromUtf8 ("cpx_label"));
  mp_cpx_label->setAlignment (Qt::AlignVCenter | Qt::AlignRight);
  mp_cpx_label->setMinimumSize (100, 0);
  mp_cpx_label->setToolTip (QObject::tr ("Current cursor position (x)"));
  cp_frame_ly->addWidget (mp_cpx_label);

  mp_cpy_label = new QLabel (this);
  mp_cpy_label->setObjectName (QString::fromUtf8 ("cpy_label"));
  mp_cpy_label->setAlignment (Qt::AlignVCenter | Qt::AlignRight);
  mp_cpy_label->setMinimumSize (100, 0);
  mp_cpy_label->setToolTip (QObject::tr ("Current cursor position (y)"));
  cp_frame_ly->addWidget (mp_cpy_label);
}

void
CoordinateStatusWidget::current_pos (double x, double y, bool dbu_units)
{
  mp_cpx_label->setText (tl::to_qstring (dbu_units ? tl::db_to_string (x) : tl::micron_to_string (x)));
  mp_cpy_label->setText (tl::to_qstring (dbu_units ? tl::db_to_string (y) : tl::micron_to_string (y)));
}

void
CoordinateStatusWidget::clear_current_pos ()
{
  mp_cpx_label->setText (QString ());
  mp_cpy_label->setText (QString ());
}

// --------------------------------------------------------------------------------

MessageStatusWidget::MessageStatusWidget (QWidget *parent)
  : QFrame (parent),
    m_message_timer_priority (-1)
{
  QHBoxLayout *msg_frame_ly = new QHBoxLayout (this);
  msg_frame_ly->setContentsMargins (0, 0, 0, 0);

  QLabel *sel_status_icon = new QLabel (this);
  sel_status_icon->setText(QString::fromUtf8 ("<html><b>&nbsp;&nbsp;G</b></html>"));
  msg_frame_ly->addWidget (sel_status_icon);

  mp_msg_label = new QLabel (this);
  mp_msg_label->setObjectName (QString::fromUtf8 ("msg_label"));
  mp_msg_label->setToolTip (QObject::tr ("General status"));
  msg_frame_ly->addWidget (mp_msg_label);
  msg_frame_ly->setStretchFactor (mp_msg_label, 1);

  //  install timer for message timeout
  connect (&m_message_timer, SIGNAL (timeout ()), this, SLOT (message_timer ()));
  m_message_timer.setSingleShot (true);
}

static int fm_width (const QFontMetrics &fm, const QString &s)
{
#if QT_VERSION >= 0x60000
  return fm.horizontalAdvance (s);
#else
  return fm.width (s);
#endif
}

void
MessageStatusWidget::format_message ()
{
  std::string msg;
  if (! m_messages.empty ()) {
    msg = (--m_messages.end ())->second;
  }

  QFontMetrics fm (mp_msg_label->font ());

  std::string full_message;
  for (const char *c = msg.c_str (); *c; ++c) {
    if (*c == '\\' && (c[1] == '(' || c[1] == ')')) {
      ++c;
    } else {
      full_message += *c;
    }
  }

  std::string short_message;
  size_t ndrop = 0;
  size_t prev_len = 0;
  bool use_ellipsis = true;

  do {

    size_t nsection = 0;
    bool in_drop = false;
    prev_len = ndrop > 0 ? short_message.size () : std::numeric_limits<size_t>::max ();

    short_message.clear ();

    for (const char *c = msg.c_str (); *c; ++c) {
      if (*c == '\\' && c[1] == '(') {
        if (nsection++ < ndrop) {
          in_drop = true;
          if (use_ellipsis) {
            short_message += "...";
            use_ellipsis = false;
          }
        }
        ++c;
      } else if (*c == '\\' && c[1] == ')') {
        in_drop = false;
        ++c;
      } else if (! in_drop) {
        use_ellipsis = true;
        short_message += *c;
      }
    }

    ++ndrop;

  } while (short_message.size () < prev_len && fm_width (fm, QString::fromUtf8 (" ") + tl::to_qstring (short_message)) > mp_msg_label->width ());

  mp_msg_label->setText (QString::fromUtf8 (" ") + tl::to_qstring (short_message));
  mp_msg_label->setToolTip (tl::to_qstring (full_message));
}

void
MessageStatusWidget::resizeEvent (QResizeEvent *)
{
  format_message ();
}

void
MessageStatusWidget::message (const std::string &s, int ms, int priority)
{
  if (s.empty () && priority < 0) {

    m_messages.clear ();

  } else if (s.empty ()) {

    m_messages.erase (priority);

  } else {

    //  simulate timeout of previous message timer
    if (m_message_timer_priority >= 0) {
      m_messages.erase (m_message_timer_priority);
    }

    m_messages[priority] = s;

    if (ms >= 0) {
      m_message_timer_priority = priority;
      m_message_timer.start (ms);
    } else {
      m_message_timer_priority = -1;
    }

  }

  format_message ();
}

void
MessageStatusWidget::clear_messages ()
{
  m_message_timer.stop ();
  m_message_timer_priority = -1;
  m_messages.clear ();
  format_message ();
}

void
MessageStatusWidget::message_timer ()
{
  if (m_message_timer_priority >= 0) {
    m_messages.erase (m_message_timer_priority);
  }
  m_message_timer_priority = -1;
  format_message ();
}

// --------------------------------------------------------------------------------

TechnologyStatusWidget::TechnologyStatusWidget (QWidget *parent)
  : QFrame (parent)
{
  QHBoxLayout *msg_frame_ly = new QHBoxLayout (this);
  msg_frame_ly->setContentsMargins (0, 0, 0, 0);

  QLabel *tech_status_icon = new QLabel (this);
  tech_status_icon->setText(QString::fromUtf8 ("<html>&nbsp;<b>T</b></html>"));
  msg_frame_ly->addWidget (tech_status_icon);

  mp_tech_status_label = new QLabel (this);
  mp_tech_status_label->setObjectName (QString::fromUtf8 ("tech_status_label"));
  mp_tech_status_label->setMinimumSize (QSize (100, 0));
  mp_tech_status_label->setToolTip (QObject::tr ("Current technology"));
  msg_frame_ly->addWidget (mp_tech_status_label);
  msg_frame_ly->setStretchFactor (mp_tech_status_label, 1);
}

void
TechnologyStatusWidget::tech_message (const std::string &s)
{
  mp_tech_status_label->setText(tl::to_qstring (s));
}

}

#endif
