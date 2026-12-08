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

#include "SpellProvenance.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include <algorithm>
#include <bit>

namespace
{
enum class ValueKind : uint8
{
    Signed,
    Unsigned,
    Float
};

using SpellReader = uint32(*)(SpellInfo const&, uint32 slot);
using SpellPresence = bool(*)(SpellInfo const&, uint32 slot);
using EffectReader = uint32(*)(SpellEffectInfo const&);

struct SpellFieldDescriptor
{
    std::string Name;
    std::string_view Table;
    ValueKind Kind;
    SpellReader Read;
    uint32 Slot = 0;
    SpellPresence Present = nullptr;
};

struct EffectFieldDescriptor
{
    std::string_view Name;
    std::string_view Table;
    ValueKind Kind;
    EffectReader Read;
};

uint32 Signed(int32 value) { return uint32(value); }
uint32 Unsigned(uint32 value) { return value; }
uint32 Float(float value) { return std::bit_cast<uint32>(value); }

std::string Format(ValueKind kind, uint32 value)
{
    switch (kind)
    {
        case ValueKind::Signed:
            return Trinity::StringFormat("{}", int32(value));
        case ValueKind::Unsigned:
            return Trinity::StringFormat("{}", value);
        case ValueKind::Float:
            return Trinity::StringFormat("{}", std::bit_cast<float>(value));
    }
    return {};
}

#define SPELL_FIELD(name, table, kind, expr) { name, table, ValueKind::kind, [](SpellInfo const& s, uint32) -> uint32 { return kind(expr); } }
#define SPELL_SLOT_FIELD(name, table, kind, slot, expr, present) \
    { name, table, ValueKind::kind, [](SpellInfo const& s, uint32 i) -> uint32 { return kind(expr); }, slot, present }
#define EFFECT_FIELD(name, table, kind, expr) { name, table, ValueKind::kind, [](SpellEffectInfo const& e) -> uint32 { return kind(expr); } }

std::vector<SpellFieldDescriptor> BuildSpellFields()
{
    std::vector<SpellFieldDescriptor> fields =
    {
        SPELL_FIELD("attributes", "spell_misc", Unsigned, s.Attributes),
        SPELL_FIELD("attributesEx", "spell_misc", Unsigned, s.AttributesEx),
        SPELL_FIELD("attributesEx2", "spell_misc", Unsigned, s.AttributesEx2),
        SPELL_FIELD("attributesEx3", "spell_misc", Unsigned, s.AttributesEx3),
        SPELL_FIELD("attributesEx4", "spell_misc", Unsigned, s.AttributesEx4),
        SPELL_FIELD("attributesEx5", "spell_misc", Unsigned, s.AttributesEx5),
        SPELL_FIELD("attributesEx6", "spell_misc", Unsigned, s.AttributesEx6),
        SPELL_FIELD("attributesEx7", "spell_misc", Unsigned, s.AttributesEx7),
        SPELL_FIELD("attributesEx8", "spell_misc", Unsigned, s.AttributesEx8),
        SPELL_FIELD("attributesEx9", "spell_misc", Unsigned, s.AttributesEx9),
        SPELL_FIELD("attributesEx10", "spell_misc", Unsigned, s.AttributesEx10),
        SPELL_FIELD("attributesEx11", "spell_misc", Unsigned, s.AttributesEx11),
        SPELL_FIELD("attributesEx12", "spell_misc", Unsigned, s.AttributesEx12),
        SPELL_FIELD("attributesEx13", "spell_misc", Unsigned, s.AttributesEx13),
        SPELL_FIELD("attributesEx14", "spell_misc", Unsigned, s.AttributesEx14),
        SPELL_FIELD("attributesEx15", "spell_misc", Unsigned, s.AttributesEx15),
        SPELL_FIELD("attributesEx16", "spell_misc", Unsigned, s.AttributesEx16),
        SPELL_FIELD("attributesCu", "", Unsigned, s.AttributesCu),
        SPELL_FIELD("negativeEffects", "", Unsigned, uint32(s.NegativeEffects.to_ulong())),
        SPELL_FIELD("explicitTargetMask", "", Unsigned, s.ExplicitTargetMask),
        SPELL_FIELD("castTimeMs", "spell_cast_times", Signed, s.CastTimeEntry ? s.CastTimeEntry->Base : 0),
        SPELL_FIELD("durationMs", "spell_duration", Signed, s.DurationEntry ? s.DurationEntry->Duration : 0),
        SPELL_FIELD("durationMaxMs", "spell_duration", Signed, s.DurationEntry ? s.DurationEntry->MaxDuration : 0),
        SPELL_FIELD("durationPerLevel", "spell_duration", Signed, s.DurationEntry ? s.DurationEntry->DurationPerLevel : 0),
        SPELL_FIELD("rangeMin", "spell_range", Float, s.RangeEntry ? s.RangeEntry->RangeMin[0] : 0.0f),
        SPELL_FIELD("rangeMax", "spell_range", Float, s.RangeEntry ? s.RangeEntry->RangeMax[0] : 0.0f),
        SPELL_FIELD("rangeMinFriend", "spell_range", Float, s.RangeEntry ? s.RangeEntry->RangeMin[1] : 0.0f),
        SPELL_FIELD("rangeMaxFriend", "spell_range", Float, s.RangeEntry ? s.RangeEntry->RangeMax[1] : 0.0f),
        SPELL_FIELD("speed", "spell_misc", Float, s.Speed),
        SPELL_FIELD("launchDelay", "spell_misc", Float, s.LaunchDelay),
        SPELL_FIELD("minDuration", "spell_misc", Float, s.MinDuration),
        SPELL_FIELD("schoolMask", "spell_misc", Unsigned, s.SchoolMask),
        SPELL_FIELD("iconFileDataId", "spell_misc", Unsigned, s.IconFileDataId),
        SPELL_FIELD("activeIconFileDataId", "spell_misc", Unsigned, s.ActiveIconFileDataId),
        SPELL_FIELD("contentTuningId", "spell_misc", Unsigned, s.ContentTuningId),
        SPELL_FIELD("showFutureSpellPlayerConditionId", "spell_misc", Unsigned, s.ShowFutureSpellPlayerConditionID),
        SPELL_FIELD("categoryId", "spell_categories", Unsigned, s.CategoryId),
        SPELL_FIELD("dispel", "spell_categories", Unsigned, s.Dispel),
        SPELL_FIELD("mechanic", "spell_categories", Unsigned, s.Mechanic),
        SPELL_FIELD("startRecoveryCategory", "spell_categories", Unsigned, s.StartRecoveryCategory),
        SPELL_FIELD("dmgClass", "spell_categories", Unsigned, s.DmgClass),
        SPELL_FIELD("preventionType", "spell_categories", Unsigned, s.PreventionType),
        SPELL_FIELD("chargeCategoryId", "spell_categories", Unsigned, s.ChargeCategoryId),
        SPELL_FIELD("recoveryTime", "spell_cooldowns", Unsigned, s.RecoveryTime),
        SPELL_FIELD("categoryRecoveryTime", "spell_cooldowns", Unsigned, s.CategoryRecoveryTime),
        SPELL_FIELD("startRecoveryTime", "spell_cooldowns", Unsigned, s.StartRecoveryTime),
        SPELL_FIELD("cooldownAuraSpellId", "spell_cooldowns", Unsigned, s.CooldownAuraSpellId),
        SPELL_FIELD("interruptFlags", "spell_interrupts", Unsigned, s.InterruptFlags.AsUnderlyingType()),
        SPELL_FIELD("auraInterruptFlags", "spell_interrupts", Unsigned, s.AuraInterruptFlags.AsUnderlyingType()),
        SPELL_FIELD("auraInterruptFlags2", "spell_interrupts", Unsigned, s.AuraInterruptFlags2.AsUnderlyingType()),
        SPELL_FIELD("channelInterruptFlags", "spell_interrupts", Unsigned, s.ChannelInterruptFlags.AsUnderlyingType()),
        SPELL_FIELD("channelInterruptFlags2", "spell_interrupts", Unsigned, s.ChannelInterruptFlags2.AsUnderlyingType()),
        SPELL_FIELD("procFlags", "spell_aura_options", Unsigned, uint32(s.ProcFlags[0])),
        SPELL_FIELD("procFlags2", "spell_aura_options", Unsigned, uint32(s.ProcFlags[1])),
        SPELL_FIELD("procChance", "spell_aura_options", Unsigned, s.ProcChance),
        SPELL_FIELD("procCharges", "spell_aura_options", Unsigned, s.ProcCharges),
        SPELL_FIELD("procCooldown", "spell_aura_options", Unsigned, s.ProcCooldown),
        SPELL_FIELD("procBasePpm", "spell_procs_per_minute", Float, s.ProcBasePPM),
        SPELL_FIELD("stackAmount", "spell_aura_options", Unsigned, s.StackAmount),
        SPELL_FIELD("casterAuraState", "spell_aura_restrictions", Unsigned, s.CasterAuraState),
        SPELL_FIELD("targetAuraState", "spell_aura_restrictions", Unsigned, s.TargetAuraState),
        SPELL_FIELD("excludeCasterAuraState", "spell_aura_restrictions", Unsigned, s.ExcludeCasterAuraState),
        SPELL_FIELD("excludeTargetAuraState", "spell_aura_restrictions", Unsigned, s.ExcludeTargetAuraState),
        SPELL_FIELD("casterAuraSpell", "spell_aura_restrictions", Unsigned, s.CasterAuraSpell),
        SPELL_FIELD("targetAuraSpell", "spell_aura_restrictions", Unsigned, s.TargetAuraSpell),
        SPELL_FIELD("excludeCasterAuraSpell", "spell_aura_restrictions", Unsigned, s.ExcludeCasterAuraSpell),
        SPELL_FIELD("excludeTargetAuraSpell", "spell_aura_restrictions", Unsigned, s.ExcludeTargetAuraSpell),
        SPELL_FIELD("casterAuraType", "spell_aura_restrictions", Unsigned, uint32(s.CasterAuraType)),
        SPELL_FIELD("targetAuraType", "spell_aura_restrictions", Unsigned, uint32(s.TargetAuraType)),
        SPELL_FIELD("excludeCasterAuraType", "spell_aura_restrictions", Unsigned, uint32(s.ExcludeCasterAuraType)),
        SPELL_FIELD("excludeTargetAuraType", "spell_aura_restrictions", Unsigned, uint32(s.ExcludeTargetAuraType)),
        SPELL_FIELD("requiresSpellFocus", "spell_casting_requirements", Unsigned, s.RequiresSpellFocus),
        SPELL_FIELD("facingCasterFlags", "spell_casting_requirements", Unsigned, s.FacingCasterFlags),
        SPELL_FIELD("requiredAreasId", "spell_casting_requirements", Signed, s.RequiredAreasID),
        SPELL_FIELD("spellFamilyName", "spell_class_options", Unsigned, s.SpellFamilyName),
        SPELL_FIELD("spellFamilyFlags[0]", "spell_class_options", Unsigned, s.SpellFamilyFlags[0]),
        SPELL_FIELD("spellFamilyFlags[1]", "spell_class_options", Unsigned, s.SpellFamilyFlags[1]),
        SPELL_FIELD("spellFamilyFlags[2]", "spell_class_options", Unsigned, s.SpellFamilyFlags[2]),
        SPELL_FIELD("spellFamilyFlags[3]", "spell_class_options", Unsigned, s.SpellFamilyFlags[3]),
        SPELL_FIELD("equippedItemClass", "spell_equipped_items", Signed, s.EquippedItemClass),
        SPELL_FIELD("equippedItemSubClassMask", "spell_equipped_items", Signed, s.EquippedItemSubClassMask),
        SPELL_FIELD("equippedItemInventoryTypeMask", "spell_equipped_items", Signed, s.EquippedItemInventoryTypeMask),
        SPELL_FIELD("maxLevel", "spell_levels", Unsigned, s.MaxLevel),
        SPELL_FIELD("baseLevel", "spell_levels", Unsigned, s.BaseLevel),
        SPELL_FIELD("spellLevel", "spell_levels", Unsigned, s.SpellLevel),
        SPELL_FIELD("stances", "spell_shapeshift", Unsigned, s.Stances),
        SPELL_FIELD("stancesNot", "spell_shapeshift", Unsigned, s.StancesNot),
        SPELL_FIELD("targets", "spell_target_restrictions", Unsigned, s.Targets),
        SPELL_FIELD("targetCreatureType", "spell_target_restrictions", Unsigned, s.TargetCreatureType),
        SPELL_FIELD("coneAngle", "spell_target_restrictions", Float, s.ConeAngle),
        SPELL_FIELD("width", "spell_target_restrictions", Float, s.Width),
        SPELL_FIELD("maxAffectedTargets", "spell_target_restrictions", Unsigned, s.MaxAffectedTargets),
        SPELL_FIELD("maxTargetLevel", "spell_target_restrictions", Unsigned, s.MaxTargetLevel),
        SPELL_FIELD("minScalingLevel", "spell_scaling", Unsigned, s.Scaling.MinScalingLevel),
        SPELL_FIELD("maxScalingLevel", "spell_scaling", Unsigned, s.Scaling.MaxScalingLevel)
    };

    for (uint32 slot = 0; slot < MAX_POWERS_PER_SPELL; ++slot)
    {
        auto present = [](SpellInfo const& s, uint32 i) { return s.PowerCosts[i] != nullptr; };
        std::string prefix = Trinity::StringFormat("powerCosts[{}].", slot);
        fields.push_back(SPELL_SLOT_FIELD(prefix + "powerType", "spell_power", Signed, slot, s.PowerCosts[i] ? s.PowerCosts[i]->PowerType : 0, present));
        fields.push_back(SPELL_SLOT_FIELD(prefix + "manaCost", "spell_power", Signed, slot, s.PowerCosts[i] ? s.PowerCosts[i]->ManaCost : 0, present));
        fields.push_back(SPELL_SLOT_FIELD(prefix + "manaCostPerLevel", "spell_power", Signed, slot,
            s.PowerCosts[i] ? s.PowerCosts[i]->ManaCostPerLevel : 0, present));
        fields.push_back(SPELL_SLOT_FIELD(prefix + "manaPerSecond", "spell_power", Signed, slot,
            s.PowerCosts[i] ? s.PowerCosts[i]->ManaPerSecond : 0, present));
        fields.push_back(SPELL_SLOT_FIELD(prefix + "powerCostPct", "spell_power", Float, slot,
            s.PowerCosts[i] ? s.PowerCosts[i]->PowerCostPct : 0.0f, present));
    }

    for (uint32 slot = 0; slot < MAX_SPELL_REAGENTS; ++slot)
    {
        auto present = [](SpellInfo const& s, uint32 i) { return s.Reagent[i] != 0 || s.ReagentCount[i] != 0; };
        fields.push_back(SPELL_SLOT_FIELD(Trinity::StringFormat("reagent[{}]", slot), "spell_reagents", Signed, slot, s.Reagent[i], present));
        fields.push_back(SPELL_SLOT_FIELD(Trinity::StringFormat("reagentCount[{}]", slot), "spell_reagents", Signed, slot, s.ReagentCount[i], present));
    }

    for (uint32 slot = 0; slot < MAX_SPELL_TOTEMS; ++slot)
    {
        auto present = [](SpellInfo const& s, uint32 i) { return s.Totem[i] != 0 || s.TotemCategory[i] != 0; };
        fields.push_back(SPELL_SLOT_FIELD(Trinity::StringFormat("totem[{}]", slot), "spell_totems", Signed, slot, s.Totem[i], present));
        fields.push_back(SPELL_SLOT_FIELD(Trinity::StringFormat("totemCategory[{}]", slot), "spell_totems", Unsigned, slot, s.TotemCategory[i], present));
    }

    return fields;
}

std::vector<EffectFieldDescriptor> BuildEffectFields()
{
    return
    {
        EFFECT_FIELD("effect", "spell_effect", Unsigned, uint32(e.Effect)),
        EFFECT_FIELD("applyAuraName", "spell_effect", Unsigned, uint32(e.ApplyAuraName)),
        EFFECT_FIELD("applyAuraPeriod", "spell_effect", Unsigned, e.ApplyAuraPeriod),
        EFFECT_FIELD("basePoints", "spell_effect", Float, e.BasePoints),
        EFFECT_FIELD("realPointsPerLevel", "spell_effect", Float, e.RealPointsPerLevel),
        EFFECT_FIELD("pointsPerResource", "spell_effect", Float, e.PointsPerResource),
        EFFECT_FIELD("amplitude", "spell_effect", Float, e.Amplitude),
        EFFECT_FIELD("chainAmplitude", "spell_effect", Float, e.ChainAmplitude),
        EFFECT_FIELD("bonusCoefficient", "spell_effect", Float, e.BonusCoefficient),
        EFFECT_FIELD("bonusCoefficientFromAp", "spell_effect", Float, e.BonusCoefficientFromAP),
        EFFECT_FIELD("miscValue", "spell_effect", Signed, e.MiscValue),
        EFFECT_FIELD("miscValueB", "spell_effect", Signed, e.MiscValueB),
        EFFECT_FIELD("mechanic", "spell_effect", Unsigned, uint32(e.Mechanic)),
        EFFECT_FIELD("positionFacing", "spell_effect", Float, e.PositionFacing),
        EFFECT_FIELD("targetA", "spell_effect", Unsigned, uint32(e.TargetA.GetTarget())),
        EFFECT_FIELD("targetB", "spell_effect", Unsigned, uint32(e.TargetB.GetTarget())),
        EFFECT_FIELD("radius", "spell_radius", Float, e.TargetARadiusEntry ? e.TargetARadiusEntry->Radius : 0.0f),
        EFFECT_FIELD("radiusMin", "spell_radius", Float, e.TargetARadiusEntry ? e.TargetARadiusEntry->RadiusMin : 0.0f),
        EFFECT_FIELD("radiusMax", "spell_radius", Float, e.TargetARadiusEntry ? e.TargetARadiusEntry->RadiusMax : 0.0f),
        EFFECT_FIELD("radiusB", "spell_radius", Float, e.TargetBRadiusEntry ? e.TargetBRadiusEntry->Radius : 0.0f),
        EFFECT_FIELD("radiusBMin", "spell_radius", Float, e.TargetBRadiusEntry ? e.TargetBRadiusEntry->RadiusMin : 0.0f),
        EFFECT_FIELD("radiusBMax", "spell_radius", Float, e.TargetBRadiusEntry ? e.TargetBRadiusEntry->RadiusMax : 0.0f),
        EFFECT_FIELD("chainTargets", "spell_effect", Signed, e.ChainTargets),
        EFFECT_FIELD("itemType", "spell_effect", Unsigned, e.ItemType),
        EFFECT_FIELD("triggerSpell", "spell_effect", Unsigned, e.TriggerSpell),
        EFFECT_FIELD("spellClassMask[0]", "spell_effect", Unsigned, e.SpellClassMask[0]),
        EFFECT_FIELD("spellClassMask[1]", "spell_effect", Unsigned, e.SpellClassMask[1]),
        EFFECT_FIELD("spellClassMask[2]", "spell_effect", Unsigned, e.SpellClassMask[2]),
        EFFECT_FIELD("spellClassMask[3]", "spell_effect", Unsigned, e.SpellClassMask[3]),
        EFFECT_FIELD("effectAttributes", "spell_effect", Unsigned, uint32(e.EffectAttributes.AsUnderlyingType())),
        EFFECT_FIELD("scalingClass", "spell_effect", Signed, e.Scaling.Class),
        EFFECT_FIELD("scalingCoefficient", "spell_effect", Float, e.Scaling.Coefficient),
        EFFECT_FIELD("scalingVariance", "spell_effect", Float, e.Scaling.Variance),
        EFFECT_FIELD("scalingResourceCoefficient", "spell_effect", Float, e.Scaling.ResourceCoefficient)
    };
}

#undef SPELL_FIELD
#undef SPELL_SLOT_FIELD
#undef EFFECT_FIELD

std::vector<SpellFieldDescriptor> const& SpellFields()
{
    static std::vector<SpellFieldDescriptor> const fields = BuildSpellFields();
    return fields;
}

std::vector<EffectFieldDescriptor> const& EffectFields()
{
    static std::vector<EffectFieldDescriptor> const fields = BuildEffectFields();
    return fields;
}

uint64 SpellKey(SpellInfo const& spell)
{
    return (uint64(spell.Id) << 8) | uint64(spell.Difficulty);
}

std::vector<uint32> ReadValues(SpellInfo const& spell)
{
    std::vector<SpellFieldDescriptor> const& spellFields = SpellFields();
    std::vector<EffectFieldDescriptor> const& effectFields = EffectFields();
    std::vector<uint32> values;
    values.reserve(spellFields.size() + spell.GetEffects().size() * effectFields.size());
    for (SpellFieldDescriptor const& field : spellFields)
        values.push_back(field.Read(spell, field.Slot));
    for (SpellEffectInfo const& effect : spell.GetEffects())
        for (EffectFieldDescriptor const& field : effectFields)
            values.push_back(field.Read(effect));
    return values;
}

struct FieldShape
{
    std::string Name;
    std::string_view Table;
    ValueKind Kind;
};

FieldShape ShapeOf(uint32 index)
{
    std::vector<SpellFieldDescriptor> const& spellFields = SpellFields();
    if (index < spellFields.size())
        return { spellFields[index].Name, spellFields[index].Table, spellFields[index].Kind };

    std::vector<EffectFieldDescriptor> const& effectFields = EffectFields();
    uint32 effectIndex = (index - uint32(spellFields.size())) / uint32(effectFields.size());
    EffectFieldDescriptor const& field = effectFields[(index - spellFields.size()) % effectFields.size()];
    return { Trinity::StringFormat("effects[{}].{}", effectIndex, field.Name), field.Table, field.Kind };
}

struct ListedField
{
    uint32 Index;
    SpellInfoField Field;
};

std::vector<ListedField> ListFields(SpellInfo const& spell)
{
    std::vector<SpellFieldDescriptor> const& spellFields = SpellFields();
    std::vector<EffectFieldDescriptor> const& effectFields = EffectFields();
    std::vector<ListedField> listed;
    for (uint32 i = 0; i < spellFields.size(); ++i)
    {
        SpellFieldDescriptor const& field = spellFields[i];
        if (field.Present && !field.Present(spell, field.Slot))
            continue;
        listed.push_back({ i, { .Name = field.Name, .Value = Format(field.Kind, field.Read(spell, field.Slot)) } });
    }

    uint32 index = uint32(spellFields.size());
    for (SpellEffectInfo const& effect : spell.GetEffects())
    {
        for (EffectFieldDescriptor const& field : effectFields)
        {
            listed.push_back({ index, { .Name = Trinity::StringFormat("effects[{}].{}", uint32(effect.EffectIndex), field.Name),
                .Value = Format(field.Kind, field.Read(effect)) } });
            ++index;
        }
    }
    return listed;
}

constexpr uint16 FieldTable = 0;

SpellInfoField const* FindField(std::vector<SpellInfoField> const& fields, std::string_view name)
{
    auto field = std::ranges::find(fields, name, &SpellInfoField::Name);
    return field != fields.end() ? &*field : nullptr;
}

std::vector<SpellLayerValue> BelowOf(SpellInfoField const* field)
{
    if (!field || field->Layer == SpellLayer::Unspecified)
        return {};
    return { { .Layer = field->Layer, .Source = field->Source, .Value = field->Value } };
}
}

