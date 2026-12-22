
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


#include "tlPointerToId.h"
#include "tlUnitTest.h"

#include <memory>

namespace
{

TEST(basic)
{
  tl::pointer_to_id<std::string> s2id;

  EXPECT_EQ (s2id.to_id (0), size_t (0));
  EXPECT_EQ (s2id.from_id (0), (std::string *) 0);
  EXPECT_EQ (s2id.from_id (size_t (1)), (std::string *) 0);

  std::unique_ptr<std::string> s1 (new std::string ("S1"));
  std::unique_ptr<std::string> s2 (new std::string ("S2"));

  EXPECT_EQ (s2id.to_id (s1.get ()), size_t (1));
  EXPECT_EQ (s2id.to_id (s2.get ()), size_t (2));
  EXPECT_EQ (s2id.to_id (s1.get ()), size_t (1));
  EXPECT_EQ (s2id.to_id (s2.get ()), size_t (2));

  std::string *p;
  p = s2id.from_id (size_t (1));
  tl_assert (p != 0);
  EXPECT_EQ (*p, "S1");
  p = s2id.from_id (size_t (2));
  tl_assert (p != 0);
  EXPECT_EQ (*p, "S2");
  p = s2id.from_id (size_t (3));
  EXPECT_EQ (p == 0, true);

  *s1 = "S1B";
  p = s2id.from_id (size_t (1));
  tl_assert (p != 0);
  EXPECT_EQ (*p, "S1B");
}

TEST(insert)
{
  tl::pointer_to_id<std::string> s2id;

  EXPECT_EQ (s2id.insert (0).first, size_t (0));
  EXPECT_EQ (s2id.insert (0).second, false);
  EXPECT_EQ (s2id.insert (0).first, size_t (0));
  EXPECT_EQ (s2id.insert (0).second, false);

  std::unique_ptr<std::string> s1 (new std::string ("S1"));
  std::unique_ptr<std::string> s2 (new std::string ("S2"));

  auto x = s2id.insert (s1.get ());
  EXPECT_EQ (x.first, size_t (1));
  EXPECT_EQ (x.second, true);
  x = s2id.insert (s2.get ());
  EXPECT_EQ (x.first, size_t (2));
  EXPECT_EQ (x.second, true);
  x = s2id.insert (s1.get ());
  EXPECT_EQ (x.first, size_t (1));
  EXPECT_EQ (x.second, false);
  x = s2id.insert (s2.get ());
  EXPECT_EQ (x.first, size_t (2));
  EXPECT_EQ (x.second, false);

  std::string *p;
  p = s2id.from_id (size_t (1));
  tl_assert (p != 0);
  EXPECT_EQ (*p, "S1");
  p = s2id.from_id (size_t (2));
  tl_assert (p != 0);
  EXPECT_EQ (*p, "S2");
}

}

