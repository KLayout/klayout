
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


#include "tlSequentialSet.h"
#include "tlUnitTest.h"

namespace
{

TEST(basic_set)
{
  tl::sequential_set<int> sqs;
  EXPECT_EQ (sqs.empty (), true);
  EXPECT_EQ (sqs.size (), size_t (0));

  EXPECT_EQ (sqs.contains (2), false);
  EXPECT_EQ (sqs.contains (5), false);

  EXPECT_EQ (sqs.insert (5), true);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  EXPECT_EQ (sqs.contains (2), false);
  EXPECT_EQ (sqs.contains (5), true);

  EXPECT_EQ (sqs.insert (2), true);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (2));
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs.contains (5), true);
  EXPECT_EQ (sqs.find (5) != sqs.end (), true);
  EXPECT_EQ (sqs.contains (0), false);
  EXPECT_EQ (sqs.find (0) != sqs.end (), false);

  std::vector<int> v;
  v = std::vector<int> (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 2);
  EXPECT_EQ (v[0], 5);
  EXPECT_EQ (v[1], 2);

  EXPECT_EQ (sqs.index_of (5), size_t (0));
  EXPECT_EQ (sqs.index_of (2), size_t (1));
  EXPECT_EQ (sqs.index_of (0), size_t (2));

  //  inserting the elements again does not change the order
  EXPECT_EQ (sqs.insert (2), false);
  EXPECT_EQ (sqs.insert (5), false);

  v = std::vector<int> (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 2);
  EXPECT_EQ (v[0], 5);
  EXPECT_EQ (v[1], 2);

  EXPECT_EQ (sqs.index_of (5), size_t (0));
  EXPECT_EQ (sqs.index_of (2), size_t (1));
  EXPECT_EQ (sqs.index_of (0), size_t (2));

  tl::sequential_set<int> sqs2;
  EXPECT_EQ (sqs2 == sqs, false);
  EXPECT_EQ (sqs2 != sqs, true);
  sqs2 = sqs;
  EXPECT_EQ (sqs2.size (), size_t (2));
  EXPECT_EQ (sqs2 == sqs, true);
  EXPECT_EQ (sqs2 != sqs, false);

  tl::sequential_set<int> sqs3 (std::move (sqs2));
  EXPECT_EQ (sqs2.size (), size_t (0));
  EXPECT_EQ (sqs3.size (), size_t (2));
  EXPECT_EQ (sqs3 == sqs, true);
  EXPECT_EQ (sqs3 != sqs, false);

  sqs3.clear ();
  EXPECT_EQ (sqs3.size (), size_t (0));
  EXPECT_EQ (sqs3.empty (), true);

  sqs.erase (5);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs.index_of (2), size_t (0));
  EXPECT_EQ (sqs.contains (5), false);
  v = std::vector<int> (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 1);
  EXPECT_EQ (v[0], 2);

  sqs.erase (0);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs.index_of (2), size_t (0));
  EXPECT_EQ (sqs.contains (5), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  v = std::vector<int> (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 1);
  EXPECT_EQ (v[0], 2);

  sqs.erase (2);
  EXPECT_EQ (sqs.empty (), true);
  EXPECT_EQ (sqs.contains (2), false);
  EXPECT_EQ (sqs.contains (5), false);
  EXPECT_EQ (sqs.size (), size_t (0));
  v = std::vector<int> (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 0);
}

