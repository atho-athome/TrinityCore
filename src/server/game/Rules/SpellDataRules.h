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

#ifndef TRINITYCORE_SPELL_DATA_RULES_H
#define TRINITYCORE_SPELL_DATA_RULES_H

#include "Define.h"

class SpellEffectInfo;
class SpellInfo;
class WorldObject;

namespace Trinity::Rules
{
    /// How spell data and spell values are derived from the client data: load time spell fixups, spell specifics, diminishing returns,
    /// base points, cast times and talent (trait) currencies.
    /// Implementations: Rules/Forever/ForeverSpellDataRules.cpp (Classic 1.60 rules) and Rules/Retail/RetailSpellDataRules.cpp (upstream rules).
    /// Methods are const and keep no state: they are called from every map thread. The ruleset is selected before game data is loaded,
    /// so load time checks may use them too.
    class TC_GAME_API SpellDataRules
    {
    public:
        virtual ~SpellDataRules() = default;

        // Spell data

        /// true: the Classic 1.60 spell data fixups apply. Classic spell ids, family flags and attributes are shared with the retail
        /// data, so every fixup keyed by them is gated here: SpellMgr spell info corrections, custom attributes (binary spells, behind the
        /// target), target caps, default proc entries, Forever copies of legacy spells, pet teach spells, and SpellInfo spell specifics,
        /// aura states, positivity, Auto Shot and the one tracking at a time rule; at runtime: auras 557 (ranged ammo haste) and 562 (flat
        /// damage split), the Legacy perks keyed by spell id (Player::GetClassicLegacyPerkAmount, Personal Banking, Reagent Economy, Second
        /// Chance, Talented) or by their aura types (386 / 656 rested experience, 388 taxi flight speed, 620 gold prices), the Forever
        /// loot spell refused without loot, dual spec 63644 / 63645, the campfire rest 1289723 and the sit emote sitting the player down,
        /// the one soul shard rule, the SPELL_ATTR15_UNK13 charge rule and channel triggered spells aimed at the channel target, the
        /// classic_* table loaders, and the spell effects 175, 189, 295, 329 and 360 the fork handles (IsClassicSpellEffectDisabled;
        /// upstream: EffectNULL)
        virtual bool ClassicSpellData() const = 0;
        /// true: diminishing returns groups and duration limits are vanilla's (VMaNGOS): a few explicit spells, everything else by mechanic,
        /// no PvP duration cap
        virtual bool ClassicDiminishing() const = 0;

        // Spell values

        /// true: the effect's base points are a flat value; false: a percentage of its expected stat (ExpectedStatType)
        virtual bool UsesFlatBasePoints(SpellInfo const& spellInfo, SpellEffectInfo const& effectInfo, WorldObject const* caster) const = 0;
        /// true: points per level of a spell cast by a game object (a hunter trap) scale with the level of the object's owner, and a
        /// game object summoned by SPELL_EFFECT_TRANS_DOOR takes its owner's level
        virtual bool GameObjectSpellsUseOwnerLevel() const = 0;
        /// true: a ranged slot spell with a cast time (not an auto repeat one) casts half a second longer
        virtual bool AddsRangedSlotCastTime() const = 0;

        // Talents (traits)

        /// true: a trait currency source or condition needing an achievement counts it when any character of the account has it
        virtual bool TraitAchievementsAccountWide() const = 0;
        /// true: a trait-sourced currency gives at most its SourcedMax, whatever was earned
        virtual bool CapsTraitCurrencyAtSourcedMax() const = 0;
    };
}

#endif // TRINITYCORE_SPELL_DATA_RULES_H
