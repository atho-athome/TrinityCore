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

#include "tc_catch2.h"

#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellProvenance.h"
#include <algorithm>
#include <memory>

namespace
{
struct SpellRecords
{
    SpellNameEntry Name{};
    SpellMiscEntry Misc{};
    SpellCooldownsEntry Cooldowns{};
    SpellEffectEntry Effect{};
    SpellCastTimesEntry CastTime{};
    SpellRangeEntry Range{};
    SpellRadiusEntry Radius{};

    explicit SpellRecords(uint32 id)
    {
        Name.ID = Misc.SpellID = Cooldowns.SpellID = Effect.SpellID = id;
        Misc.Attributes[0] = 0x100;
        Misc.Attributes[1] = 0x4;
        Cooldowns.RecoveryTime = 8000;
        Effect.Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
        Effect.EffectBasePoints = 1.0f;
        Effect.EffectTriggerSpell = 12;
        CastTime.Base = 0;
        Range.RangeMax = { 100.0f, 50000.0f };
        Radius.RadiusMax = 7.5f;
    }

    std::unique_ptr<SpellInfo> Build() const
    {
        SpellInfoLoadHelper load;
        load.Misc = &Misc;
        load.Cooldowns = &Cooldowns;
        load.Effects[0] = &Effect;
        auto info = std::make_unique<SpellInfo>(&Name, DIFFICULTY_NONE, load);
        info->CastTimeEntry = &CastTime;
        info->RangeEntry = &Range;
        const_cast<SpellEffectInfo&>(info->GetEffect(EFFECT_0)).TargetARadiusEntry = &Radius;
        return info;
    }
};

SpellInfoField const& FieldNamed(std::vector<SpellInfoField> const& fields, std::string_view name)
{
    auto field = std::ranges::find(fields, name, &SpellInfoField::Name);
    REQUIRE(field != fields.end());
    return *field;
}

bool HasField(std::vector<SpellInfoField> const& fields, std::string_view name)
{
    return std::ranges::find(fields, name, &SpellInfoField::Name) != fields.end();
}

SpellEffectInfo& EffectOf(SpellInfo& spell, uint32 index)
{
    return const_cast<SpellEffectInfo&>(spell.GetEffect(SpellEffIndex(index)));
}
}

TEST_CASE("The spell field extractor names the final values with resolved cast time, range and radius", "[admin][spell_provenance]")
{
    SpellRecords records(13439);
    records.CastTime.Base = 1500;
    std::unique_ptr<SpellInfo> spell = records.Build();

    std::vector<SpellInfoField> fields = SpellInfoFields(*spell);

    CHECK(FieldNamed(fields, "castTimeMs").Value == "1500");
    CHECK(FieldNamed(fields, "rangeMax").Value == "100");
    CHECK(FieldNamed(fields, "rangeMaxFriend").Value == "50000");
    CHECK(FieldNamed(fields, "durationMs").Value == "0");
    CHECK(FieldNamed(fields, "recoveryTime").Value == "8000");
    CHECK(FieldNamed(fields, "attributes").Value == "256");
    CHECK(FieldNamed(fields, "attributesEx").Value == "4");
    CHECK(FieldNamed(fields, "effects[0].effect").Value == "2");
    CHECK(FieldNamed(fields, "effects[0].basePoints").Value == "1");
    CHECK(FieldNamed(fields, "effects[0].triggerSpell").Value == "12");
    CHECK(FieldNamed(fields, "effects[0].radiusMax").Value == "7.5");
    CHECK(FieldNamed(fields, "castTimeMs").Layer == SpellLayer::Unspecified);
    CHECK(FieldNamed(fields, "castTimeMs").Source.empty());
    CHECK(FieldNamed(fields, "castTimeMs").Below.empty());
    CHECK_FALSE(HasField(fields, "effects[1].effect"));
    CHECK_FALSE(HasField(fields, "powerCosts[0].manaCost"));
    CHECK_FALSE(HasField(fields, "reagent[0]"));

    std::vector<std::string> names;
    for (SpellInfoField const& field : fields)
        names.push_back(field.Name);
    CHECK(std::ranges::find(names, "attributes") < std::ranges::find(names, "effects[0].effect"));
}

