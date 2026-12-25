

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

#ifndef HDR_tlSequentialSet
#define HDR_tlSequentialSet

#include "tlCommon.h"

#include <vector>
#include <set>
#include <map>
#include <cstdint>

namespace tl
{

/**
 *  @brief A set that maintains the original insertion order
 *
 *  This container behaves similar to std::set, but keeps the
 *  objects in the order they were inserted the first time.
 *  It is useful for objects whose value is arbitrary (e.g.
 *  pointers), but we want to keep them in a set with
 *  a defined order.
 *
 *  A similar object is tl::pointer_to_id, but the purpose
 *  of the latter is to represent pointers by deterministic
 *  integer IDs.
 */
template <class T>
class sequential_set
{
public:
  typedef std::vector<T> container;
  typedef typename container::const_iterator const_iterator;

  sequential_set ()
  {
    //  .. nothing yet ..
  }

  sequential_set (const sequential_set<T> &other)
    : m_objects (other.m_objects), m_positions (other.m_positions)
  {
    //  .. nothing yet ..
  }

  sequential_set (sequential_set<T> &&other) noexcept
    : m_objects (std::move (other.m_objects)), m_positions (std::move (other.m_positions))
  {
    //  .. nothing yet ..
  }

  void operator= (const sequential_set<T> &other)
  {
    m_objects = other.m_objects;
    m_positions = other.m_positions;
  }

  void operator= (sequential_set<T> &&other) noexcept
  {
    m_objects = std::move (other.m_objects);
    m_positions = std::move (other.m_positions);
  }

  bool operator== (const sequential_set<T> &other) const
  {
    return m_objects == other.m_objects;
  }

  bool operator!= (const sequential_set<T> &other) const
  {
    return m_objects != other.m_objects;
  }

  /**
   *  @brief Inserts the given element into the set
   *  If the element is already part of the set, it does nothing.
   *  Otherwise it will append the delement at the end of the list.
   *  @return true, if the element was inserted.
   */
  bool insert (const T &o)
  {
    if (m_positions.insert (std::make_pair (o, m_objects.size ())).second) {
      m_objects.push_back (o);
      return true;
    } else {
      return false;
    }
  }

  /**
   *  @brief Gets an interator pointing to the element with the given key
   *  @return An iterator to the element if the given key is present, end() otherwise
   */
  const_iterator find (const T &o) const
  {
    auto i = m_positions.find (o);
    if (i != m_positions.end ()) {
      return begin () + i->second;
    } else {
      return end ();
    }
  }

  /**
   *  @brief Erases the given element from the set
   *  This will change the indexes of all following elements.
   *  Caution: this operation is O(n).
   */
  void erase (const T &o)
  {
    auto i = m_positions.find (o);
    if (i != m_positions.end ()) {
      size_t n = i->second;
      m_objects.erase (m_objects.begin () + n);
      for (auto j = m_positions.begin (); j != m_positions.end (); ++j) {
        if (j->second > n) {
          j->second--;
        }
      }
      m_positions.erase (i);
    }
  }

  /**
   *  @brief Gets a value indicating whether the given object is element of the set
   */
  bool contains (const T &o) const
  {
    return m_positions.find (o) != m_positions.end ();
  }

  /**
   *  @brief Gets the index of the given element
   *  @return The index of the element in the ordered list or size() if not found
   */
  size_t index_of (const T &o) const
  {
    auto i = m_positions.find (o);
    return i == m_positions.end () ? size () : i->second;
  }

  const_iterator begin () const
  {
    return m_objects.begin ();
  }

  const_iterator end () const
  {
    return m_objects.end ();
  }

  /**
   *  @brief Gets the size of the set
   */
  size_t size () const
  {
    return m_objects.size ();
  }

  /**
   *  @brief Gets a value indicating whether the set is empty
   */
  bool empty () const
  {
    return m_objects.empty ();
  }

  /**
   *  @brief Clears the set
   */
  void clear ()
  {
    m_positions.clear ();
    m_objects.clear ();
  }

public:
  container m_objects;
  std::map<T, size_t> m_positions;
};

/**
 *  @brief A map that maintains the original insertion order
 *
 *  This container behaves similar to std::map, but keeps the
 *  objects in the order they were inserted the first time.
 *  It is useful for objects whose value is arbitrary (e.g.
 *  pointers), but we want to keep them in a set with
 *  a defined order.
 */
template <class T, class V>
class sequential_map
{
public:
  typedef std::vector<std::pair<T, V> > container;
  typedef typename container::const_iterator const_iterator;
  typedef typename container::iterator iterator;
  typedef T key_type;
  typedef V value_type;

