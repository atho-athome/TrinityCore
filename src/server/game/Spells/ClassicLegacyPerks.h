// Classic 1.60 (WoW Forever) Legacy perks shared by more than one place in the core and the scripts. Pure data, no server types.
#pragma once

#include <cstdint>

namespace ClassicLegacyPerks
{
    // Conquering Hero 1225506 and Second Chance 1225508: "effects gained from celebrating the defeat of bosses". The world buffs the
    // server casts on a boss kill (Rallying Cry of the Dragonslayer for Onyxia and Nefarian, Warchief's Blessing for Rend, Spirit of
    // Zandalar for Hakkar, Might of Stormwind for the Alliance's Rend head) and the client's copies of them.
    constexpr bool IsBossCelebrationBuff(uint32_t spellId)
    {
        switch (spellId)
        {
            case 22888: case 355363: case 1304452:      // Rallying Cry of the Dragonslayer
            case 16609: case 355366: case 1304594:      // Warchief's Blessing
            case 460939: case 460940: case 1304678:     // Might of Stormwind
            case 24425:                                 // Spirit of Zandalar
                return true;
            default:
                return false;
        }
    }

    // The Quick and the Dead 1225500 (hotfix 2025-11-25): these spells are not "helpful" by the core's positivity test (Shadowform
    // and Moonkin Form carry a negative damage-taken/threat part, Travel Form and Trueshot Aura a shapeshift/area part) but cost
    // nothing during the perk too. All ranks of the 71139 client.
    constexpr bool IsQuickAndTheDeadExtraFreeSpell(uint32_t spellId)
    {
        switch (spellId)
        {
            case 15473:                                 // Shadowform
            case 24858:                                 // Moonkin Form
            case 783:                                   // Travel Form
            case 19506: case 20905: case 20906:         // Trueshot Aura ranks 1-3
            case 1299346: case 1299348:                 // Trueshot Aura (Classic 1.60 low level ranks)
                return true;
            default:
                return false;
        }
    }

    constexpr uint32_t CONQUERING_HERO              = 1225506;  // effect 0: duration percent
    constexpr uint32_t SECOND_CHANCE                = 1225508;
    constexpr uint32_t SECOND_CHANCE_USED           = 1262777;  // death persistent, infinite: the boss buffs already survived a death
}
