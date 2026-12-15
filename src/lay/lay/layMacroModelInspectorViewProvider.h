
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


#ifndef HDR_layMacroModelInspectorViewProvider
#define HDR_layMacroModelInspectorViewProvider

#include "layCommon.h"

class QWidget;

namespace gsi
{
  class ClassBase;
}

namespace lay
{

/**
 *  @brief A provider for specialized views of objects in the macro debugger's variable view
 *
 *  Inspector view providers are registered statically through
 *  tl::RegisteredClass<lay::MacroModelInspectorViewProvider>. If a variable
 *  holds an object of a class accepted by a provider, the variable view offers
 *  a "..." button which shows the object through that provider.
 */
class LAY_PUBLIC MacroModelInspectorViewProvider
{
public:
  /**
   *  @brief Constructor
   */
  MacroModelInspectorViewProvider ();

  /**
   *  @brief Destructor
   */
  virtual ~MacroModelInspectorViewProvider ();

  /**
   *  @brief Returns true, if the provider can show objects of the given class
   */
  virtual bool accepts (const gsi::ClassBase *cls) const = 0;

  /**
   *  @brief Shows the given object in a modal view
   *
   *  This method returns when the user closes the view.
   *
   *  @param value The pointer to the object to show
   *  @param cls The class of the object
   *  @param parent The parent widget for the modal view
   */
  virtual void show (void *value, const gsi::ClassBase *cls, QWidget *parent) const = 0;

  /**
   *  @brief Finds the first registered provider accepting the given class
   *
   *  Returns 0 if no provider accepts the class or cls is 0.
   */
  static const MacroModelInspectorViewProvider *find (const gsi::ClassBase *cls);
};

}

#endif

