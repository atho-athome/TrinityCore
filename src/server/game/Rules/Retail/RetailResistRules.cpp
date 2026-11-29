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

#include "RetailResistRules.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "Util.h"
#include <algorithm>

namespace Trinity::Rules
{
    bool RetailResistRules::AlwaysHitSpellsNeverMiss() const
    {
        return false;
    }

    float RetailResistRules::BaseSpellHitChance(int32 levelDiff, bool victimIsPlayer) const
    {
        // PvP - PvE spell misschances per leveldif > 2
        int32 lchance = victimIsPlayer ? 7 : 11;
        int32 levelBasedHitDiff = levelDiff;

        // Base hit chance from attacker and victim levels
        float modHitChance = 100;
        if (levelBasedHitDiff >= 0)
        {
            if (!victimIsPlayer)
            {
                modHitChance = 94 - 3 * std::min(levelBasedHitDiff, 3);
                levelBasedHitDiff -= 3;
            }
            else
            {
                modHitChance = 96 - std::min(levelBasedHitDiff, 2);
                levelBasedHitDiff -= 2;
            }
            if (levelBasedHitDiff > 0)
                modHitChance -= lchance * std::min(levelBasedHitDiff, 7);
        }
        else
            modHitChance = 97 - levelBasedHitDiff;

        return modHitChance;
    }

    bool RetailResistRules::BinarySpellsResistInHitRoll() const
    {
        return false;
    }

    float RetailResistRules::ClampSpellHitChance(float hitChance) const
    {
        RoundToInterval(hitChance, 0.0f, 100.0f);
        return hitChance;
    }

    // upstream: SPELL_AURA_ALLOW_BLOCKING_SPELLS is not implemented
    bool RetailResistRules::AuraAllowsBlockingSpells() const
    {
        return false;
    }

    // upstream returns the raw resistance, never below 0 (so the partial resist roll treats any resistance as large)
    float RetailResistRules::SignedAverageResist(WorldObject const* caster, SpellSchoolMask schoolMask, Unit const& victim, SpellInfo const* spellInfo) const
    {
        float victimResistance = float(victim.GetResistance(schoolMask));
        if (caster)
        {
            // pets inherit 100% of masters penetration
            if (Player const* player = caster->GetSpellModOwner())
            {
                victimResistance += float(player->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, schoolMask));
                victimResistance -= float(player->GetSpellPenetrationItemMod());
            }
            else if (Unit const* unitCaster = caster->ToUnit())
                victimResistance += float(unitCaster->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, schoolMask));
        }

        // holy resistance exists in pve and comes from level difference, ignore template values
        if (schoolMask & SPELL_SCHOOL_MASK_HOLY)
            victimResistance = 0.0f;

        // Chaos Bolt exception, ignore all target resistances (unknown attribute?)
        if (spellInfo && spellInfo->SpellFamilyName == SPELLFAMILY_WARLOCK && spellInfo->Id == 116858)
            victimResistance = 0.0f;

        victimResistance = std::max(victimResistance, 0.0f);

        return victimResistance;
    }

    bool RetailResistRules::TakesPartialResist(SpellInfo const* /*spellInfo*/, ClassicResistRoll /*resistRoll*/) const
    {
        return true;
    }

    float RetailResistRules::ResistShare(SpellInfo const* /*spellInfo*/, bool /*periodicTick*/, ClassicResistRoll /*resistRoll*/) const
    {
        return 1.0f;
    }

    float RetailResistRules::ResistedDamage(uint32 damage, uint32 tenths) const
    {
        return damage * tenths / 10.f;
    }

    bool RetailResistRules::NegativeResistAddsDamage() const
    {
        return false;
    }

    bool RetailResistRules::TakesPiercingBonus(SpellInfo const* /*spellInfo*/, bool /*periodicTick*/, ClassicResistRoll /*resistRoll*/) const
    {
        return false;
    }
}
