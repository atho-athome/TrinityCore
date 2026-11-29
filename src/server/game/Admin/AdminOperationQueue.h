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

#ifndef TRINITYCORE_ADMIN_OPERATION_QUEUE_H
#define TRINITYCORE_ADMIN_OPERATION_QUEUE_H

#include <mutex>
#include <utility>
#include <vector>

namespace Trinity::Admin
{
template <typename T>
class OperationQueue
{
public:
    void Open()
    {
        std::lock_guard lock(_lock);
        _open = true;
    }

    bool Push(T item)
    {
        std::lock_guard lock(_lock);
        if (!_open)
            return false;

        _items.push_back(std::move(item));
        return true;
    }

    std::vector<T> Take()
    {
        std::lock_guard lock(_lock);
        return std::exchange(_items, {});
    }

    std::vector<T> Close()
    {
        std::lock_guard lock(_lock);
        _open = false;
        return std::exchange(_items, {});
    }

private:
    std::mutex _lock;
    std::vector<T> _items;
    bool _open = false;
};
}

#endif