TEST(basic_map)
{
  tl::sequential_map<int, int> sqs;

  EXPECT_EQ (sqs.empty (), true);
  EXPECT_EQ (sqs.size (), size_t (0));

  EXPECT_EQ (sqs.contains (2), false);
  EXPECT_EQ (sqs.contains (5), false);

  EXPECT_EQ (sqs.insert (std::make_pair (5, -5)), true);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  EXPECT_EQ (sqs.contains (2), false);
  EXPECT_EQ (sqs.find (2) != sqs.end (), false);
  EXPECT_EQ (sqs.contains (5), true);
  EXPECT_EQ (sqs.find (5) != sqs.end (), true);
  EXPECT_EQ (sqs.find (5)->first, 5);
  EXPECT_EQ (sqs.find (5)->second, -5);

  EXPECT_EQ (sqs.insert (std::make_pair (2, -2)), true);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (2));
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs.contains (5), true);
  EXPECT_EQ (sqs.contains (0), false);

  EXPECT_EQ (sqs[2], -2);
  EXPECT_EQ (sqs[5], -5);
  sqs[5] = 42;
  EXPECT_EQ (sqs[5], 42);

  std::vector<std::pair<int, int> > v;
  v = std::vector<std::pair<int, int> > (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 2);
  EXPECT_EQ (v[0].first, 5);
  EXPECT_EQ (v[0].second, 42);
  EXPECT_EQ (v[1].first, 2);
  EXPECT_EQ (v[1].second, -2);

  EXPECT_EQ (sqs.index_of (5), size_t (0));
  EXPECT_EQ (sqs.index_of (2), size_t (1));
  EXPECT_EQ (sqs.index_of (0), size_t (2));

  //  inserting the elements again does not change the order
  EXPECT_EQ (sqs.insert (std::make_pair (2, 17)), false);
  EXPECT_EQ (sqs.insert (std::make_pair (5, 117)), false);
  EXPECT_EQ (sqs[2], -2);
  EXPECT_EQ (sqs[5], 42);

  v = std::vector<std::pair<int, int> > (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 2);
  EXPECT_EQ (v[0].first, 5);
  EXPECT_EQ (v[0].second, 42);
  EXPECT_EQ (v[1].first, 2);
  EXPECT_EQ (v[1].second, -2);

  EXPECT_EQ (sqs.index_of (5), size_t (0));
  EXPECT_EQ (sqs.index_of (2), size_t (1));
  EXPECT_EQ (sqs.index_of (0), size_t (2));

  tl::sequential_map<int, int> sqs2;
  EXPECT_EQ (sqs2 == sqs, false);
  EXPECT_EQ (sqs2 != sqs, true);
  sqs2 = sqs;
  EXPECT_EQ (sqs2.size (), size_t (2));
  EXPECT_EQ (sqs2 == sqs, true);
  EXPECT_EQ (sqs2 != sqs, false);

  tl::sequential_map<int, int> sqs3 (std::move (sqs2));
  EXPECT_EQ (sqs2.size (), size_t (0));
  EXPECT_EQ (sqs3.size (), size_t (2));
  EXPECT_EQ (sqs3 == sqs, true);
  EXPECT_EQ (sqs3 != sqs, false);

  sqs.erase (5);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs.index_of (2), size_t (0));
  EXPECT_EQ (sqs.contains (5), false);
  v = std::vector<std::pair<int, int> > (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 1);
  EXPECT_EQ (v[0].first, 2);
  EXPECT_EQ (v[0].second, -2);
  EXPECT_EQ (sqs.find (5) != sqs.end (), false);
  EXPECT_EQ (sqs.find (2) != sqs.end (), true);
  EXPECT_EQ (sqs.find (2)->first, 2);
  EXPECT_EQ (sqs.find (2)->second, -2);

  sqs.erase (0);
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs.index_of (2), size_t (0));
  EXPECT_EQ (sqs.contains (5), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  v = std::vector<std::pair<int, int> > (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 1);
  EXPECT_EQ (v[0].first, 2);
  EXPECT_EQ (v[0].second, -2);

  sqs.erase (2);
  EXPECT_EQ (sqs.empty (), true);
  EXPECT_EQ (sqs.contains (2), false);
  EXPECT_EQ (sqs.contains (5), false);
  EXPECT_EQ (sqs.size (), size_t (0));
  v = std::vector<std::pair<int, int> > (sqs.begin (), sqs.end ());
  tl_assert (v.size () == 0);
}

TEST(basic_map2)
{
  tl::sequential_map<int, int> sqs;

  EXPECT_EQ (sqs.empty (), true);
  EXPECT_EQ (sqs.size (), size_t (0));

  sqs[2] = 17;
  EXPECT_EQ (sqs.empty (), false);
  EXPECT_EQ (sqs.size (), size_t (1));
  EXPECT_EQ (sqs.contains (2), true);
  EXPECT_EQ (sqs[2], 17);

  sqs[2] = 21;
  EXPECT_EQ (sqs[2], 21);

  sqs.clear ();
  EXPECT_EQ (sqs.contains (2), false);

  EXPECT_EQ (sqs.empty (), true);
  EXPECT_EQ (sqs.size (), size_t (0));
}

}