TEST_CASE("A field no layer changed stays DB2 with its DB2 table and nothing below", "[admin][spell_provenance]")
{
    SpellRecords records(13439);
    std::unique_ptr<SpellInfo> spell = records.Build();

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, { spell.get() });
    provenance.Record(SpellLayer::Correction, "LoadSpellInfoCorrections", { spell.get() });

    std::vector<SpellInfoField> fields = provenance.Describe(*spell);
    SpellInfoField const& castTime = FieldNamed(fields, "castTimeMs");
    CHECK(castTime.Value == "0");
    CHECK(castTime.Layer == SpellLayer::Db2);
    CHECK(castTime.Source == "spell_cast_times");
    CHECK(castTime.Below.empty());
    CHECK(FieldNamed(fields, "attributes").Source == "spell_misc");
    CHECK(FieldNamed(fields, "recoveryTime").Source == "spell_cooldowns");
    CHECK(FieldNamed(fields, "effects[0].basePoints").Source == "spell_effect");
    CHECK(FieldNamed(fields, "effects[0].radiusMax").Source == "spell_radius");
    CHECK(FieldNamed(fields, "rangeMax").Source == "spell_range");
}

TEST_CASE("A hotfix of a spell effect names the hotfix and keeps the DB2 value below", "[admin][spell_provenance]")
{
    SpellRecords file(20574);
    std::unique_ptr<SpellInfo> fromFile = file.Build();
    SpellRecords hotfixed(20574);
    hotfixed.Effect.EffectBasePoints = 5.0f;
    std::unique_ptr<SpellInfo> loaded = hotfixed.Build();

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, { fromFile.get() });
    provenance.Record(SpellLayer::Hotfix, {}, { loaded.get() });

    SpellInfoField const& basePoints = FieldNamed(provenance.Describe(*loaded), "effects[0].basePoints");
    CHECK(basePoints.Value == "5");
    CHECK(basePoints.Layer == SpellLayer::Hotfix);
    CHECK(basePoints.Source == "spell_effect");
    REQUIRE(basePoints.Below.size() == 1);
    CHECK(basePoints.Below[0].Layer == SpellLayer::Db2);
    CHECK(basePoints.Below[0].Source == "spell_effect");
    CHECK(basePoints.Below[0].Value == "1");
    CHECK(FieldNamed(provenance.Describe(*loaded), "effects[0].triggerSpell").Layer == SpellLayer::Db2);
}

TEST_CASE("A spell only the hotfix tables have is hotfix in every field", "[admin][spell_provenance]")
{
    SpellRecords records(1400001);
    std::unique_ptr<SpellInfo> spell = records.Build();

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, {});
    provenance.Record(SpellLayer::Hotfix, {}, { spell.get() });

    SpellInfoField const& attributes = FieldNamed(provenance.Describe(*spell), "attributes");
    CHECK(attributes.Layer == SpellLayer::Hotfix);
    CHECK(attributes.Source == "spell_misc");
    CHECK(attributes.Below.empty());
}

TEST_CASE("A serverside spell is serverside in every field until a later layer changes one", "[admin][spell_provenance]")
{
    SpellRecords records(1500000);
    std::unique_ptr<SpellInfo> spell = records.Build();

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, {});
    provenance.Record(SpellLayer::Hotfix, {}, {});
    provenance.Record(SpellLayer::Serverside, "serverside_spell", { spell.get() });
    spell->AttributesEx5 = 0x40;
    provenance.Record(SpellLayer::Correction, "LoadSpellInfoCorrections", { spell.get() });

    std::vector<SpellInfoField> fields = provenance.Describe(*spell);
    CHECK(FieldNamed(fields, "attributes").Layer == SpellLayer::Serverside);
    CHECK(FieldNamed(fields, "attributes").Source == "serverside_spell");
    SpellInfoField const& attributesEx5 = FieldNamed(fields, "attributesEx5");
    CHECK(attributesEx5.Value == "64");
    CHECK(attributesEx5.Layer == SpellLayer::Correction);
    REQUIRE(attributesEx5.Below.size() == 1);
    CHECK(attributesEx5.Below[0].Layer == SpellLayer::Serverside);
    CHECK(attributesEx5.Below[0].Source == "serverside_spell");
    CHECK(attributesEx5.Below[0].Value == "0");
}

