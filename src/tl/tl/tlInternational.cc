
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


#include "tlInternational.h"
#include "tlString.h"

#if defined(HAVE_QT)
# include <QTextCodec>
#endif

#include <memory>
#include <iostream>
#include <locale.h>
#include <stdio.h>
#if !defined(_WIN32)
# include <langinfo.h>
#endif

namespace tl
{

#if defined(HAVE_QT)

QTextCodec *ms_system_codec = 0;

QString to_qstring (const std::string &s)
{
  return QString::fromUtf8 (s.c_str (), s.size ());
}

std::string to_string (const QString &s)
{
  auto utf8 = s.toUtf8 ();
  return std::string (utf8.constData (), utf8.size ());
}

#if !defined(_WIN32)
std::string system_to_string (const std::string &s)
{
  if (! ms_system_codec) {
    initialize_codecs ();
  }

  QString qs (ms_system_codec->toUnicode (s.c_str ()));
  return std::string (qs.toUtf8 ().constData ());
}

std::string string_to_system (const std::string &s)
{
  if (! ms_system_codec) {
    initialize_codecs ();
  }

  QString qs = QString::fromUtf8 (s.c_str (), s.size ());
  return std::string (ms_system_codec->fromUnicode (qs).constData ());
}
#endif

void initialize_codecs ()
{
  //  determine encoder for system strings
#ifdef _WIN32
  ms_system_codec = 0;
#elif defined(__APPLE__) || defined(Q_OS_MAC)
  //  macOS Finder launches apps without LANG/LC_CTYPE, leaving the C locale at "C"/US-ASCII,
  //  while Darwin VFS/APFS/HFS+ paths are unconditionally UTF-8.
  setlocale (LC_CTYPE, "UTF-8");
  ms_system_codec = QTextCodec::codecForName ("UTF-8");
#else
  setlocale (LC_ALL, "");
  ms_system_codec = QTextCodec::codecForName (nl_langinfo (CODESET));
  if (! ms_system_codec) {
    ms_system_codec = QTextCodec::codecForName ("Latin-1");
  }
#endif

  static std::locale c_locale ("C");
  std::cout.imbue (c_locale);
  std::cin.imbue (c_locale);
  std::cerr.imbue (c_locale);
}

#else

std::string system_to_string (const std::string &s)
{
  return tl::to_string_from_local (s.c_str ());
}

std::string string_to_system (const std::string &s)
{
  return tl::to_local (s);
}

std::string tr (const char *s)
{
  //  TODO: this is a fallback implementation without translation
  return std::string (s);
}

#endif

std::string tr_fallback (const char *s)
{
#if defined(HAVE_QT)
  return tl::to_string (QObject::tr (s));
#else
  //  TODO: this is a fallback implementation without translation
  return std::string (s);
#endif
}

}

