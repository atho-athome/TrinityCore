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

#include "AdminTemplates.h"
#include "CreatureData.h"
#include "DB2Structure.h"
#include "GameObjectData.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "StringFormat.h"
#include <algorithm>

namespace Trinity::Admin
{
namespace
{
class FieldList
{
public:
    template <typename T>
    void Add(std::string name, T const& value)
    {
        _fields.push_back({ .Name = std::move(name), .Value = Trinity::StringFormat("{}", value) });
    }

    void Add(std::string name, std::string_view value)
    {
        _fields.push_back({ .Name = std::move(name), .Value = std::string(value) });
    }

    void Add(std::string name, bool value)
    {
        _fields.push_back({ .Name = std::move(name), .Value = value ? "true" : "false" });
    }

    std::vector<TemplateField> Take() { return std::move(_fields); }

private:
    std::vector<TemplateField> _fields;
};

std::string_view Text(char const* text)
{
    return text ? std::string_view(text) : std::string_view();
}

std::string Indexed(std::string_view list, std::size_t index, std::string_view field)
{
    return Trinity::StringFormat("{}[{}].{}", list, index, field);
}
}

std::vector<TemplateField> QuestTemplateFields(Quest const& quest)
{
    FieldList fields;
    fields.Add("title", std::string_view(quest.GetLogTitle()));
    fields.Add("questType", quest.GetQuestType());
    fields.Add("questSortId", quest.GetZoneOrSort());
    fields.Add("questInfoId", quest.GetQuestInfoID());
    fields.Add("expansion", quest.GetExpansion());
    fields.Add("flags", quest.GetFlags());
    fields.Add("flagsEx", quest.GetFlagsEx());
    fields.Add("logDescription", std::string_view(quest.GetLogDescription()));
    fields.Add("questDescription", std::string_view(quest.GetQuestDescription()));
    fields.Add("areaDescription", std::string_view(quest.GetAreaDescription()));
    fields.Add("completionLog", std::string_view(quest.GetQuestCompletionLog()));

    std::size_t index = 0;
    for (QuestObjective const& objective : quest.GetObjectives())
    {
        fields.Add(Indexed("objectives", index, "id"), objective.ID);
        fields.Add(Indexed("objectives", index, "type"), uint32(objective.Type));
        fields.Add(Indexed("objectives", index, "storageIndex"), int32(objective.StorageIndex));
        fields.Add(Indexed("objectives", index, "objectId"), objective.ObjectID);
        fields.Add(Indexed("objectives", index, "amount"), objective.Amount);
        fields.Add(Indexed("objectives", index, "flags"), objective.Flags);
        fields.Add(Indexed("objectives", index, "description"), std::string_view(objective.Description));
        ++index;
    }

    fields.Add("conditions.contentTuningId", quest.GetContentTuningId());
    fields.Add("conditions.allowableClasses", quest.GetAllowableClasses());
    fields.Add("conditions.prevQuestId", quest.GetPrevQuestId());
    fields.Add("conditions.nextQuestId", quest.GetNextQuestId());
    fields.Add("conditions.exclusiveGroup", quest.GetExclusiveGroup());
    fields.Add("conditions.breadcrumbForQuestId", quest.GetBreadcrumbForQuestId());
    fields.Add("conditions.requiredSkillId", quest.GetRequiredSkill());
    fields.Add("conditions.requiredSkillPoints", quest.GetRequiredSkillValue());
    fields.Add("conditions.requiredMinRepFaction", quest.GetRequiredMinRepFaction());
    fields.Add("conditions.requiredMinRepValue", quest.GetRequiredMinRepValue());
    fields.Add("conditions.requiredMaxRepFaction", quest.GetRequiredMaxRepFaction());
    fields.Add("conditions.requiredMaxRepValue", quest.GetRequiredMaxRepValue());
    fields.Add("conditions.sourceSpellId", quest.GetSrcSpell());
    fields.Add("conditions.timeAllowed", quest.GetLimitTime());
    return fields.Take();
}

std::vector<TemplateField> CreatureTemplateFields(CreatureTemplate const& creature, std::string_view scriptName)
{
    FieldList fields;
    fields.Add("name", std::string_view(creature.Name));
    fields.Add("femaleName", std::string_view(creature.FemaleName));
    fields.Add("subname", std::string_view(creature.SubName));
    fields.Add("titleAlt", std::string_view(creature.TitleAlt));
    fields.Add("iconName", std::string_view(creature.IconName));
    fields.Add("killCredit1", creature.KillCredit[0]);
    fields.Add("killCredit2", creature.KillCredit[1]);
    fields.Add("faction", creature.faction);
    fields.Add("npcFlags", creature.npcflag);
    fields.Add("classification", uint32(creature.Classification));
    fields.Add("type", creature.type);
    fields.Add("family", int32(creature.family));
    fields.Add("unitClass", creature.unit_class);
    fields.Add("trainerClass", creature.trainer_class);
    fields.Add("unitFlags", creature.unit_flags);
    fields.Add("unitFlags2", creature.unit_flags2);
    fields.Add("unitFlags3", creature.unit_flags3);
    fields.Add("flagsExtra", creature.flags_extra);
    fields.Add("speedWalk", creature.speed_walk);
    fields.Add("speedRun", creature.speed_run);
    fields.Add("scale", creature.scale);
    fields.Add("baseAttackTime", creature.BaseAttackTime);
    fields.Add("rangeAttackTime", creature.RangeAttackTime);
    fields.Add("damageSchool", creature.dmgschool);
    fields.Add("movementType", creature.MovementType);
    fields.Add("vehicleId", creature.VehicleId);
    fields.Add("regenHealth", creature.RegenHealth);
    fields.Add("requiredExpansion", creature.RequiredExpansion);
    fields.Add("aiName", std::string_view(creature.AIName));
    fields.Add("scriptName", scriptName);
    fields.Add("stringId", std::string_view(creature.StringId));

    std::vector<std::pair<Difficulty, CreatureDifficulty const*>> difficulties;
    for (auto const& [difficulty, data] : creature.difficultyStore)
        difficulties.emplace_back(difficulty, &data);
    std::ranges::sort(difficulties, {}, [](auto const& entry) { return entry.first; });

    std::size_t index = 0;
    for (auto const& [difficulty, data] : difficulties)
    {
        fields.Add(Indexed("difficulties", index, "difficultyId"), uint32(difficulty));
        fields.Add(Indexed("difficulties", index, "contentTuningId"), data->ContentTuningID);
        fields.Add(Indexed("difficulties", index, "healthModifier"), data->HealthModifier);
        fields.Add(Indexed("difficulties", index, "manaModifier"), data->ManaModifier);
        fields.Add(Indexed("difficulties", index, "armorModifier"), data->ArmorModifier);
        fields.Add(Indexed("difficulties", index, "damageModifier"), data->DamageModifier);
        fields.Add(Indexed("difficulties", index, "typeFlags"), data->TypeFlags);
        fields.Add(Indexed("difficulties", index, "typeFlags2"), data->TypeFlags2);
        fields.Add(Indexed("difficulties", index, "lootId"), data->LootID);
        fields.Add(Indexed("difficulties", index, "pickPocketLootId"), data->PickPocketLootID);
        fields.Add(Indexed("difficulties", index, "skinLootId"), data->SkinLootID);
        fields.Add(Indexed("difficulties", index, "goldMin"), data->GoldMin);
        fields.Add(Indexed("difficulties", index, "goldMax"), data->GoldMax);
        ++index;
    }

    index = 0;
    for (CreatureModel const& model : creature.Models)
    {
        fields.Add(Indexed("models", index, "displayId"), model.CreatureDisplayID);
        fields.Add(Indexed("models", index, "displayScale"), model.DisplayScale);
        fields.Add(Indexed("models", index, "probability"), model.Probability);
        ++index;
    }

    return fields.Take();
}

std::vector<TemplateField> GameObjectTemplateFields(GameObjectTemplate const& gameObject, GameObjectTemplateAddon const* addon, std::string_view scriptName)
{
    FieldList fields;
    fields.Add("type", gameObject.type);
    fields.Add("displayId", gameObject.displayId);
    fields.Add("name", std::string_view(gameObject.name));
    fields.Add("iconName", std::string_view(gameObject.IconName));
    fields.Add("castBarCaption", std::string_view(gameObject.castBarCaption));
    fields.Add("size", gameObject.size);
    for (std::size_t index = 0; index < MAX_GAMEOBJECT_DATA; ++index)
        fields.Add(Trinity::StringFormat("data[{}]", index), int32(gameObject.raw.data[index]));
    fields.Add("contentTuningId", gameObject.ContentTuningId);
    fields.Add("requiredLevel", gameObject.RequiredLevel);
    fields.Add("aiName", std::string_view(gameObject.AIName));
    fields.Add("scriptName", scriptName);
    fields.Add("stringId", std::string_view(gameObject.StringId));

    if (addon)
    {
        fields.Add("addon.faction", addon->Faction);
        fields.Add("addon.flags", addon->Flags);
        fields.Add("addon.minGold", addon->Mingold);
        fields.Add("addon.maxGold", addon->Maxgold);
        fields.Add("addon.worldEffectId", addon->WorldEffectID);
        fields.Add("addon.aiAnimKitId", addon->AIAnimKitID);
    }

    return fields.Take();
}

std::vector<TemplateField> ItemTemplateFields(ItemTemplate const& item)
{
    FieldList fields;
    ItemSparseEntry const* sparse = item.ExtendedData;
    if (sparse)
    {
        fields.Add("template.name", Text(sparse->Display[DEFAULT_LOCALE]));
        fields.Add("template.description", Text(sparse->Description[DEFAULT_LOCALE]));
        fields.Add("template.quality", uint32(sparse->OverallQualityID));
        fields.Add("template.itemLevel", uint32(sparse->ItemLevel));
        fields.Add("template.requiredLevel", int32(sparse->RequiredLevel));
    }
    if (item.BasicData)
    {
        fields.Add("template.classId", uint32(item.BasicData->ClassID));
        fields.Add("template.subclassId", uint32(item.BasicData->SubclassID));
    }
    if (sparse)
    {
        fields.Add("template.inventoryType", int32(sparse->InventoryType));
        fields.Add("template.bonding", uint32(sparse->Bonding));
        fields.Add("template.stackable", sparse->Stackable);
        fields.Add("template.maxCount", int32(sparse->MaxCount));
        fields.Add("template.sellPrice", uint32(sparse->SellPrice));
        fields.Add("template.buyPrice", uint32(sparse->BuyPrice));
        for (std::size_t index = 0; index < sparse->Flags.size(); ++index)
            fields.Add(Trinity::StringFormat("template.flags[{}]", index), sparse->Flags[index]);
        fields.Add("template.startQuestId", int32(sparse->StartQuestID));
    }

    fields.Add("addon.flagsCu", item.FlagsCu);
    fields.Add("addon.foodType", item.FoodType);
    fields.Add("addon.minMoneyLoot", item.MinMoneyLoot);
    fields.Add("addon.maxMoneyLoot", item.MaxMoneyLoot);
    fields.Add("addon.spellPpmChance", item.SpellPPMRate);
    fields.Add("addon.randomBonusListTemplateId", item.RandomBonusListTemplateId);
    fields.Add("addon.questLogItemId", item.QuestLogItemId);
    return fields.Take();
}

AdminResponse HandleGetTemplate(AdminRequest const& request)
{
    GetTemplateRequest const& wanted = request.GetTemplate;
    GetTemplateResponse response{ .Kind = wanted.Kind, .Id = wanted.Id };
    switch (wanted.Kind)
    {
        case TemplateKind::Quest:
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(wanted.Id))
                response.Fields = QuestTemplateFields(*quest);
            break;
        case TemplateKind::Creature:
            if (CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(wanted.Id))
                response.Fields = CreatureTemplateFields(*creature, sObjectMgr->GetScriptName(creature->ScriptID));
            break;
        case TemplateKind::GameObject:
            if (GameObjectTemplate const* gameObject = sObjectMgr->GetGameObjectTemplate(wanted.Id))
                response.Fields = GameObjectTemplateFields(*gameObject, sObjectMgr->GetGameObjectTemplateAddon(wanted.Id),
                    sObjectMgr->GetScriptName(gameObject->ScriptId));
            break;
        case TemplateKind::Item:
            if (ItemTemplate const* item = sObjectMgr->GetItemTemplate(wanted.Id))
                response.Fields = ItemTemplateFields(*item);
            break;
        case TemplateKind::Unspecified:
            return Reject(request.Context.RequestId, RejectionCode::InvalidRequest, "getTemplate.kind is missing");
    }

    response.Found = !response.Fields.empty();
    return { .RequestId = request.Context.RequestId, .Result = std::move(response) };
}
}
