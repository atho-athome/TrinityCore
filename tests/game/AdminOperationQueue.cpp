/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "tc_catch2.h"

#include "AdminOperationQueue.h"

using Trinity::Admin::OperationQueue;

TEST_CASE("An admin operation queue starts closed and takes nothing", "[admin]")
{
    OperationQueue<int> queue;

    CHECK_FALSE(queue.Push(1));
    CHECK(queue.Take().empty());
}

TEST_CASE("An open admin operation queue hands out what was pushed, once", "[admin]")
{
    OperationQueue<int> queue;
    queue.Open();

    CHECK(queue.Push(1));
    CHECK(queue.Push(2));

    CHECK(queue.Take() == std::vector<int>{ 1, 2 });
    CHECK(queue.Take().empty());
}

TEST_CASE("Closing an admin operation queue returns what is left and refuses later pushes", "[admin]")
{
    OperationQueue<int> queue;
    queue.Open();
    queue.Push(1);

    CHECK(queue.Close() == std::vector<int>{ 1 });

    CHECK_FALSE(queue.Push(2));
    CHECK(queue.Take().empty());
    CHECK(queue.Close().empty());
}
