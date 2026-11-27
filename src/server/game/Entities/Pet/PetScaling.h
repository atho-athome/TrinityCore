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

#ifndef TRINITYCORE_PET_SCALING_H
#define TRINITYCORE_PET_SCALING_H

#include "DB2Structure.h"

namespace PetScaling
{
    /// overWholeRange false: upstream's formula, the level past MinScaleLevel divided by MaxScaleLevel instead of the level range
    inline float FamilyScale(CreatureFamilyEntry const& family, uint8 level, bool overWholeRange = true)
    {
        if (level >= family.MaxScaleLevel)
            return family.MaxScale;
        if (level <= family.MinScaleLevel)
            return family.MinScale;

        if (!overWholeRange)
            return family.MinScale + float(level - family.MinScaleLevel) / family.MaxScaleLevel * (family.MaxScale - family.MinScale);

        return family.MinScale + float(level - family.MinScaleLevel) / (family.MaxScaleLevel - family.MinScaleLevel) * (family.MaxScale - family.MinScale);
    }
}

#endif