std::vector<SpellInfoField> SpellInfoFields(SpellInfo const& spell)
{
    std::vector<SpellInfoField> fields;
    for (ListedField& listed : ListFields(spell))
        fields.push_back(std::move(listed.Field));
    return fields;
}

void AddClassicRuntimeFields(std::vector<SpellInfoField>& fields, ClassicSpellRuntimeRows const& rows, bool recorded)
{
    std::vector<SpellInfoField> added;
    auto add = [&](std::string name, std::string value, std::string_view source, std::string_view below)
    {
        SpellInfoField field{ .Name = std::move(name), .Value = std::move(value) };
        if (recorded)
        {
            field.Layer = SpellLayer::Classic;
            field.Source = std::string(source);
            if (!below.empty())
                field.Below = BelowOf(FindField(fields, below));
        }
        added.push_back(std::move(field));
    };

    for (auto const& [effectIndex, value] : rows.Values)
    {
        auto name = [effectIndex](std::string_view field) { return Trinity::StringFormat("effects[{}].{}", effectIndex, field); };
        add(name("classicBasePoints"), Trinity::StringFormat("{}", value.BasePoints), "classic_spell_value", name("basePoints"));
        add(name("classicDieSides"), Trinity::StringFormat("{}", value.DieSides), "classic_spell_value", {});
        add(name("classicPointsPerLevel"), Trinity::StringFormat("{}", value.PointsPerLevel), "classic_spell_value", name("realPointsPerLevel"));
        add(name("classicPointsPerCombo"), Trinity::StringFormat("{}", value.PointsPerCombo), "classic_spell_value", name("pointsPerResource"));
        if (value.BonusCoefficient >= 0.0f)
            add(name("classicBonusCoefficient"), Trinity::StringFormat("{}", value.BonusCoefficient), "classic_spell_value", name("bonusCoefficient"));
    }

    if (rows.Cost)
    {
        std::string manaSlot;
        for (uint32 slot = 0; slot < MAX_POWERS_PER_SPELL && manaSlot.empty(); ++slot)
            if (SpellInfoField const* powerType = FindField(fields, Trinity::StringFormat("powerCosts[{}].powerType", slot)))
                if (powerType->Value == Trinity::StringFormat("{}", int32(POWER_MANA)))
                    manaSlot = Trinity::StringFormat("powerCosts[{}].", slot);

        add("manaCost", Trinity::StringFormat("{}", rows.Cost->ManaCost), "classic_spell_cost", manaSlot.empty() ? std::string() : manaSlot + "manaCost");
        add("manaCostPct", Trinity::StringFormat("{}", rows.Cost->ManaCostPct), "classic_spell_cost",
            manaSlot.empty() ? std::string() : manaSlot + "powerCostPct");
    }

    std::ranges::move(added, std::back_inserter(fields));
}

