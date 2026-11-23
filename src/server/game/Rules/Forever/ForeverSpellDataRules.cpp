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

#include "ForeverSpellDataRules.h"
#include "ClassicOpcodes.h"
#include "Object.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <cmath>

namespace Trinity::Rules
{
    bool ForeverSpellDataRules::ClassicSpellData() const
    {
        return true;
    }

    bool ForeverSpellDataRules::ClassicDiminishing() const
    {
        return true;
    }

    // Classic 1.60: spells of players and of what they control (pets, totems, traps) use their base points as flat values.
    // So do the legacy creature spells: SpellEffect.db2 still carries their vanilla flat values (Molten Giant Smash 18944:
    // 900 +-20%), reading them as a percentage of the expected creature spell damage made them hit for many times that.
    // Only the spells new to Forever carry percentages (Living Storm Shock 1259652: 10 -> 16..18), all in the modern id range.
    static constexpr uint32 CLASSIC_FIRST_SCALED_SPELL_ID = 1000000;

    bool ForeverSpellDataRules::UsesFlatBasePoints(SpellInfo const& spellInfo, SpellEffectInfo const& effectInfo, WorldObject const* caster) const
    {
        if (caster && caster->GetAffectingPlayer())
            return true;

        // Mana amounts are flat in the Forever data, new spells too: Debilitate 1240750 burns 200 mana and deals twice that, Drain
        // Mana 1216501 takes 200, Arcane Megabomb 1213924 and EZ-Thro Mana Bomb 1269337 burn 1300 and 900, Mana Infusion 1219506
        // gives 6000. Read as a percentage of the expected player mana, Debilitate burnt 4330 at level 31 and hit for up to 8660,
        // many times a player's health (cod_full af53: one cast killed a level 33 priest for 7197).
        if (effectInfo.GetScalingExpectedStat() == ExpectedStatType::PlayerMana)
            return true;

        // Some legacy creature spells were re-tuned to percentages in the Forever data: Vile Familiar Fireball 11921 carries
        // 327.43 (~7 damage at level 4) and hit level 3 players for 300+ as a flat value. Vanilla flat values are whole numbers.
        if (effectInfo.BasePoints != std::trunc(effectInfo.BasePoints))
            return false;

        // a Forever copy of a legacy spell carries the legacy spell's numbers (SpellMgr::LoadClassicCreatureSpellTwins)
        return sSpellMgr->GetClassicValueSpellId(spellInfo.Id) < CLASSIC_FIRST_SCALED_SPELL_ID;
    }

    bool ForeverSpellDataRules::GameObjectSpellsUseOwnerLevel() const
    {
        // Classic 1.60 (vanilla): spells cast by a player's object (hunter traps: Explosive Trap, Immolation Trap) scale with the
        // owner's level
        return true;
    }

    bool ForeverSpellDataRules::AddsRangedSlotCastTime() const
    {
        // Classic 1.60: ranged-slot spells with a cast time keep the extra half second the fork had (upstream removed it in 8b54039f30)
        return ClassicOpcodes::IsClassicClient();
    }

    bool ForeverSpellDataRules::TraitAchievementsAccountWide() const
    {
        // Classic 1.60: a Legacy Points challenge counts when any character of the account did it
        return true;
    }

    bool ForeverSpellDataRules::CapsTraitCurrencyAtSourcedMax() const
    {
        // the account earns more Legacy Points (4225) than can be spent, and the client's own count of the points stops at it too
        return true;
    }
}