  sequential_map ()
  {
    //  .. nothing yet ..
  }

  sequential_map (const sequential_map<T, V> &other)
    : m_objects (other.m_objects), m_positions (other.m_positions)
  {
    //  .. nothing yet ..
  }

  sequential_map (sequential_map<T, V> &&other) noexcept
    : m_objects (std::move (other.m_objects)), m_positions (std::move (other.m_positions))
  {
    //  .. nothing yet ..
  }

  void operator= (const sequential_map<T, V> &other)
  {
    m_objects = other.m_objects;
    m_positions = other.m_positions;
  }

  void operator= (sequential_map<T, V> &&other) noexcept
  {
    m_objects = std::move (other.m_objects);
    m_positions = std::move (other.m_positions);
  }

  bool operator== (const sequential_map<T, V> &other) const
  {
    return m_objects == other.m_objects;
  }

  bool operator!= (const sequential_map<T, V> &other) const
  {
    return m_objects != other.m_objects;
  }

  /**
   *  @brief Inserts the given element into the map
   *  If the element is already part of the set, it does nothing.
   *  Otherwise it will append the delement at the end of the list.
   *  @return true, if the element was inserted.
   */
  bool insert (const std::pair<T, V> &o)
  {
    if (m_positions.insert (std::make_pair (o.first, m_objects.size ())).second) {
      m_objects.push_back (o);
      return true;
    } else {
      return false;
    }
  }

  /**
   *  @brief Gets an interator pointing to the element with the given key
   *  @return An iterator to the element if the given key is present, end() otherwise
   */
  const_iterator find (const T &o) const
  {
    auto i = m_positions.find (o);
    if (i != m_positions.end ()) {
      return begin () + i->second;
    } else {
      return end ();
    }
  }

  /**
   *  @brief Gets an interator pointing to the element with the given key
   *  @return An iterator to the element if the given key is present, end() otherwise
   */
  iterator find (const T &o)
  {
    auto i = m_positions.find (o);
    if (i != m_positions.end ()) {
      return begin () + i->second;
    } else {
      return end ();
    }
  }

  /**
   *  @brief Erases the given element from the map
   *  This will change the indexes of all following elements.
   *  Caution: this operation is O(n).
   */
  void erase (const T &o)
  {
    auto i = m_positions.find (o);
    if (i != m_positions.end ()) {
      size_t n = i->second;
      m_objects.erase (m_objects.begin () + n);
      for (auto j = m_positions.begin (); j != m_positions.end (); ++j) {
        if (j->second > n) {
          j->second--;
        }
      }
      m_positions.erase (i);
    }
  }

  /**
   *  @brief Index operator
   */
  const V &operator[] (const T &o) const
  {
    auto ii = m_positions.insert (std::make_pair (o, m_objects.size ()));
    if (ii.second) {
      m_objects.push_back (std::make_pair (o, V ()));
    }
    return m_objects [ii.first->second].second;
  }

  /**
   *  @brief Index operator
   */
  V &operator[] (const T &o)
  {
    auto ii = m_positions.insert (std::make_pair (o, m_objects.size ()));
    if (ii.second) {
      m_objects.push_back (std::make_pair (o, V ()));
    }
    return m_objects [ii.first->second].second;
  }

  /**
   *  @brief Gets a value indicating whether the given object is element of the set
   */
  bool contains (const T &o) const
  {
    return m_positions.find (o) != m_positions.end ();
  }

  /**
   *  @brief Gets the index of the given element
   *  @return The index of the element in the ordered list or size() if not found
   */
  size_t index_of (const T &o) const
  {
    auto i = m_positions.find (o);
    return i == m_positions.end () ? size () : i->second;
  }

  const_iterator begin () const
  {
    return m_objects.begin ();
  }

  const_iterator end () const
  {
    return m_objects.end ();
  }

  iterator begin ()
  {
    return m_objects.begin ();
  }

  iterator end ()
  {
    return m_objects.end ();
  }

  /**
   *  @brief Gets the size of the map
   */
  size_t size () const
  {
    return m_objects.size ();
  }

  /**
   *  @brief Gets a value indicating whether the map is empty
   */
  bool empty () const
  {
    return m_objects.empty ();
  }

  /**
   *  @brief Clears the map
   */
  void clear ()
  {
    m_positions.clear ();
    m_objects.clear ();
  }

public:
  container m_objects;
  std::map<T, size_t> m_positions;
};

}

#endif