TEST_CASE("A correction of the range names LoadSpellInfoCorrections and the DB2 range below", "[admin][spell_provenance]")
{
    SpellRecords records(403196);
    records.Range.RangeMax = { 50000.0f, 50000.0f };
    std::unique_ptr<SpellInfo> spell = records.Build();
    SpellRangeEntry melee{};
    melee.RangeMax = { 5.0f, 5.0f };

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, { spell.get() });
    provenance.Record(SpellLayer::Hotfix, {}, { spell.get() });
    provenance.Record(SpellLayer::Serverside, "serverside_spell", { spell.get() });
    spell->RangeEntry = &melee;
    provenance.Record(SpellLayer::Correction, "LoadSpellInfoCorrections", { spell.get() });

    SpellInfoField const& rangeMax = FieldNamed(provenance.Describe(*spell), "rangeMax");
    CHECK(rangeMax.Value == "5");
    CHECK(rangeMax.Layer == SpellLayer::Correction);
    CHECK(rangeMax.Source == "LoadSpellInfoCorrections");
    REQUIRE(rangeMax.Below.size() == 1);
    CHECK(rangeMax.Below[0].Layer == SpellLayer::Db2);
    CHECK(rangeMax.Below[0].Source == "spell_range");
    CHECK(rangeMax.Below[0].Value == "50000");
}

TEST_CASE("Each Classic table names itself and every layer that set the field before stays below, bottom up", "[admin][spell_provenance]")
{
    SpellRecords records(13439);
    std::unique_ptr<SpellInfo> spell = records.Build();
    SpellCastTimesEntry corrected{};
    corrected.Base = 1000;
    SpellCastTimesEntry classic{};
    classic.Base = 1500;

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, { spell.get() });
    spell->CastTimeEntry = &corrected;
    provenance.Record(SpellLayer::Correction, "LoadSpellInfoCorrections", { spell.get() });
    spell->CastTimeEntry = &classic;
    provenance.Record(SpellLayer::Classic, "classic_spell_info", { spell.get() });
    spell->AttributesEx |= 0x44;
    provenance.Record(SpellLayer::Classic, "classic_spell_twin", { spell.get() });
    EffectOf(*spell, 0).ApplyAuraName = SPELL_AURA_PERIODIC_DAMAGE;
    provenance.Record(SpellLayer::Classic, "classic_spell_effect", { spell.get() });
    EffectOf(*spell, 0).BonusCoefficientFromAP = 0.25f;
    provenance.Record(SpellLayer::Classic, "forever_spell_ap_share", { spell.get() });
    spell->AttributesCu |= SPELL_ATTR0_CU_SHARE_DAMAGE;
    provenance.Record(SpellLayer::Correction, "LoadSpellInfoCustomAttributes", { spell.get() });
    provenance.Finish();

    std::vector<SpellInfoField> fields = provenance.Describe(*spell);
    SpellInfoField const& castTime = FieldNamed(fields, "castTimeMs");
    CHECK(castTime.Value == "1500");
    CHECK(castTime.Layer == SpellLayer::Classic);
    CHECK(castTime.Source == "classic_spell_info");
    REQUIRE(castTime.Below.size() == 2);
    CHECK(castTime.Below[0].Layer == SpellLayer::Db2);
    CHECK(castTime.Below[0].Source == "spell_cast_times");
    CHECK(castTime.Below[0].Value == "0");
    CHECK(castTime.Below[1].Layer == SpellLayer::Correction);
    CHECK(castTime.Below[1].Source == "LoadSpellInfoCorrections");
    CHECK(castTime.Below[1].Value == "1000");

    CHECK(FieldNamed(fields, "attributesEx").Source == "classic_spell_twin");
    CHECK(FieldNamed(fields, "attributesEx").Below[0].Value == "4");
    CHECK(FieldNamed(fields, "effects[0].applyAuraName").Source == "classic_spell_effect");
    CHECK(FieldNamed(fields, "effects[0].applyAuraName").Value == std::to_string(SPELL_AURA_PERIODIC_DAMAGE));
    CHECK(FieldNamed(fields, "effects[0].bonusCoefficientFromAp").Source == "forever_spell_ap_share");
    CHECK(FieldNamed(fields, "effects[0].bonusCoefficientFromAp").Value == "0.25");
    CHECK(FieldNamed(fields, "attributesCu").Layer == SpellLayer::Correction);
    CHECK(FieldNamed(fields, "attributesCu").Source == "LoadSpellInfoCustomAttributes");
    CHECK(FieldNamed(fields, "recoveryTime").Layer == SpellLayer::Db2);
}