uint16 SpellProvenance::SourceIndex(std::string_view source)
{
    if (source.empty())
        return FieldTable;

    auto known = std::ranges::find(_sources, source);
    if (known != _sources.end())
        return uint16(std::distance(_sources.begin(), known) + 1);

    _sources.emplace_back(source);
    return uint16(_sources.size());
}

std::string_view SpellProvenance::SourceName(uint16 index, uint32 field) const
{
    if (index == FieldTable)
        return ShapeOf(field).Table;
    return _sources[index - 1];
}

void SpellProvenance::Record(SpellLayer layer, std::string_view source, std::vector<SpellInfo const*> const& spells)
{
    _recorded = true;
    uint16 sourceIndex = SourceIndex(source);
    std::unordered_map<uint64, std::vector<uint32>> next;
    next.reserve(spells.size());
    for (SpellInfo const* spell : spells)
    {
        uint64 key = SpellKey(*spell);
        std::vector<uint32> values = ReadValues(*spell);
        auto previous = _snapshot.find(key);
        if (previous == _snapshot.end())
        {
            if (layer != SpellLayer::Db2 || sourceIndex != FieldTable)
                _histories[key] = { .BaseLayer = layer, .BaseSource = sourceIndex };
        }
        else
        {
            std::vector<uint32> const& before = previous->second;
            for (uint32 i = 0; i < values.size(); ++i)
            {
                bool hadPrevious = i < before.size();
                if (hadPrevious && before[i] == values[i])
                    continue;
                _histories[key].Changes.push_back({ .Field = i, .Layer = layer, .Source = sourceIndex, .HadPrevious = hadPrevious,
                    .Previous = hadPrevious ? before[i] : 0 });
            }
        }
        next.emplace(key, std::move(values));
    }
    _snapshot = std::move(next);
}

