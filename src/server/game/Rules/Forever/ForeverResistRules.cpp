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

#include "ForeverResistRules.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "Util.h"
#include <algorithm>
#include <cmath>

namespace Trinity::Rules
{
    // vanilla: SPELL_ATTR_EX3_ALWAYS_HIT spells never miss (they are not subject to the 1% minimum miss)
    bool ForeverResistRules::AlwaysHitSpellsNeverMiss() const
    {
        return true;
    }

    // Classic 1.60 (vanilla, VMaNGOS SpellCaster::MagicSpellHitChance): 96% against the same level, -1% per level up to +2,
    // then -11% per level against creatures (-7% against players): 96 / 95 / 94 / 83 / 72; never below 22%
    float ForeverResistRules::BaseSpellHitChance(int32 levelDiff, bool victimIsPlayer) const
    {
        int32 lchance = victimIsPlayer ? 7 : 11;
        float modHitChance;
        if (levelDiff < 3)
            modHitChance = float(96 - levelDiff);
        else
            modHitChance = float(94 - (levelDiff - 2) * lchance);
        if (modHitChance < 22.0f)
            modHitChance = 22.0f;
        return modHitChance;
    }

    // Classic 1.60 (vanilla, VMaNGOS MagicSpellHitChance): binary spells are fully resisted with the target's average resist
    // chance for their school (no partial resists for them, Unit::CalcSpellResistedDamage)
    bool ForeverResistRules::BinarySpellsResistInHitRoll() const
    {
        return true;
    }

    // vanilla: always at least 1% hit and at least 1% miss
    float ForeverResistRules::ClampSpellHitChance(float hitChance) const
    {
        RoundToInterval(hitChance, 1.0f, 99.0f);
        return hitChance;
    }

    // SPELL_AURA_ALLOW_BLOCKING_SPELLS (Classic 1.60 Shieldsworn 1328551: "allowing you to Block spells")
    bool ForeverResistRules::AuraAllowsBlockingSpells() const
    {
        return true;
    }