TEST_CASE("Without recording no spell has a layer", "[admin][spell_provenance]")
{
    SpellRecords records(13439);
    std::unique_ptr<SpellInfo> spell = records.Build();

    SpellProvenance provenance;
    std::vector<SpellInfoField> fields = provenance.Describe(*spell);

    CHECK(FieldNamed(fields, "castTimeMs").Value == "0");
    CHECK(std::ranges::all_of(fields, [](SpellInfoField const& field)
    {
        return field.Layer == SpellLayer::Unspecified && field.Source.empty() && field.Below.empty();
    }));
}

TEST_CASE("Spell provenance is recorded only when the admin interface is enabled at startup", "[admin][spell_provenance]")
{
    SpellMgr::instance()->FinishSpellProvenance();
    CHECK(SpellMgr::instance()->GetSpellProvenance() == nullptr);
    SpellMgr::instance()->RecordSpellProvenance(SpellLayer::Correction, "LoadSpellInfoCorrections");
    CHECK(SpellMgr::instance()->GetSpellProvenance() == nullptr);
}

TEST_CASE("The vanilla value and cost of a legacy spell are extra Classic fields over the SpellInfo value", "[admin][spell_provenance]")
{
    SpellRecords records(13439);
    std::unique_ptr<SpellInfo> spell = records.Build();
    SpellPowerEntry mana{};
    mana.PowerType = POWER_MANA;
    mana.ManaCost = 25;
    spell->PowerCosts[0] = &mana;

    SpellProvenance provenance;
    provenance.Record(SpellLayer::Db2, {}, { spell.get() });
    std::vector<SpellInfoField> fields = provenance.Describe(*spell);

    ClassicSpellValue::Value value;
    value.BasePoints = 75;
    value.DieSides = 13;
    value.PointsPerLevel = 1.5f;
    ClassicSpellValue::Cost cost{ .ManaCost = 30, .ManaCostPct = 0 };
    AddClassicRuntimeFields(fields, { .Values = { { 0u, value } }, .Cost = &cost }, true);

    CHECK(FieldNamed(fields, "powerCosts[0].manaCost").Value == "25");
    SpellInfoField const& basePoints = FieldNamed(fields, "effects[0].classicBasePoints");
    CHECK(basePoints.Value == "75");
    CHECK(basePoints.Layer == SpellLayer::Classic);
    CHECK(basePoints.Source == "classic_spell_value");
    REQUIRE(basePoints.Below.size() == 1);
    CHECK(basePoints.Below[0].Layer == SpellLayer::Db2);
    CHECK(basePoints.Below[0].Source == "spell_effect");
    CHECK(basePoints.Below[0].Value == "1");
    CHECK(FieldNamed(fields, "effects[0].classicDieSides").Value == "13");
    CHECK(FieldNamed(fields, "effects[0].classicDieSides").Below.empty());
    CHECK(FieldNamed(fields, "effects[0].classicPointsPerLevel").Value == "1.5");
    CHECK_FALSE(HasField(fields, "effects[0].classicBonusCoefficient"));
    SpellInfoField const& manaCost = FieldNamed(fields, "manaCost");
    CHECK(manaCost.Value == "30");
    CHECK(manaCost.Source == "classic_spell_cost");
    REQUIRE(manaCost.Below.size() == 1);
    CHECK(manaCost.Below[0].Source == "spell_power");
    CHECK(manaCost.Below[0].Value == "25");
    CHECK(FieldNamed(fields, "manaCostPct").Value == "0");

    std::vector<SpellInfoField> plain = SpellInfoFields(*spell);
    AddClassicRuntimeFields(plain, { .Values = { { 0u, value } }, .Cost = &cost }, false);
    CHECK(FieldNamed(plain, "manaCost").Layer == SpellLayer::Unspecified);
    CHECK(FieldNamed(plain, "manaCost").Below.empty());
}
