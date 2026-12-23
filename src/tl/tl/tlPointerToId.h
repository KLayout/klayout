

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



#ifndef HDR_tlPointerToId
#define HDR_tlPointerToId

#include "tlCommon.h"

#include <vector>
#include <unordered_map>

namespace tl
{

/**
 *  @brief Converts a pointer to an integer Id back and forth
 *
 *  The purpose of this template is to supply reproducible
 *  Id instead of pointer values to store them as map keys
 *  for example.
 *
 *  The zero Id value is reserved for the null pointer.
 */
template <class T>
class pointer_to_id
{
public:
  typedef size_t id_type;

  /**
   *  @brief Constructor
   */
  pointer_to_id () : m_id (1) { }

  /**
   *  @brief Gets the Id for a pointer
   */
  id_type to_id (T *object)
  {
    if (object == 0) {
      return 0;
    } else {
      auto it = m_to_id.insert (std::make_pair (object, m_id));
      if (it.second) {
        m_objects.push_back (object);
        ++m_id;
      }
      return it.first->second;
    }
  }

  /**
   *  @brief Gets the Id and an information whether the Id was first inserted
   */
  std::pair<id_type, bool> insert (T *object)
  {
    if (object == 0) {
      return std::make_pair (size_t (0), false);
    } else {
      auto it = m_to_id.insert (std::make_pair (object, m_id));
      if (it.second) {
        m_objects.push_back (object);
        return std::make_pair (m_id++, true);
      } else {
        return std::make_pair (it.first->second, false);
      }
    }
  }

  /**
   *  @brief Gets the pointer for an Id
   *
   *  If the Id is zero or invalid, a null pointer is returned.
   */
  T *from_id (id_type id) const
  {
    if (id == 0 || id - 1 >= m_objects.size ()) {
      return 0;
    } else {
      return m_objects [id - 1];
    }
  }

private:
  id_type m_id;
  std::unordered_map<T *, id_type> m_to_id;
  std::vector<T *> m_objects;
};

}

#endif
