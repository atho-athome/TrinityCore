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

#include "Ruleset.h"
#include "CombatRules.h"
#include "CreatureRules.h"
#include "ForeverCreatureRules.h"
#include "ForeverCombatRules.h"
#include "ForeverItemRules.h"
#include "ForeverResistRules.h"
#include "ForeverSpellDataRules.h"
#include "ForeverSpellMechanicsRules.h"
#include "ForeverSpellRules.h"
#include "ForeverStatRules.h"
#include "ItemRules.h"
#include "ResistRules.h"
#include "RetailCombatRules.h"
#include "RetailCreatureRules.h"
#include "RetailItemRules.h"
#include "RetailResistRules.h"
#include "RetailSpellDataRules.h"
#include "RetailSpellRules.h"
#include "RetailStatRules.h"
#include "SpellDataRules.h"
#include "RetailSpellMechanicsRules.h"
#include "RetailSpellRules.h"
#include "RetailStatRules.h"
#include "SpellMechanicsRules.h"
#include "SpellRules.h"
#include "StatRules.h"
#include <algorithm>
#include <cctype>
#include <map>

namespace Trinity::Rules
{
    Ruleset::Ruleset(std::string name, std::unique_ptr<CombatRules> combat, std::unique_ptr<StatRules> stats, std::unique_ptr<SpellRules> spells,
        std::unique_ptr<ResistRules> resists, std::unique_ptr<SpellDataRules> spellData, std::unique_ptr<CreatureRules> creatures)
        : _name(std::move(name)), _combat(std::move(combat)), _stats(std::move(stats)), _spells(std::move(spells)), _resists(std::move(resists)),
        _spellData(std::move(spellData)), _creatures(std::move(creatures))
        std::unique_ptr<ResistRules> resists, std::unique_ptr<ItemRules> items)
        : _name(std::move(name)), _combat(std::move(combat)), _stats(std::move(stats)), _spells(std::move(spells)), _resists(std::move(resists)), _items(std::move(items))
        std::unique_ptr<ResistRules> resists, std::unique_ptr<SpellMechanicsRules> spellMechanics)
        : _name(std::move(name)), _combat(std::move(combat)), _stats(std::move(stats)), _spells(std::move(spells)), _resists(std::move(resists)),
        _spellMechanics(std::move(spellMechanics))
    {
    }

    Ruleset::~Ruleset() = default;

    namespace
    {
        std::unique_ptr<Ruleset> MakeForever()
        {
            return std::make_unique<Ruleset>(std::string(ForeverRulesetName), std::make_unique<ForeverCombatRules>(), std::make_unique<ForeverStatRules>(), std::make_unique<ForeverSpellRules>(),
                std::make_unique<ForeverResistRules>(), std::make_unique<ForeverSpellDataRules>(), std::make_unique<ForeverCreatureRules>(), std::make_unique<ForeverItemRules>(), std::make_unique<ForeverSpellMechanicsRules>());
        }

        std::unique_ptr<Ruleset> MakeRetail()
        {
            return std::make_unique<Ruleset>(std::string(RetailRulesetName), std::make_unique<RetailCombatRules>(), std::make_unique<RetailStatRules>(), std::make_unique<RetailSpellRules>(),
                std::make_unique<RetailResistRules>(), std::make_unique<RetailSpellDataRules>(), std::make_unique<RetailCreatureRules>(), std::make_unique<RetailItemRules>(), std::make_unique<RetailSpellMechanicsRules>());
        }

        std::map<std::string, RulesetFactory, std::less<>>& Factories()
        {
            static std::map<std::string, RulesetFactory, std::less<>> factories = []
            {
                std::map<std::string, RulesetFactory, std::less<>> builtIn;
                builtIn.emplace(ForeverRulesetName, &MakeForever);
                builtIn.emplace(RetailRulesetName, &MakeRetail);
                return builtIn;
            }();
            return factories;
        }

        /// owns every ruleset that was ever selected: references handed out by GetRuleset stay valid
        std::vector<std::unique_ptr<Ruleset>>& Instances()
        {
            static std::vector<std::unique_ptr<Ruleset>> instances;
            return instances;
        }

        Ruleset const* Active = nullptr;

        Ruleset const* Instantiate(std::string_view name)
        {
            for (std::unique_ptr<Ruleset> const& instance : Instances())
                if (instance->GetName() == name)
                    return instance.get();

            auto itr = Factories().find(name);
            if (itr == Factories().end())
                return nullptr;

            return Instances().emplace_back(itr->second()).get();
        }
    }

    bool RegisterRuleset(std::string name, RulesetFactory factory)
    {
        return Factories().emplace(std::move(name), std::move(factory)).second;
    }

    std::vector<std::string> GetRulesetNames()
    {
        std::vector<std::string> names;
        for (auto const& [name, factory] : Factories())
            names.push_back(name);
        return names;
    }

    bool SelectRuleset(std::string_view name)
    {
        std::string lowerName(name);
        std::ranges::transform(lowerName, lowerName.begin(), [](unsigned char c) { return char(std::tolower(c)); });

        Ruleset const* ruleset = Instantiate(lowerName);
        if (!ruleset)
            return false;

        Active = ruleset;
        return true;
    }

    Ruleset const& GetRuleset()
    {
        if (!Active) [[unlikely]]
            Active = Instantiate(ForeverRulesetName);
        return *Active;
    }
}