void SpellProvenance::Finish()
{
    _snapshot = {};
}

std::vector<SpellInfoField> SpellProvenance::Describe(SpellInfo const& spell) const
{
    std::vector<ListedField> listed = ListFields(spell);
    std::vector<SpellInfoField> fields;
    fields.reserve(listed.size());
    if (!_recorded)
    {
        for (ListedField& entry : listed)
            fields.push_back(std::move(entry.Field));
        return fields;
    }

    History const* history = nullptr;
    auto found = _histories.find(SpellKey(spell));
    if (found != _histories.end())
        history = &found->second;

    for (ListedField& entry : listed)
    {
        SpellInfoField field = std::move(entry.Field);
        SpellLayer layer = history ? history->BaseLayer : SpellLayer::Db2;
        uint16 source = history ? history->BaseSource : FieldTable;
        ValueKind kind = ShapeOf(entry.Index).Kind;
        if (history)
        {
            for (Change const& change : history->Changes)
            {
                if (change.Field != entry.Index)
                    continue;
                if (change.HadPrevious)
                    field.Below.push_back({ .Layer = layer, .Source = std::string(SourceName(source, entry.Index)), .Value = Format(kind, change.Previous) });
                layer = change.Layer;
                source = change.Source;
            }
        }
        field.Layer = layer;
        field.Source = std::string(SourceName(source, entry.Index));
        fields.push_back(std::move(field));
    }
    return fields;
}