    float ForeverResistRules::SignedAverageResist(WorldObject const* caster, SpellSchoolMask schoolMask, Unit const& victim, SpellInfo const* spellInfo) const
    {
        // holy resistance exists in pve and comes from level difference, ignore template values
        if (schoolMask & SPELL_SCHOOL_MASK_HOLY)
            return 0.0f;

        // Chaos Bolt exception, ignore all target resistances (unknown attribute?)
        if (spellInfo && spellInfo->SpellFamilyName == SPELLFAMILY_WARLOCK && spellInfo->Id == 116858)
            return 0.0f;

        // Classic 1.60 (WoW Forever): the target's own resistance stops at 0, so a debuff that lowers it below 0 adds nothing; the caster's
        // Spell Piercing is taken off after that and may take the total below 0 (wowsims/forever, MIT, sim/core/spell_resistances.go).
        float victimResistance = std::max(float(victim.GetResistance(schoolMask)), 0.0f);

        // Classic 1.60: the caller (CalcSpellResistedDamage) wants the average resisted fraction, retail returns the raw resistance
        // (creatures have none there): with 1 point of resistance every spell was fully resisted. WoW Forever formula: resistance
        // / (|resistance| + 8 * caster level + 19), fitted to Forever logs at levels 20 to 50 (Spell Piercing bonus rates and mobs casting at
        // players of known resistance; wowsims/forever, MIT, docs/evidence EV-0091). Vanilla's resistance * 0.75 / (5 * caster level) gave
        // 75% at 315 resistance against a level 63 caster where Forever gives about 38%. The 75% cap stays as a guard only (it needs about
        // three times the constant). Creatures above the caster's level resist 8 more per level (not binary spells),
        // scaled by caster level / 63 and rounded down as in VMaNGOS (SpellCaster::GetSpellResistChance). Unscaled, a level 1 caster
        // lost 75% of every spell on a level 2 creature (8 * 0.75 / 5 = 1.2).
        uint32 casterLevel = 1;
        if (caster && caster->ToUnit())
        {
            casterLevel = std::max<uint32>(caster->ToUnit()->GetLevelForTarget(&victim), 1);
            int32 levelDiff = int32(victim.GetLevelForTarget(caster)) - int32(casterLevel);
            if (levelDiff > 0 && victim.GetTypeId() == TYPEID_UNIT && !(spellInfo && spellInfo->HasAttribute(SPELL_ATTR0_CU_BINARY_SPELL)))
                victimResistance += float(int32(8.0f * levelDiff * casterLevel / 63.0f));
        }

        if (caster)
        {
            // pets inherit 100% of masters penetration
            if (Player const* player = caster->GetSpellModOwner())
            {
                victimResistance += float(player->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, schoolMask));
                // Classic 1.60 (WoW Forever): a totem's attacks take none of the shaman's Spell Piercing (wowsims/forever, MIT, EV-0142: Magma
                // Totem 186 of 26,257 hits with a bonus against 3,042 expected, Searing Totem 3 of 3,160 against 334)
                Unit const* unitCaster = caster->ToUnit();
                if (!unitCaster || !unitCaster->IsTotem())
                {
                    victimResistance -= float(player->GetSpellPenetrationItemMod());
                    victimResistance -= float(player->GetClassicSpellPenetration(schoolMask));
                }
            }
            else if (Unit const* unitCaster = caster->ToUnit())
                victimResistance += float(unitCaster->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_TARGET_RESISTANCE, schoolMask));
        }

        return std::min(victimResistance / (std::fabs(victimResistance) + 8.0f * casterLevel + 19.0f), 0.75f);
    }

    // Classic 1.60 (WoW Forever): a binary spell's hit roll took its whole resist, so a hit or tick of one that lands takes no partial resist
    // (EV-0142: 0 partial resists on the live realms' binary hits and ticks against hundreds expected)
    bool ForeverResistRules::TakesPartialResist(SpellInfo const* spellInfo, ClassicResistRoll resistRoll) const
    {
        if (resistRoll == ClassicResistRoll::Binary)
            return false;
        return !(resistRoll == ClassicResistRoll::Spell && spellInfo && spellInfo->HasAttribute(SPELL_ATTR0_CU_BINARY_SPELL));
    }

    // Classic 1.60 (WoW Forever): a periodic tick, a channel's included, meets a tenth of the target's resistance share, where a direct hit
    // meets all of it; a hit or tick at a tenth takes no Spell Piercing bonus. Shadow Word: Pain, Corruption, Flame Shock, Drain Life and Wrack
    // ticks resist at a tenth (Drain Life 23 of 79 ticks with a partial against 25.3 at a tenth and 79 at the full share). Devouring Plague's,
    // Pyroblast's and Starshards' ticks meet the full share (Devouring Plague 262 of 262, Starshards 232 of 237 against 64.2 at a tenth), and
    // no row field tells them apart, so they are named here; Flamestrike's ground ticks are hits at a tenth (ClassicResistRoll::TenthShare).
    // Arcane Missiles' missiles are hits and meet the full share (wowsims/forever, MIT, sim/core/spell_resistances.go, docs/evidence EV-0092
    // and EV-0142).
    float ForeverResistRules::ResistShare(SpellInfo const* spellInfo, bool periodicTick, ClassicResistRoll resistRoll) const
    {
        if (resistRoll == ClassicResistRoll::TenthShare)
            return 0.1f;

        if (!periodicTick || !spellInfo)
            return 1.0f;

        switch (spellInfo->Id)
        {
            case 2944: case 19276: case 19277: case 19278: case 19279: case 19280:          // Devouring Plague
            case 11366: case 12505: case 12522: case 12523: case 12524: case 12525: case 12526: case 18809: // Pyroblast
            case 10797: case 19296: case 19299: case 19302: case 19303: case 19304: case 19305: // Starshards
                return 1.0f;
            default:
                return 0.1f;
        }
    }

    // Classic 1.60 (WoW Forever): a partial resist never takes more than 75% of a hit; the roll's 80, 90 and 100% steps land on 75%, so a
    // damage spell is never resisted whole by this roll (EV-0142: no live-realm hit lost more than 75%, 61 lost exactly 75%)
    float ForeverResistRules::ResistedDamage(uint32 damage, uint32 tenths) const
    {
        return damage * std::min(tenths / 10.f, 0.75f);
    }

    // Classic 1.60 (WoW Forever): Spell Piercing past the target's resistance adds damage on hits and ticks at the full share
    // (Unit::CalcSpellPiercingBonusDamage)
    bool ForeverResistRules::NegativeResistAddsDamage() const
    {
        return true;
    }

    namespace
    {
        // Classic 1.60 (WoW Forever, hotfix 114309 of 20 Nov 2026): the binary spells whose ticks take the Spell Piercing bonus, Mind Flay
        // and Insect Swarm (wowsims/forever, MIT, docs/evidence EV-0142: Mind Flay 483 of 5,398 ticks with a bonus against 388 expected,
        // Insect Swarm 1,089 of 9,240 against 1,051). The other binary ticks (Hurricane, Entangling Roots, Curse of Agony, Immolate's) take none.
        bool IsPiercedBinaryTick(SpellInfo const* spellInfo)
        {
            if (!spellInfo)
                return false;

            switch (spellInfo->Id)
            {
                case 15407: case 17311: case 17312: case 17313: case 17314: case 18807: // Mind Flay
                case 5570: case 24974: case 24975: case 24976: case 24977:               // Insect Swarm
                    return true;
                default:
                    return false;
            }
        }
    }

    // Classic 1.60 (WoW Forever): a tick at a tenth of the share (ResistShare) takes no Spell Piercing bonus (Shadow Word: Pain 0 of 515 at
    // 8 piercing, Flamestrike's ground ticks 0 of 4,177), while Fire Blast, Blizzard's ticks and Devouring Plague's, Pyroblast's and
    // Starshards' ticks take it in full (EV-0092, EV-0142). Since hotfix 114309 (20 Nov 2026, build 71037) a binary hit that lands takes it
    // at the full share too, still with no partial resist (EV-0142: Frostbolt 1,863 of 6,276 hits against 1,802 expected, Cone of Cold
    // 1,111 of 4,675, Arcane Wrath 898 of 3,385), and so do Mind Flay's and Insect Swarm's ticks; Hurricane's ticks
    // (ClassicResistRoll::Binary) and the other binary ticks take none. Credit: Everlake (buildthehomelab, GPL-3) ported it first.
    bool ForeverResistRules::TakesPiercingBonus(SpellInfo const* spellInfo, bool periodicTick, ClassicResistRoll resistRoll) const
    {
        if (resistRoll == ClassicResistRoll::Binary)
            return false;

        if (!TakesPartialResist(spellInfo, resistRoll))
            return !periodicTick || IsPiercedBinaryTick(spellInfo);

        return ResistShare(spellInfo, periodicTick, resistRoll) >= 1.0f;
    }
}
