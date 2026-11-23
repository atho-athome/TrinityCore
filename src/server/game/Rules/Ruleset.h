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

#ifndef TRINITYCORE_RULESET_H
#define TRINITYCORE_RULESET_H

#include "Define.h"
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

/// Game rules that differ between game variants (forever = Classic 1.60 rules, retail = upstream TrinityCore rules).
///
/// A ruleset is a set of rule groups (combat table, player stats, ...). Each group is an interface in this folder with one
/// implementation per variant in Rules/<Variant>/. Core code asks the active ruleset (sRuleset) instead of hard-coding one
/// variant's formula, so the other variant's code stays next to it and a server picks its variant with Game.Ruleset.
///
/// The active ruleset is chosen once at startup, before any game data is loaded, and never changes while the world runs,
/// so it can be read from every map thread without locking. Until then (and in unit tests) it is "forever".
namespace Trinity::Rules
{
    class CombatRules;
    class CreatureRules;
    class ItemRules;
    class MeleeRules;
    class ProgressionRules;
    class ResistRules;
    class SpellDataRules;
    class SpellMechanicsRules;
    class SpellRules;
    class StatRules;

    /// The client a ruleset's server talks to: opcode numbers, packet layouts, update fields and client data layouts
    enum class ClientProtocol : uint8
    {
        Classic,    // WoW Classic 1.60.1 (forever): the fork's opcode translation and Classic layouts
        Retail      // the retail client of upstream's build: upstream's opcodes and layouts, unchanged
    };

    class TC_GAME_API Ruleset
    {
    public:
        Ruleset(std::string name, std::unique_ptr<CombatRules> combat, std::unique_ptr<StatRules> stats, std::unique_ptr<SpellRules> spells,
            std::unique_ptr<ResistRules> resists, std::unique_ptr<SpellDataRules> spellData, std::unique_ptr<CreatureRules> creatures, std::unique_ptr<ItemRules> items,
            std::unique_ptr<SpellMechanicsRules> spellMechanics, std::unique_ptr<MeleeRules> melee, std::unique_ptr<ProgressionRules> progression,
            ClientProtocol clientProtocol = ClientProtocol::Classic);
        ~Ruleset();

        Ruleset(Ruleset const&) = delete;
        Ruleset& operator=(Ruleset const&) = delete;

        std::string_view GetName() const { return _name; }

        /// melee/spell attack table, avoidance, rage, armor
        CombatRules const& Combat() const { return *_combat; }
        /// player stats derived from attributes: crit, dodge, regen, attack power, health/mana from stats
        StatRules const& Stats() const { return *_stats; }
        /// spell damage/healing/absorb amounts: rounding, spell power coefficients, spell power from stats, spell crit size
        SpellRules const& Spells() const { return *_spells; }
        /// spell hit table and magic resistance: spell hit chance, average resist, partial resist roll
        ResistRules const& Resists() const { return *_resists; }
        /// spell data fixups and data-driven spell behaviour: classic spell/aura fixups, diminishing returns, flat base points, talents
        SpellDataRules const& SpellData() const { return *_spellData; }
        /// creatures and pets: respawn times, creature damage, pet stats and attack speed, hunter pet happiness and loyalty
        CreatureRules const& Creatures() const { return *_creatures; }
        /// items: weapon damage and extra item stats, item and enchantment procs, bags, sell price, auction deposit, disenchanting
        ItemRules const& Items() const { return *_items; }
        /// runtime spell behaviour: Auto Shot, pushback, global cooldown, power costs and combo points, temporary enchants, pets, procs
        SpellMechanicsRules const& SpellMechanics() const { return *_spellMechanics; }
        /// melee and physical combat: weapon damage, melee damage modifiers, weapon skill, reactive states, daze, extra attacks, movement speed
        MeleeRules const& Melee() const { return *_melee; }
        /// character progression: kill/quest XP, level health, talents, profession skill-ups, durability loss, honor, renown, legacy
        ProgressionRules const& Progression() const { return *_progression; }
        /// the client protocol (see ClassicOpcodes::IsClassicClient)
        ClientProtocol GetClientProtocol() const { return _clientProtocol; }

    private:
        std::string _name;
        std::unique_ptr<CombatRules> _combat;
        std::unique_ptr<StatRules> _stats;
        std::unique_ptr<SpellRules> _spells;
        std::unique_ptr<ResistRules> _resists;
        std::unique_ptr<SpellDataRules> _spellData;
        std::unique_ptr<CreatureRules> _creatures;
        std::unique_ptr<ItemRules> _items;
        std::unique_ptr<SpellMechanicsRules> _spellMechanics;
        std::unique_ptr<MeleeRules> _melee;
        std::unique_ptr<ProgressionRules> _progression;
        ClientProtocol _clientProtocol;
    };

    using RulesetFactory = std::function<std::unique_ptr<Ruleset>()>;

    /// Built-in rulesets
    inline constexpr std::string_view ForeverRulesetName = "forever";
    inline constexpr std::string_view RetailRulesetName = "retail";

    /// Adds a ruleset that Game.Ruleset can name (a module can add its own variant, or one that reuses some built-in groups).
    /// Returns false if the name is taken. Must happen before SelectRuleset.
    TC_GAME_API bool RegisterRuleset(std::string name, RulesetFactory factory);

    /// Names of all registered rulesets, sorted
    TC_GAME_API std::vector<std::string> GetRulesetNames();

    /// Makes the named ruleset active. Returns false (and keeps the current one) if no ruleset has that name.
    /// Only call this while no map is updating (startup, tests).
    TC_GAME_API bool SelectRuleset(std::string_view name);

    /// The active ruleset
    TC_GAME_API Ruleset const& GetRuleset();
}

#define sRuleset (Trinity::Rules::GetRuleset())

#endif // TRINITYCORE_RULESET_H
