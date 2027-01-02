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

/** \file
    \ingroup world
*/

#include "DayCycle.h"
#include "GameTime.h"
#include "Weather.h"
#include "Log.h"
#include "Map.h"
#include "MiscPackets.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "Util.h"
#include "World.h"
#include <algorithm>
#include <array>
#include <cmath>

uint32 GetClientWeatherId(WeatherState state)
{
    switch (state)
    {
        // live sends 1 at intensity 0 for clear weather, also on entering a zone that has none (565 in a few Eastern Kingdoms zones)
        case WEATHER_STATE_FINE:             return 1;
        case WEATHER_STATE_LIGHT_RAIN:       return 625;
        case WEATHER_STATE_MEDIUM_RAIN:      return 579;
        case WEATHER_STATE_HEAVY_RAIN:       return 580; // live 71037 heavy rain (586 is rain with thunder)
        case WEATHER_STATE_LIGHT_SNOW:       return 628; // live 71037 snow ids (Dun Morogh, Loch Modan)
        case WEATHER_STATE_MEDIUM_SNOW:      return 629;
        case WEATHER_STATE_HEAVY_SNOW:       return 630;
        // live sandstorm ids (captures 12-01..12-11): Badlands 598 at intensity 0.53-0.55 and 632 at 0.81, Silithus 598 at 0.58.
        // No light one was seen; it takes 598 (INFERRED). The old 592/600/602 were snow in this client (Discord 12-15: snow in
        // Badlands and Tanaris).
        case WEATHER_STATE_LIGHT_SANDSTORM:  return 598;
        case WEATHER_STATE_MEDIUM_SANDSTORM: return 598;
        case WEATHER_STATE_HEAVY_SANDSTORM:  return 632;
        case WEATHER_STATE_THUNDERS:         return 584;
        // Overhaul states. These ids are client Weather.db2 rows already checked against live 1.60.1.71542 captures.
        case WEATHER_STATE_PRE_STORM:        return 581;
        case WEATHER_STATE_THUNDER_LIGHT:    return 585;
        case WEATHER_STATE_THUNDER_HEAVY:    return 586;
        case WEATHER_STATE_BLIZZARD:         return 631;
        case WEATHER_STATE_OVERHAUL_HEAVY_RAIN: return WEATHER_OVERHAUL_HEAVY_RAIN_ROW;
        default:                             return state;
    }
}

namespace
{
    struct OverhaulRowInfo
    {
        uint32 RowId;
        float Intensity;
        bool BakedThunder;
        WeatherState LegacyState;
        WeatherType LegacyType;
        char const* Name;
    };

    // Raw client Weather.db2 rows used by the overhaul. Row 1 is clear and handled separately because
    // WeatherState value 1 is the legacy FOG state.
    constexpr OverhaulRowInfo OverhaulRowTable[] =
    {
        { 487, 0.50f, true,  WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "ashfall" },
        { 523, 1.00f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "sparkles" },
        { 524, 0.50f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "coastal breeze" },
        { 525, 1.00f, false, WEATHER_STATE_FOG,              WEATHER_TYPE_FINE,     "creeping mist" },
        { 528, 0.60f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "ember wind" },
        { 529, 0.50f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "rising wind" },
        { 538, 0.85f, false, WEATHER_STATE_FOG,              WEATHER_TYPE_FINE,     "fog" },
        { 560, 0.50f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "leaf fall" },
        { 567, 1.00f, false, WEATHER_STATE_HEAVY_SNOW,       WEATHER_TYPE_SNOW,     "driving snow" },
        { 569, 0.95f, false, WEATHER_STATE_HEAVY_RAIN,       WEATHER_TYPE_RAIN,     "heavy rain" },
        { 579, 0.65f, false, WEATHER_STATE_MEDIUM_RAIN,      WEATHER_TYPE_RAIN,     "medium rain" },
        { 581, 1.00f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "overcast" },
        { 585, 0.60f, false, WEATHER_STATE_THUNDERS,         WEATHER_TYPE_THUNDERS, "light thunderstorm" },
        { 586, 0.95f, false, WEATHER_STATE_THUNDERS,         WEATHER_TYPE_THUNDERS, "heavy thunderstorm" },
        { 589, 0.75f, true,  WEATHER_STATE_LIGHT_SNOW,       WEATHER_TYPE_SNOW,     "thundersnow mist" },
        { 590, 1.00f, false, WEATHER_STATE_MEDIUM_SNOW,      WEATHER_TYPE_SNOW,     "medium snow" },
        { 598, 0.55f, false, WEATHER_STATE_MEDIUM_SANDSTORM, WEATHER_TYPE_STORM,    "sandstorm" },
        { 599, 0.30f, false, WEATHER_STATE_LIGHT_SANDSTORM,  WEATHER_TYPE_STORM,    "very light sandstorm" },
        { 600, 0.50f, false, WEATHER_STATE_LIGHT_SANDSTORM,  WEATHER_TYPE_STORM,    "light sandstorm" },
        { 601, 0.75f, false, WEATHER_STATE_MEDIUM_SANDSTORM, WEATHER_TYPE_STORM,    "sandstorm" },
        { 602, 1.00f, false, WEATHER_STATE_HEAVY_SANDSTORM,  WEATHER_TYPE_STORM,    "extreme sandstorm" },
        { 603, 0.75f, false, WEATHER_STATE_MEDIUM_SANDSTORM, WEATHER_TYPE_STORM,    "dust wall" },
        { 613, 1.00f, true,  WEATHER_STATE_FOG,              WEATHER_TYPE_FINE,     "storm mist" },
        { 620, 1.00f, false, WEATHER_STATE_FOG,              WEATHER_TYPE_FINE,     "firefly mist" },
        { 624, 1.00f, false, WEATHER_STATE_FINE,             WEATHER_TYPE_FINE,     "fireflies" },
        { 625, 0.40f, false, WEATHER_STATE_LIGHT_RAIN,       WEATHER_TYPE_RAIN,     "light rain" },
        { 626, 1.00f, true,  WEATHER_STATE_FOG,              WEATHER_TYPE_FINE,     "mountain mist" },
        { 628, 0.50f, false, WEATHER_STATE_LIGHT_SNOW,       WEATHER_TYPE_SNOW,     "light snow" },
        { 629, 0.75f, false, WEATHER_STATE_MEDIUM_SNOW,      WEATHER_TYPE_SNOW,     "medium snow" },
        { 630, 1.00f, false, WEATHER_STATE_HEAVY_SNOW,       WEATHER_TYPE_SNOW,     "heavy snow" },
        { 631, 1.00f, false, WEATHER_STATE_HEAVY_SNOW,       WEATHER_TYPE_SNOW,     "blizzard" },
        { 632, 0.85f, false, WEATHER_STATE_HEAVY_SANDSTORM,  WEATHER_TYPE_STORM,    "heavy sandstorm" },
        { 634, 0.85f, false, WEATHER_STATE_FOG,              WEATHER_TYPE_SNOW,     "freezing fog" },
        { 635, 0.85f, true,  WEATHER_STATE_LIGHT_SNOW,       WEATHER_TYPE_SNOW,     "light thundersnow" }
    };

    OverhaulRowInfo const* FindOverhaulRow(uint32 rowId)
    {
        for (OverhaulRowInfo const& row : OverhaulRowTable)
            if (row.RowId == rowId)
                return &row;
        return nullptr;
    }

    float RowIntensity(uint32 rowId)
    {
        if (rowId == 1)
            return 0.0f;
        if (OverhaulRowInfo const* row = FindOverhaulRow(rowId))
            return row->Intensity;
        return 0.0f;
    }

    WeatherType LegacyWeatherTypeForRow(uint32 rowId)
    {
        if (rowId == 1)
            return WEATHER_TYPE_FINE;
        if (OverhaulRowInfo const* row = FindOverhaulRow(rowId))
            return row->LegacyType;
        return WEATHER_TYPE_FINE;
    }

    char const* OverhaulRowName(uint32 rowId)
    {
        if (rowId == 1)
            return "fine";
        if (OverhaulRowInfo const* row = FindOverhaulRow(rowId))
            return row->Name;
        return "fine";
    }

    WeatherState LegacyStateForRow(uint32 rowId)
    {
        if (rowId == 1)
            return WEATHER_STATE_FINE;
        if (OverhaulRowInfo const* row = FindOverhaulRow(rowId))
            return row->LegacyState;
        return WEATHER_STATE_FINE;
    }

    WeatherType LegacyWeatherTypeForPhase(WeatherPhase phase)
    {
        return LegacyWeatherTypeForRow(GetOverhaulWeatherState(phase));
    }

    WeatherEpisodeKind EpisodeKindForPhase(WeatherPhase phase)
    {
        switch (phase)
        {
            case WeatherPhase::PreStorm:
            case WeatherPhase::LightRain:
            case WeatherPhase::MediumRain:
            case WeatherPhase::HeavyRain:
                return WeatherEpisodeKind::Rain;
            case WeatherPhase::ThunderLight:
            case WeatherPhase::ThunderHeavy:
                return WeatherEpisodeKind::Thunderstorm;
            case WeatherPhase::LightSnow:
            case WeatherPhase::MediumSnow:
            case WeatherPhase::HeavySnow:
            case WeatherPhase::Blizzard:
                return WeatherEpisodeKind::Snow;
            case WeatherPhase::LightSand:
            case WeatherPhase::MediumSand:
            case WeatherPhase::HeavySand:
                return WeatherEpisodeKind::Sandstorm;
            case WeatherPhase::Clear:
            default:
                return WeatherEpisodeKind::None;
        }
    }

    constexpr uint8 WeightRare = 3;
    constexpr uint8 WeightLow = 8;
    constexpr uint8 WeightMedium = 18;
    constexpr uint8 WeightHigh = 32;
    constexpr uint8 ThunderRare = 5;
    constexpr uint8 ThunderLow = 12;
    constexpr uint8 ThunderMedium = 25;
    constexpr uint8 ThunderHigh = 35;

    std::array<WeatherProfile, 27> BuildWeatherProfiles()
    {
        std::array<WeatherProfile, 27> profiles{};
        auto at = [&profiles](WeatherProfileId id) -> WeatherProfile&
        {
            return profiles[size_t(id)];
        };

        {
            WeatherProfile& p = at(WeatherProfileId::Legacy);
            p.Id = WeatherProfileId::Legacy;
            p.Name = "Legacy";
            p.ThunderChance = 20;
            p.BlizzardChance = 25;
            p.MaxSandPeak = 2;
            p.MaxSnowPeak = 3;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::AlpineSnow);
            p.Id = WeatherProfileId::AlpineSnow;
            p.Name = "AlpineSnow";
            p.RainWeight = WeightLow;
            p.ThunderChance = ThunderLow;
            p.FogWeight = WeightHigh;
            p.SnowWeight = WeightHigh;
            p.BlizzardChance = 30;
            p.ThundersnowChance = 12;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 3;
            p.FogCoastal = WeightMedium;
            p.FogStormMist = WeightRare;
            p.FogMountainMist = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::MountainForestHyjal);
            p.Id = WeatherProfileId::MountainForestHyjal;
            p.Name = "MountainForestHyjal";
            p.RainWeight = WeightMedium;
            p.ThunderChance = ThunderLow;
            p.AllowHeavyThunder = false;
            p.FogWeight = WeightHigh;
            p.SnowWeight = WeightMedium;
            p.BlizzardChance = 12;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 3;
            p.FogCoastal = WeightHigh;
            p.FogMountainMist = WeightHigh;
            p.FogFireflyMist = WeightMedium;
            p.FirefliesDay = WeightLow;
            p.FirefliesDusk = WeightMedium;
            p.FirefliesNight = WeightMedium;
            p.AllowDayFireflies = true;
            p.SparklesNight = WeightMedium;
            p.LeafFall = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::GentleElven);
            p.Id = WeatherProfileId::GentleElven;
            p.Name = "GentleElven";
            p.RainWeight = WeightMedium;
            p.ThunderChance = 0;
            p.AllowHeavyThunder = false;
            p.AllowHeavyRain = false;
            p.DryWeight = WeightRare;
            p.FogWeight = WeightMedium;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogCreeping = WeightLow;
            p.FogFireflyMist = WeightMedium;
            p.SparklesNight = WeightHigh;
            p.FirefliesDay = WeightMedium;
            p.FirefliesDusk = WeightHigh;
            p.FirefliesNight = WeightHigh;
            p.AllowDayFireflies = true;
            p.LeafFall = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::ElvenMarsh);
            p.Id = WeatherProfileId::ElvenMarsh;
            p.Name = "ElvenMarsh";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderRare;
            p.AllowHeavyThunder = false;
            p.AllowHeavyRain = false;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightHigh;
            p.FogStormMist = WeightRare;
            p.FogSheltered = WeightRare;
            p.SparklesNight = WeightHigh;
            p.FirefliesDay = WeightMedium;
            p.FirefliesDusk = WeightHigh;
            p.FirefliesNight = WeightHigh;
            p.AllowDayFireflies = true;
            p.LeafFall = WeightMedium;
            p.CoastalBreeze = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::TemperateForest);
            p.Id = WeatherProfileId::TemperateForest;
            p.Name = "TemperateForest";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightMedium;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogSheltered = WeightRare;
            p.FirefliesNight = WeightLow;
            p.LeafFall = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::HighlandForest);
            p.Id = WeatherProfileId::HighlandForest;
            p.Name = "HighlandForest";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogMountainMist = WeightMedium;
            p.FogWind = WeightMedium;
            p.FogSheltered = WeightRare;
            p.FirefliesNight = WeightLow;
            p.LeafFall = WeightLow;
            p.CoastalBreeze = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::MountainWild);
            p.Id = WeatherProfileId::MountainWild;
            p.Name = "MountainWild";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.SandWeight = WeightLow;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogCreeping = WeightRare;
            p.FogMountainMist = WeightHigh;
            p.FogWind = WeightHigh;
            p.FirefliesNight = WeightLow;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::AutumnCoast);
            p.Id = WeatherProfileId::AutumnCoast;
            p.Name = "AutumnCoast";
            p.RainWeight = WeightMedium;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightMedium;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogWind = WeightMedium;
            p.FogStormMist = WeightLow;
            p.FogDarkSquall = WeightRare;
            p.SparklesNight = WeightMedium;
            p.FirefliesNight = WeightLow;
            p.LeafFall = WeightHigh;
            p.CoastalBreeze = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::CoastalFarms);
            p.Id = WeatherProfileId::CoastalFarms;
            p.Name = "CoastalFarms";
            p.RainWeight = WeightMedium;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightMedium;
            p.FogWeight = WeightMedium;
            p.SandWeight = WeightLow;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogDarkSquall = WeightRare;
            p.FirefliesNight = WeightLow;
            p.LeafFall = WeightLow;
            p.CoastalBreeze = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::RiverCoast);
            p.Id = WeatherProfileId::RiverCoast;
            p.Name = "RiverCoast";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightHigh;
            p.FogCreeping = WeightMedium;
            p.FogStormMist = WeightMedium;
            p.FogDarkSquall = WeightRare;
            p.FogSheltered = WeightRare;
            p.FirefliesNight = WeightMedium;
            p.LeafFall = WeightMedium;
            p.CoastalBreeze = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::HighlandCoast);
            p.Id = WeatherProfileId::HighlandCoast;
            p.Name = "HighlandCoast";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.SandWeight = WeightLow;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogMountainMist = WeightMedium;
            p.FogWind = WeightHigh;
            p.FirefliesNight = WeightLow;
            p.LeafFall = WeightLow;
            p.CoastalBreeze = WeightMedium;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::HighlandMeadow);
            p.Id = WeatherProfileId::HighlandMeadow;
            p.Name = "HighlandMeadow";
            p.RainWeight = 24;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.SandWeight = WeightLow;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogCreeping = WeightRare;
            p.FogMountainMist = WeightMedium;
            p.FirefliesNight = WeightMedium;
            p.LeafFall = WeightLow;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::CoastalMarsh);
            p.Id = WeatherProfileId::CoastalMarsh;
            p.Name = "CoastalMarsh";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogBreezeLead = true;
            p.FogCoastal = WeightHigh;
            p.FogCreeping = WeightMedium;
            p.FogStormMist = WeightMedium;
            p.FogWind = WeightMedium;
            p.FogDarkSquall = WeightRare;
            p.FogSheltered = WeightRare;
            p.FirefliesNight = WeightMedium;
            p.CoastalBreeze = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::BlightedCoast);
            p.Id = WeatherProfileId::BlightedCoast;
            p.Name = "BlightedCoast";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogCreeping = WeightHigh;
            p.FogStormMist = WeightMedium;
            p.FogDarkSquall = WeightLow;
            p.FogSheltered = WeightRare;
            p.FirefliesNight = WeightLow;
            p.CoastalBreeze = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::BlightedForest);
            p.Id = WeatherProfileId::BlightedForest;
            p.Name = "BlightedForest";
            p.RainWeight = WeightMedium;
            p.ThunderChance = ThunderMedium;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCreeping = WeightHigh;
            p.FogStormMist = 24;
            p.FogSheltered = WeightRare;
            p.FirefliesNight = WeightLow; // Duskwood's night fireflies; other blighted forests have the same rare low weight.
        }
        {
            WeatherProfile& p = at(WeatherProfileId::HauntedHighland);
            p.Id = WeatherProfileId::HauntedHighland;
            p.Name = "HauntedHighland";
            p.RainWeight = WeightLow;
            p.ThunderChance = ThunderLow;
            p.DryWeight = WeightHigh;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCreeping = WeightHigh;
            p.FogStormMist = 24;
            p.FogMountainMist = WeightMedium;
            p.FogWind = WeightMedium;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::HauntedArcane);
            p.Id = WeatherProfileId::HauntedArcane;
            p.Name = "HauntedArcane";
            p.RainWeight = 12;
            p.ThunderChance = ThunderLow;
            p.AllowHeavyThunder = false;
            p.AllowHeavyRain = false;
            p.DryWeight = WeightMedium;
            p.FogWeight = WeightHigh;
            p.SandWeight = WeightLow;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightMedium;
            p.FogCreeping = WeightHigh;
            p.FogStormMist = WeightRare;
            p.FogSheltered = WeightRare;
            p.SparklesDay = WeightLow;
            p.SparklesDusk = WeightMedium;
            p.SparklesNight = WeightHigh;
            p.FirefliesNight = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::AridFlat);
            p.Id = WeatherProfileId::AridFlat;
            p.Name = "AridFlat";
            p.RainWeight = WeightLow;
            p.ThunderChance = ThunderLow;
            p.DryWeight = 24;
            p.SandWeight = WeightMedium;
            p.MaxSandPeak = 3;
            p.MaxSnowPeak = 0;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::DesertSand);
            p.Id = WeatherProfileId::DesertSand;
            p.Name = "DesertSand";
            p.RainWeight = 0;
            p.ThunderChance = 0;
            p.DryWeight = WeightMedium;
            p.SandWeight = WeightHigh;
            p.MaxSandPeak = 4;
            p.MaxSnowPeak = 0;
            p.SandLightningChance = 5;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::Volcanic);
            p.Id = WeatherProfileId::Volcanic;
            p.Name = "Volcanic";
            p.RainWeight = WeightLow;
            p.ThunderChance = ThunderLow;
            p.DryWeight = WeightMedium;
            p.SandWeight = WeightLow;
            p.AshWeight = WeightHigh;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.EmberWind = WeightLow;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::ScarredBadland);
            p.Id = WeatherProfileId::ScarredBadland;
            p.Name = "ScarredBadland";
            p.RainWeight = WeightLow;
            p.ThunderChance = ThunderLow;
            p.DryWeight = WeightHigh;
            p.SandWeight = WeightLow;
            p.MaxSandPeak = 1;
            p.MaxSnowPeak = 0;
            p.EmberWind = WeightMedium;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::JungleCoast);
            p.Id = WeatherProfileId::JungleCoast;
            p.Name = "JungleCoast";
            p.RainWeight = WeightHigh;
            p.ThunderChance = 30;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightHigh;
            p.FogStormMist = WeightMedium;
            p.FogDarkSquall = WeightRare;
            p.FirefliesNight = WeightLow;
            p.CoastalBreeze = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::JungleBasin);
            p.Id = WeatherProfileId::JungleBasin;
            p.Name = "JungleBasin";
            p.RainWeight = WeightHigh;
            p.ThunderChance = 30;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightHigh;
            p.FogStormMist = WeightMedium;
            p.FirefliesNight = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::SkyIsle);
            p.Id = WeatherProfileId::SkyIsle;
            p.Name = "SkyIsle";
            p.RainWeight = WeightHigh;
            p.ThunderChance = ThunderHigh;
            p.DryWeight = WeightLow;
            p.FogWeight = WeightHigh;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightHigh;
            p.FogMountainMist = WeightMedium;
            p.FogWind = WeightMedium;
            p.FogStormMist = WeightLow;
            p.FogDarkSquall = WeightRare;
            p.SparklesNight = WeightMedium;
            p.FirefliesNight = WeightMedium;
            p.LeafFall = WeightMedium;
            p.CoastalBreeze = WeightMedium;
            p.RisingWind = WeightMedium;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::CapitalTemperate);
            p.Id = WeatherProfileId::CapitalTemperate;
            p.Name = "CapitalTemperate";
            p.RainWeight = WeightMedium;
            p.AllowHeavyRain = false;
            p.ThunderChance = ThunderRare;
            p.AllowHeavyThunder = false;
            p.FogWeight = WeightLow;
            p.MaxSandPeak = 0;
            p.MaxSnowPeak = 0;
            p.FogCoastal = WeightLow;
            p.LeafFall = WeightLow;
            p.CoastalBreeze = WeightLow;
        }
        {
            WeatherProfile& p = at(WeatherProfileId::CapitalArid);
            p.Id = WeatherProfileId::CapitalArid;
            p.Name = "CapitalArid";
            p.RainWeight = 0;
            p.ThunderChance = ThunderRare;
            p.AllowHeavyThunder = false;
            p.DryWeight = 24;
            p.SandWeight = WeightMedium;
            p.MaxSandPeak = 2;
            p.MaxSnowPeak = 0;
            p.RisingWind = WeightMedium;
        }

        return profiles;
    }

    std::array<WeatherProfile, 27> const& GetWeatherProfiles()
    {
        static std::array<WeatherProfile, 27> const profiles = BuildWeatherProfiles();
        return profiles;
    }

    struct WeightedEpisode
    {
        WeatherEpisodeKind Kind;
        WeatherEpisodeVariant Variant;
        float Weight;
    };

    float RainSeasonFactor(uint32 rainChance)
    {
        return rainChance == 0 ? 0.0f : std::min(2.0f, float(rainChance) / 25.0f);
    }

    float SnowSeasonFactor(uint32 snowChance)
    {
        return snowChance == 0 ? 0.0f : std::min(2.0f, float(snowChance) / 25.0f);
    }

    float SandSeasonFactor(uint32 stormChance)
    {
        return stormChance == 0 ? 0.0f : std::min(2.0f, float(stormChance) / 25.0f);
    }

    float DerivedSeasonFactor(WeatherSeasonChances const& season)
    {
        uint32 strongest = std::max({ season.rainChance, season.snowChance, season.stormChance });
        return std::clamp(float(strongest) / 25.0f, 0.2f, 2.0f);
    }

    bool IsFireflyTime(WeatherProfile const& profile, int8 shownHour)
    {
        return IsNightShown(shownHour) || profile.AllowDayFireflies;
    }

    bool HasAllowedFogVariant(WeatherProfile const& profile, int8 shownHour)
    {
        uint32 total = uint32(profile.FogCoastal) + profile.FogCreeping + profile.FogStormMist + profile.FogMountainMist
            + profile.FogWind + profile.FogDarkSquall + profile.FogSheltered;
        if (IsFireflyTime(profile, shownHour))
            total += profile.FogFireflyMist;
        return total > 0;
    }

    bool AppendOverhaulStep(WeatherOverhaulMachine& machine, uint32 rowId, float intensity, uint32 ticks, uint32 storm, uint8 cap)
    {
        if (!ticks)
            return true;
        if (storm && IsBakedThunderRow(rowId))
            storm = 0;
        if (storm && !IsValidClientLightningStormId(storm))
            return false;

        uint8 used = 0;
        for (uint8 i = 0; i < machine.StepCount; ++i)
            used += machine.Steps[i].Ticks;
        if (used >= cap)
            return false;
        uint32 remaining = cap - used;
        if (ticks > remaining)
            ticks = remaining;
        if (!ticks || machine.StepCount >= WeatherOverhaulMachine::MaxSteps)
            return false;

        machine.Steps[machine.StepCount++] = { rowId, intensity, uint8(ticks), storm };
        return true;
    }

    void ResetBuildState(WeatherOverhaulMachine& machine)
    {
        machine.StepCount = 0;
        machine.CurrentStep = 0;
        machine.PhaseTicksLeft = 0;
        machine.EpisodeTicks = 0;
        machine.PeakRowId = 1;
        machine.Variant = WeatherEpisodeVariant::Default;
    }

    void BuildThunderstormFull(WeatherOverhaulMachine& machine, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 const cap = WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Thunderstorm;
        machine.Variant = WeatherEpisodeVariant::ThunderstormFull;
        machine.PeakRowId = 586;
        AppendOverhaulStep(machine, 581, 1.00f, 1, 0, cap);
        AppendOverhaulStep(machine, 625, 0.40f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 579, 0.65f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 585, 0.60f, 1, WEATHER_LIGHTNING_STORM_THUNDER_LIGHT, cap);
        AppendOverhaulStep(machine, 586, 0.95f, rng(1, 2), WEATHER_LIGHTNING_STORM_THUNDER_HEAVY, cap);
        AppendOverhaulStep(machine, 585, 0.60f, 1, WEATHER_LIGHTNING_STORM_THUNDER_LIGHT, cap);
        AppendOverhaulStep(machine, 579, 0.65f, 1, 0, cap);
    }

    void BuildThunderstormSoft(WeatherOverhaulMachine& machine, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 const cap = WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Thunderstorm;
        machine.Variant = WeatherEpisodeVariant::ThunderstormSoft;
        machine.PeakRowId = 569;
        AppendOverhaulStep(machine, 581, 1.00f, 1, 0, cap);
        AppendOverhaulStep(machine, 625, 0.40f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 579, 0.65f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 569, 0.95f, rng(1, 2), WEATHER_LIGHTNING_STORM_THUNDER_LIGHT, cap);
        AppendOverhaulStep(machine, 579, 0.65f, 1, 0, cap);
        AppendOverhaulStep(machine, 625, 0.40f, 1, 0, cap);
    }

    void BuildRainEpisode(WeatherOverhaulMachine& machine, WeatherOverhaulData const& data, WeatherProfile const* profile, std::function<uint32(uint32, uint32)> const& rng)
    {
        if (rng(1, 100) <= data.ThunderChance)
        {
            if (profile && !profile->AllowHeavyThunder)
                BuildThunderstormSoft(machine, rng);
            else
                BuildThunderstormFull(machine, rng);
            return;
        }

        uint32 roll = rng(1, 100);
        WeatherEpisodeVariant variant;
        if (roll <= 35)
            variant = WeatherEpisodeVariant::RainLight;
        else if (roll <= 75)
            variant = WeatherEpisodeVariant::RainMedium;
        else
            variant = WeatherEpisodeVariant::RainHeavy;
        if (variant == WeatherEpisodeVariant::RainHeavy && profile && !profile->AllowHeavyRain)
            variant = WeatherEpisodeVariant::RainMedium;

        uint8 const cap = WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Rain;
        machine.Variant = variant;
        switch (variant)
        {
            case WeatherEpisodeVariant::RainLight:
                machine.PeakRowId = 625;
                AppendOverhaulStep(machine, 581, 1.00f, 1, 0, cap);
                AppendOverhaulStep(machine, 625, 0.40f, rng(1, 2), 0, cap);
                break;
            case WeatherEpisodeVariant::RainMedium:
                machine.PeakRowId = 579;
                AppendOverhaulStep(machine, 581, 1.00f, 1, 0, cap);
                AppendOverhaulStep(machine, 625, 0.40f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 579, 0.65f, rng(1, 3), 0, cap);
                AppendOverhaulStep(machine, 625, 0.40f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::RainHeavy:
            default:
                machine.PeakRowId = 569;
                AppendOverhaulStep(machine, 581, 1.00f, 1, 0, cap);
                AppendOverhaulStep(machine, 625, 0.40f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 579, 0.65f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 569, 0.95f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 579, 0.65f, 1, 0, cap);
                AppendOverhaulStep(machine, 625, 0.40f, rng(0, 1), 0, cap);
                break;
        }
    }

    void BuildDryThunderEpisode(WeatherOverhaulMachine& machine, WeatherProfile const* profile, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 const cap = WEATHER_OVERHAUL_DRY_THUNDER_TICK_CAP;
        bool const allowHeavyStorm = !profile || profile->AllowHeavyThunder;
        bool const clearVariant = rng(1, 100) <= 20;
        machine.Kind = WeatherEpisodeKind::DryThunder;
        machine.Variant = clearVariant ? WeatherEpisodeVariant::DryClear : WeatherEpisodeVariant::Default;
        uint32 const rowId = clearVariant ? 1u : 581u;
        float const intensity = clearVariant ? 0.0f : 1.0f;
        machine.PeakRowId = rowId;

        AppendOverhaulStep(machine, rowId, intensity, 1, 0, cap);
        AppendOverhaulStep(machine, rowId, intensity, rng(1, 2), WEATHER_LIGHTNING_STORM_THUNDER_LIGHT, cap);
        if (allowHeavyStorm && rng(1, 100) <= 30)
            AppendOverhaulStep(machine, rowId, intensity, 1, WEATHER_LIGHTNING_STORM_THUNDER_HEAVY, cap);
        AppendOverhaulStep(machine, rowId, intensity, 1, 0, cap);
    }

    bool BuildFogEpisode(WeatherOverhaulMachine& machine, WeatherProfile const* profile, int8 shownHour, std::function<uint32(uint32, uint32)> const& rng)
    {
        if (!profile)
            return false;

        struct FogChoice { WeatherEpisodeVariant Variant; uint32 Weight; };
        FogChoice choices[] =
        {
            { WeatherEpisodeVariant::FogCoastal, profile->FogCoastal },
            { WeatherEpisodeVariant::FogCreeping, profile->FogCreeping },
            { WeatherEpisodeVariant::FogStormMist, profile->FogStormMist },
            { WeatherEpisodeVariant::FogMountainMist, profile->FogMountainMist },
            { WeatherEpisodeVariant::FogWind, profile->FogWind },
            { WeatherEpisodeVariant::FogDarkSquall, profile->FogDarkSquall },
            { WeatherEpisodeVariant::FogSheltered, profile->FogSheltered },
            { WeatherEpisodeVariant::FogFireflyMist, IsFireflyTime(*profile, shownHour) ? uint32(profile->FogFireflyMist) : 0u }
        };

        uint32 total = 0;
        for (FogChoice const& choice : choices)
            total += choice.Weight;
        if (!total)
            return false;

        uint32 roll = rng(1, total);
        WeatherEpisodeVariant variant = WeatherEpisodeVariant::FogCoastal;
        for (FogChoice const& choice : choices)
        {
            if (roll <= choice.Weight)
            {
                variant = choice.Variant;
                break;
            }
            roll -= choice.Weight;
        }

        uint8 const cap = WEATHER_OVERHAUL_FOG_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Fog;
        machine.Variant = variant;
        switch (variant)
        {
            case WeatherEpisodeVariant::FogCoastal:
                machine.PeakRowId = 525;
                if (profile->FogBreezeLead || rng(1, 2) == 1)
                    AppendOverhaulStep(machine, 524, 0.50f, 1, 0, cap);
                AppendOverhaulStep(machine, 538, 0.85f, rng(2, 3), 0, cap);
                AppendOverhaulStep(machine, 525, 1.00f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::FogCreeping:
                machine.PeakRowId = 525;
                AppendOverhaulStep(machine, 525, 1.00f, rng(2, 3), 0, cap);
                if (rng(1, 2) == 1)
                    AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                AppendOverhaulStep(machine, 525, 1.00f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::FogStormMist:
                machine.PeakRowId = 613;
                AppendOverhaulStep(machine, 613, 1.00f, rng(2, 3), 0, cap);
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::FogMountainMist:
                machine.PeakRowId = 626;
                AppendOverhaulStep(machine, 626, 1.00f, rng(2, 3), 0, cap);
                break;
            case WeatherEpisodeVariant::FogWind:
                machine.PeakRowId = 525;
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                AppendOverhaulStep(machine, 525, 1.00f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::FogDarkSquall:
                machine.PeakRowId = 569;
                AppendOverhaulStep(machine, 581, 1.00f, 1, 0, cap);
                AppendOverhaulStep(machine, 569, 0.95f, rng(1, 2), WEATHER_LIGHTNING_STORM_THUNDER_HEAVY, cap);
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::FogSheltered:
                machine.PeakRowId = 525;
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                AppendOverhaulStep(machine, 525, 1.00f, rng(2, 3), 0, cap);
                AppendOverhaulStep(machine, 538, 0.85f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::FogFireflyMist:
            default:
                machine.PeakRowId = 620;
                AppendOverhaulStep(machine, 624, 1.00f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 620, 1.00f, rng(2, 3), 0, cap);
                AppendOverhaulStep(machine, 624, 1.00f, 1, 0, cap);
                break;
        }
        return true;
    }

    void BuildSandstormEpisode(WeatherOverhaulMachine& machine, WeatherOverhaulData const& data, WeatherProfile const* profile, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 capLimit = std::min<uint8>(data.MaxSandPeak, 4);
        if (!capLimit)
            return;

        uint8 const cap = WEATHER_OVERHAUL_SAND_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Sandstorm;
        AppendOverhaulStep(machine, 529, 0.50f, 1, 0, cap);
        AppendOverhaulStep(machine, 599, 0.30f, 1, 0, cap);
        AppendOverhaulStep(machine, 600, 0.50f, 1, 0, cap);
        AppendOverhaulStep(machine, 598, 0.55f, rng(1, 2), 0, cap);

        WeatherEpisodeVariant variant = WeatherEpisodeVariant::SandLight;
        if (capLimit >= 2)
        {
            uint32 roll = rng(1, 100);
            if (capLimit == 2)
                variant = roll <= 25 ? WeatherEpisodeVariant::SandLight : WeatherEpisodeVariant::SandStandard;
            else if (capLimit == 3)
                variant = roll <= 55 ? WeatherEpisodeVariant::SandLight : roll <= 93 ? WeatherEpisodeVariant::SandStandard : WeatherEpisodeVariant::SandDustWall;
            else
                variant = roll <= 15 ? WeatherEpisodeVariant::SandLight : roll <= 50 ? WeatherEpisodeVariant::SandStandard
                    : roll <= 82 ? WeatherEpisodeVariant::SandDustWall : WeatherEpisodeVariant::SandExtreme;
        }
        machine.Variant = variant;

        switch (variant)
        {
            case WeatherEpisodeVariant::SandLight:
                machine.PeakRowId = 598;
                AppendOverhaulStep(machine, 600, 0.50f, 1, 0, cap);
                AppendOverhaulStep(machine, 599, 0.30f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::SandStandard:
                machine.PeakRowId = 632;
                AppendOverhaulStep(machine, 601, 0.75f, 1, 0, cap);
                AppendOverhaulStep(machine, 632, 0.85f, rng(1, 2), 0, cap);
                AppendOverhaulStep(machine, 601, 0.75f, 1, 0, cap);
                AppendOverhaulStep(machine, 598, 0.55f, 1, 0, cap);
                AppendOverhaulStep(machine, 600, 0.50f, 1, 0, cap);
                AppendOverhaulStep(machine, 599, 0.30f, 1, 0, cap);
                break;
            case WeatherEpisodeVariant::SandDustWall:
            {
                machine.PeakRowId = 603;
                uint32 storm = 0;
                if (profile && profile->SandLightningChance && rng(1, 100) <= profile->SandLightningChance)
                    storm = WEATHER_LIGHTNING_STORM_THUNDER_LIGHT;
                AppendOverhaulStep(machine, 603, 0.75f, rng(1, 2), storm, cap);
                AppendOverhaulStep(machine, 598, 0.55f, 1, 0, cap);
                AppendOverhaulStep(machine, 600, 0.50f, 1, 0, cap);
                break;
            }
            case WeatherEpisodeVariant::SandExtreme:
            default:
            {
                machine.PeakRowId = 602;
                uint32 storm = 0;
                if (profile && profile->SandLightningChance && rng(1, 100) <= profile->SandLightningChance)
                    storm = WEATHER_LIGHTNING_STORM_THUNDER_LIGHT;
                AppendOverhaulStep(machine, 632, 0.85f, 1, 0, cap);
                AppendOverhaulStep(machine, 602, 1.00f, rng(1, 2), storm, cap);
                AppendOverhaulStep(machine, 603, 0.75f, 1, 0, cap);
                AppendOverhaulStep(machine, 632, 0.85f, 1, 0, cap);
                AppendOverhaulStep(machine, 598, 0.55f, 1, 0, cap);
                break;
            }
        }
    }

    void BuildThundersnowEpisode(WeatherOverhaulMachine& machine, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 const cap = WEATHER_OVERHAUL_SNOW_TICK_CAP;
        bool const baked = data.MaxSnowPeak <= 1 || rng(1, 2) == 1;
        machine.Kind = WeatherEpisodeKind::Thundersnow;
        if (baked)
        {
            machine.Variant = WeatherEpisodeVariant::ThundersnowBaked;
            machine.PeakRowId = 589;
            AppendOverhaulStep(machine, 628, 0.30f, 1, 0, cap);
            AppendOverhaulStep(machine, 635, 0.85f, 1, 0, cap);
            AppendOverhaulStep(machine, 589, 0.75f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.30f, 1, 0, cap);
            return;
        }

        machine.Variant = WeatherEpisodeVariant::ThundersnowOverlay;
        machine.PeakRowId = 567;
        AppendOverhaulStep(machine, 628, 0.30f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 628, 0.50f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 590, 1.00f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 629, 0.75f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 630, 1.00f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 567, 1.00f, 1, WEATHER_LIGHTNING_STORM_THUNDER_LIGHT, cap);
        AppendOverhaulStep(machine, 630, 1.00f, 1, 0, cap);
        AppendOverhaulStep(machine, 629, 0.75f, 1, 0, cap);
        AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
        AppendOverhaulStep(machine, 628, 0.50f, 1, 0, cap);
        AppendOverhaulStep(machine, 628, 0.30f, 1, 0, cap);
    }

    void BuildSnowEpisode(WeatherOverhaulMachine& machine, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng)
    {
        if (!data.MaxSnowPeak)
            return;

        if (data.ThundersnowChance > 0 && rng(1, 100) <= data.ThundersnowChance)
        {
            BuildThundersnowEpisode(machine, data, rng);
            return;
        }

        machine.Kind = WeatherEpisodeKind::Snow;
        uint8 const cap = WEATHER_OVERHAUL_SNOW_TICK_CAP;

        if (data.MaxSnowPeak == 1)
        {
            machine.Variant = WeatherEpisodeVariant::SnowLight;
            bool const lead = rng(1, 2) == 1;
            uint8 const firstLight = uint8(rng(1, 2));
            uint8 const first628 = uint8(rng(1, 2));
            bool const after590 = rng(1, 100) <= 50;
            if (lead)
                AppendOverhaulStep(machine, 634, 0.85f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.30f, firstLight, 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, first628, 0, cap);
            if (after590)
            {
                machine.PeakRowId = 590;
                AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
                AppendOverhaulStep(machine, 628, 0.50f, 1, 0, cap);
            }
            else
            {
                machine.PeakRowId = 628;
                AppendOverhaulStep(machine, 628, 0.30f, 1, 0, cap);
            }
            return;
        }

        bool const blizzard = data.MaxSnowPeak >= 3 && data.BlizzardChance > 0 && rng(1, 100) <= data.BlizzardChance;
        if (blizzard)
        {
            machine.Variant = WeatherEpisodeVariant::SnowBlizzard;
            machine.PeakRowId = 631;
            AppendOverhaulStep(machine, 628, 0.30f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 629, 0.75f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 630, 1.00f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 631, 1.00f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 567, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 630, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 629, 0.75f, 1, 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, 1, 0, cap);
            return;
        }

        uint32 roll = rng(1, 100);
        if (roll <= 25)
        {
            machine.Variant = WeatherEpisodeVariant::SnowLight;
            machine.PeakRowId = 590;
            bool const lead = rng(1, 2) == 1;
            if (lead)
                AppendOverhaulStep(machine, 634, 0.85f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.30f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, 1, 0, cap);
        }
        else if (roll <= 55)
        {
            machine.Variant = WeatherEpisodeVariant::SnowMedium;
            machine.PeakRowId = 629;
            AppendOverhaulStep(machine, 628, 0.30f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 629, 0.75f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.30f, 1, 0, cap);
        }
        else
        {
            machine.Variant = WeatherEpisodeVariant::SnowHeavy;
            machine.PeakRowId = 567;
            AppendOverhaulStep(machine, 628, 0.30f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 629, 0.75f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 630, 1.00f, rng(1, 2), 0, cap);
            AppendOverhaulStep(machine, 567, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 630, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 590, 1.00f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.50f, 1, 0, cap);
            AppendOverhaulStep(machine, 628, 0.30f, 1, 0, cap);
        }
    }

    void BuildAshfallEpisode(WeatherOverhaulMachine& machine, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 const cap = WEATHER_OVERHAUL_ASH_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Ashfall;
        machine.Variant = WeatherEpisodeVariant::Default;
        machine.PeakRowId = 487;
        AppendOverhaulStep(machine, 487, 0.30f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 487, 0.50f, rng(1, 2), 0, cap);
        AppendOverhaulStep(machine, 487, 0.30f, 1, 0, cap);
    }

    void BuildAmbienceEpisode(WeatherOverhaulMachine& machine, WeatherEpisodeVariant variant, std::function<uint32(uint32, uint32)> const& rng)
    {
        uint8 const cap = WEATHER_OVERHAUL_AMBIENCE_TICK_CAP;
        machine.Kind = WeatherEpisodeKind::Ambience;
        machine.Variant = variant;
        switch (variant)
        {
            case WeatherEpisodeVariant::AmbienceSparkles:
                machine.PeakRowId = 523;
                AppendOverhaulStep(machine, 523, 1.00f, rng(2, 4), 0, cap);
                break;
            case WeatherEpisodeVariant::AmbienceFireflies:
                machine.PeakRowId = 624;
                AppendOverhaulStep(machine, 624, 1.00f, rng(2, 4), 0, cap);
                break;
            case WeatherEpisodeVariant::AmbienceLeafFall:
                machine.PeakRowId = 560;
                AppendOverhaulStep(machine, 560, 0.50f, rng(2, 4), 0, cap);
                break;
            case WeatherEpisodeVariant::AmbienceEmberWind:
                machine.PeakRowId = 528;
                AppendOverhaulStep(machine, 528, 0.60f, rng(2, 3), 0, cap);
                break;
            case WeatherEpisodeVariant::AmbienceCoastalBreeze:
                machine.PeakRowId = 524;
                AppendOverhaulStep(machine, 524, 0.50f, rng(2, 3), 0, cap);
                break;
            case WeatherEpisodeVariant::AmbienceRisingWind:
            default:
                machine.PeakRowId = 529;
                AppendOverhaulStep(machine, 529, 0.50f, rng(1, 2), 0, cap);
                break;
        }
    }

    bool BuildSelectedEpisode(WeatherOverhaulMachine& machine, WeatherEpisodeKind kind, WeatherEpisodeVariant variant, WeatherOverhaulData const& data,
        WeatherProfile const* profile, int8 shownHour, std::function<uint32(uint32, uint32)> const& rng)
    {
        ResetBuildState(machine);
        switch (kind)
        {
            case WeatherEpisodeKind::Rain:
                BuildRainEpisode(machine, data, profile, rng);
                break;
            case WeatherEpisodeKind::Thunderstorm:
                if (profile && !profile->AllowHeavyThunder)
                    BuildThunderstormSoft(machine, rng);
                else
                    BuildThunderstormFull(machine, rng);
                break;
            case WeatherEpisodeKind::DryThunder:
                BuildDryThunderEpisode(machine, profile, rng);
                break;
            case WeatherEpisodeKind::Fog:
                BuildFogEpisode(machine, profile, shownHour, rng);
                break;
            case WeatherEpisodeKind::Sandstorm:
                BuildSandstormEpisode(machine, data, profile, rng);
                break;
            case WeatherEpisodeKind::Snow:
                BuildSnowEpisode(machine, data, rng);
                break;
            case WeatherEpisodeKind::Thundersnow:
                BuildThundersnowEpisode(machine, data, rng);
                break;
            case WeatherEpisodeKind::Ashfall:
                BuildAshfallEpisode(machine, rng);
                break;
            case WeatherEpisodeKind::Ambience:
                BuildAmbienceEpisode(machine, variant, rng);
                break;
            case WeatherEpisodeKind::None:
            default:
                break;
        }
        return machine.StepCount > 0;
    }

    bool ChooseEpisode(WeatherOverhaulData const& data, WeatherSeasonChances const& season, int8 shownHour,
        std::function<uint32(uint32, uint32)> const& rng, WeatherEpisodeKind& kind, WeatherEpisodeVariant& variant)
    {
        kind = WeatherEpisodeKind::None;
        variant = WeatherEpisodeVariant::Default;

        if (data.ProfileId == 0)
        {
            uint32 roll = rng(1, 100);
            uint32 rain = season.rainChance;
            uint32 snow = rain + season.snowChance;
            uint32 storm = snow + season.stormChance;
            if (roll <= rain)
                kind = WeatherEpisodeKind::Rain;
            else if (roll <= snow)
                kind = WeatherEpisodeKind::Snow;
            else if (roll <= storm)
                kind = WeatherEpisodeKind::Sandstorm;
            return kind != WeatherEpisodeKind::None;
        }

        WeatherProfile const* profile = GetWeatherProfile(data.ProfileId);
        if (!profile)
            return false;

        float const rainFactor = RainSeasonFactor(season.rainChance);
        float const snowFactor = SnowSeasonFactor(season.snowChance);
        float const sandFactor = SandSeasonFactor(season.stormChance);
        float const derivedFactor = DerivedSeasonFactor(season);
        float const fogFactor = std::max(0.4f, derivedFactor);
        bool const night = IsNightShown(shownHour);
        bool const dusk = IsDuskBand(shownHour);
        float const fogTimeFactor = night ? 1.5f : dusk ? 1.25f : 1.0f;

        std::array<WeightedEpisode, 16> candidates{};
        uint8 count = 0;
        auto add = [&candidates, &count](WeatherEpisodeKind candidateKind, WeatherEpisodeVariant candidateVariant, float weight)
        {
            if (weight > 0.0001f && count < candidates.size())
                candidates[count++] = { candidateKind, candidateVariant, weight };
        };

        if (profile->RainWeight > 0 && rainFactor > 0.0f)
            add(WeatherEpisodeKind::Rain, WeatherEpisodeVariant::Default, float(profile->RainWeight) * rainFactor);
        if (data.DryThunderChance > 0)
            add(WeatherEpisodeKind::DryThunder, WeatherEpisodeVariant::Default, float(data.DryThunderChance));
        if (data.FogChance > 0 && HasAllowedFogVariant(*profile, shownHour))
            add(WeatherEpisodeKind::Fog, WeatherEpisodeVariant::Default, float(data.FogChance) * fogFactor * fogTimeFactor);
        if (data.MaxSnowPeak > 0 && data.SnowChance > 0 && snowFactor > 0.0f)
            add(WeatherEpisodeKind::Snow, WeatherEpisodeVariant::Default, float(data.SnowChance) * snowFactor);
        if (data.MaxSandPeak > 0 && data.SandChance > 0 && sandFactor > 0.0f)
            add(WeatherEpisodeKind::Sandstorm, WeatherEpisodeVariant::Default, float(data.SandChance) * sandFactor);
        if (profile->AshWeight > 0)
            add(WeatherEpisodeKind::Ashfall, WeatherEpisodeVariant::Default, float(profile->AshWeight) * derivedFactor);

        float const ambienceFactor = derivedFactor;
        uint8 sparkleWeight = night ? profile->SparklesNight : dusk ? profile->SparklesDusk : profile->SparklesDay;
        add(WeatherEpisodeKind::Ambience, WeatherEpisodeVariant::AmbienceSparkles, float(sparkleWeight) * ambienceFactor);

        uint8 fireflyWeight = night ? profile->FirefliesNight : dusk ? (profile->AllowDayFireflies ? profile->FirefliesDusk : 0) : (profile->AllowDayFireflies ? profile->FirefliesDay : 0);
        add(WeatherEpisodeKind::Ambience, WeatherEpisodeVariant::AmbienceFireflies, float(fireflyWeight) * ambienceFactor);

        add(WeatherEpisodeKind::Ambience, WeatherEpisodeVariant::AmbienceLeafFall,
            float(profile->LeafFall) * ambienceFactor * (night ? 1.0f : 1.25f));
        add(WeatherEpisodeKind::Ambience, WeatherEpisodeVariant::AmbienceEmberWind, float(profile->EmberWind) * ambienceFactor);
        add(WeatherEpisodeKind::Ambience, WeatherEpisodeVariant::AmbienceCoastalBreeze, float(profile->CoastalBreeze) * ambienceFactor);
        add(WeatherEpisodeKind::Ambience, WeatherEpisodeVariant::AmbienceRisingWind, float(profile->RisingWind) * ambienceFactor);

        float total = 0.0f;
        for (uint8 i = 0; i < count; ++i)
            total += candidates[i].Weight;
        if (total <= 0.0001f)
            return false;

        float const scale = total > 100.0f ? 100.0f / total : 1.0f;
        float const scaledTotal = total * scale;
        uint32 const rollInt = rng(1, 10000);
        float const roll = float(rollInt - 1) / 100.0f;
        if (roll >= scaledTotal)
            return false;

        float cursor = 0.0f;
        for (uint8 i = 0; i < count; ++i)
        {
            cursor += candidates[i].Weight * scale;
            if (roll < cursor)
            {
                kind = candidates[i].Kind;
                variant = candidates[i].Variant;
                return true;
            }
        }
        kind = candidates[count - 1].Kind;
        variant = candidates[count - 1].Variant;
        return true;
    }

    uint8 GetEpisodeTickCap(WeatherEpisodeKind kind)
    {
        switch (kind)
        {
            case WeatherEpisodeKind::Rain:
            case WeatherEpisodeKind::Thunderstorm:
                return WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP;
            case WeatherEpisodeKind::DryThunder:
                return WEATHER_OVERHAUL_DRY_THUNDER_TICK_CAP;
            case WeatherEpisodeKind::Fog:
                return WEATHER_OVERHAUL_FOG_TICK_CAP;
            case WeatherEpisodeKind::Sandstorm:
                return WEATHER_OVERHAUL_SAND_TICK_CAP;
            case WeatherEpisodeKind::Snow:
            case WeatherEpisodeKind::Thundersnow:
                return WEATHER_OVERHAUL_SNOW_TICK_CAP;
            case WeatherEpisodeKind::Ashfall:
                return WEATHER_OVERHAUL_ASH_TICK_CAP;
            case WeatherEpisodeKind::Ambience:
                return WEATHER_OVERHAUL_AMBIENCE_TICK_CAP;
            case WeatherEpisodeKind::None:
            default:
                return 0;
        }
    }

    void EndOverhaulEpisode(WeatherOverhaulMachine& machine, std::function<uint32(uint32, uint32)> const& rng)
    {
        machine.Active = false;
        machine.Kind = WeatherEpisodeKind::None;
        machine.Variant = WeatherEpisodeVariant::Default;
        machine.PeakRowId = 1;
        machine.StepCount = 0;
        machine.CurrentStep = 0;
        machine.PhaseTicksLeft = 0;
        machine.EpisodeTicks = 0;
        machine.RowId = 1;
        machine.Intensity = 0.0f;
        machine.LightningStormId = 0;
        machine.ClearCooldown = uint8(rng(3, 6));
    }
}

WeatherProfile const* GetWeatherProfile(uint8 profileId)
{
    std::array<WeatherProfile, 27> const& profiles = GetWeatherProfiles();
    if (profileId >= profiles.size())
        return nullptr;
    return &profiles[profileId];
}

WeatherOverhaulData MakeOverhaulData(uint8 profileId)
{
    WeatherOverhaulData data;
    WeatherProfile const* profile = GetWeatherProfile(profileId);
    if (!profile)
    {
        data.ProfileId = profileId;
        data.Enabled = false;
        return data;
    }

    data.ProfileId = profileId;
    data.ThunderChance = profile->ThunderChance;
    data.BlizzardChance = profile->BlizzardChance;
    data.DryThunderChance = profile->DryWeight;
    data.ThundersnowChance = profile->ThundersnowChance;
    data.FogChance = profile->FogWeight;
    data.SnowChance = profile->SnowWeight;
    data.SandChance = profile->SandWeight;
    data.MaxSandPeak = profile->MaxSandPeak;
    data.MaxSnowPeak = profile->MaxSnowPeak;
    return data;
}

bool ResolveOverhaulSeasons(WeatherOverhaulData& data, WeatherData const* baseData,
    std::array<int32, WEATHER_SEASONS * 3> const& overrides)
{
    data.HasSeasonChances = false;
    for (uint8 season = 0; season < WEATHER_SEASONS; ++season)
    {
        WeatherSeasonChances const* base = baseData ? &baseData->data[season] : nullptr;
        uint32 values[3] = {};
        for (uint8 chance = 0; chance < 3; ++chance)
        {
            int32 overrideValue = overrides[season * 3 + chance];
            if (overrideValue >= 0 && overrideValue <= 100)
            {
                values[chance] = uint32(overrideValue);
                continue;
            }

            if (!base)
                return false;

            values[chance] = chance == 0 ? base->rainChance : chance == 1 ? base->snowChance : base->stormChance;
        }

        data.SeasonChances[season] = { values[0], values[1], values[2] };
    }

    data.HasSeasonChances = true;
    return true;
}

uint32 GetOverhaulTickIntervalMs(uint32 dayCycleSpeed, uint32 maxSpeedup)
{
    dayCycleSpeed = std::clamp(dayCycleSpeed, DayCycle::MinSpeed, DayCycle::MaxSpeed);
    maxSpeedup = std::clamp(maxSpeedup, 1u, WEATHER_OVERHAUL_MAX_TICK_SPEEDUP_LIMIT);
    uint32 const divisor = std::min(dayCycleSpeed, maxSpeedup);
    uint32 const interval = WEATHER_OVERHAUL_BASE_TICK_MS / divisor;
    return std::clamp(interval, WEATHER_OVERHAUL_MIN_TICK_MS, WEATHER_OVERHAUL_BASE_TICK_MS);
}

bool IsNightShown(int8 shownHour)
{
    int hour = ((int(shownHour) % 24) + 24) % 24;
    return hour >= 18 || hour < 6;
}

bool IsDuskBand(int8 shownHour)
{
    int hour = ((int(shownHour) % 24) + 24) % 24;
    return hour == 17 || hour == 6;
}

bool IsBakedThunderRow(uint32 rowId)
{
    if (OverhaulRowInfo const* row = FindOverhaulRow(rowId))
        return row->BakedThunder;
    return false;
}

WeatherPreviewStormPlan ResolveWeatherPreviewStorm(bool overhaulEnabled, bool clearRow, bool stormSpecified, uint32 requestedStormId)
{
    if (!overhaulEnabled)
        return { true, 0 };
    if (stormSpecified)
        return { true, requestedStormId };
    if (clearRow)
        return { true, 0 };
    return { false, 0 };
}

bool IsZoneWeatherOverrideActive(uint32 weatherId, uint32 lightningStormId)
{
    return weatherId != WEATHER_STATE_FINE || lightningStormId != 0;
}

uint32 GetZoneWeatherStormForClient(bool overhaulEnabled, uint32 storedLightningStormId)
{
    return overhaulEnabled ? storedLightningStormId : 0;
}

WeatherState ToLegacyWeatherState(WeatherState state)
{
    if (state <= WEATHER_STATE_BLACKSNOW)
        return state;
    return LegacyStateForRow(uint32(state));
}

WeatherState GetOverhaulWeatherState(WeatherPhase phase)
{
    switch (phase)
    {
        case WeatherPhase::Clear:        return WEATHER_STATE_FINE;
        case WeatherPhase::PreStorm:     return WEATHER_STATE_PRE_STORM;
        case WeatherPhase::LightRain:    return WEATHER_STATE_LIGHT_RAIN;
        case WeatherPhase::MediumRain:   return WeatherState(579);
        case WeatherPhase::HeavyRain:    return WEATHER_STATE_OVERHAUL_HEAVY_RAIN;
        case WeatherPhase::ThunderLight: return WEATHER_STATE_THUNDER_LIGHT;
        case WeatherPhase::ThunderHeavy: return WEATHER_STATE_THUNDER_HEAVY;
        case WeatherPhase::LightSnow:    return WEATHER_STATE_LIGHT_SNOW;
        case WeatherPhase::MediumSnow:   return WeatherState(629);
        case WeatherPhase::HeavySnow:    return WEATHER_STATE_HEAVY_SNOW;
        case WeatherPhase::Blizzard:     return WEATHER_STATE_BLIZZARD;
        case WeatherPhase::LightSand:    return WeatherState(599);
        case WeatherPhase::MediumSand:   return WeatherState(601);
        case WeatherPhase::HeavySand:    return WeatherState(632);
        default:                         return WEATHER_STATE_FINE;
    }
}

float GetOverhaulPhaseIntensity(WeatherPhase phase)
{
    switch (phase)
    {
        case WeatherPhase::PreStorm:     return 1.00f;
        case WeatherPhase::LightRain:    return 0.40f;
        case WeatherPhase::MediumRain:   return 0.65f;
        case WeatherPhase::HeavyRain:    return 0.95f;
        case WeatherPhase::ThunderLight: return 0.60f;
        case WeatherPhase::ThunderHeavy: return 0.95f;
        case WeatherPhase::LightSnow:    return 0.50f;
        case WeatherPhase::MediumSnow:   return 0.75f;
        case WeatherPhase::HeavySnow:    return 1.00f;
        case WeatherPhase::Blizzard:     return 1.00f;
        case WeatherPhase::LightSand:    return 0.30f;
        case WeatherPhase::MediumSand:   return 0.75f;
        case WeatherPhase::HeavySand:    return 0.85f;
        case WeatherPhase::Clear:
        default:                         return 0.0f;
    }
}

uint32 GetLightningStormIdForPhase(WeatherPhase phase)
{
    switch (phase)
    {
        case WeatherPhase::ThunderLight: return WEATHER_LIGHTNING_STORM_THUNDER_LIGHT;
        case WeatherPhase::ThunderHeavy: return WEATHER_LIGHTNING_STORM_THUNDER_HEAVY;
        default:                         return 0;
    }
}

uint32 GetLightningStormIdForWeatherState(WeatherState state)
{
    switch (state)
    {
        case WEATHER_STATE_THUNDER_LIGHT: return WEATHER_LIGHTNING_STORM_THUNDER_LIGHT;
        case WEATHER_STATE_THUNDER_HEAVY:
        case WEATHER_STATE_THUNDERS:      return WEATHER_LIGHTNING_STORM_THUNDER_HEAVY;
        default:                          return 0;
    }
}

bool IsValidClientLightningStormId(uint32 lightningStormId)
{
    return lightningStormId >= 133 && lightningStormId <= 135;
}

WeatherPhase PhaseForLegacyWeather(WeatherType type, float intensity)
{
    if (type == WEATHER_TYPE_FINE || intensity < 0.27f)
        return WeatherPhase::Clear;

    switch (type)
    {
        case WEATHER_TYPE_RAIN:
            if (intensity < 0.40f)
                return WeatherPhase::LightRain;
            if (intensity < 0.70f)
                return WeatherPhase::MediumRain;
            return WeatherPhase::HeavyRain;
        case WEATHER_TYPE_SNOW:
            if (intensity < 0.40f)
                return WeatherPhase::LightSnow;
            if (intensity < 0.70f)
                return WeatherPhase::MediumSnow;
            if (intensity < 0.85f)
                return WeatherPhase::HeavySnow;
            return WeatherPhase::Blizzard;
        case WEATHER_TYPE_STORM:
            if (intensity < 0.40f)
                return WeatherPhase::LightSand;
            if (intensity < 0.70f)
                return WeatherPhase::MediumSand;
            return WeatherPhase::HeavySand;
        case WEATHER_TYPE_THUNDERS:
            return WeatherPhase::ThunderHeavy;
        case WEATHER_TYPE_BLACKRAIN:
            return WeatherPhase::HeavyRain;
        case WEATHER_TYPE_FINE:
        default:
            return WeatherPhase::Clear;
    }
}

uint32 AdvanceWeatherOverhaul(WeatherOverhaulMachine& machine, WeatherSeasonChances const& season, WeatherOverhaulData const& data,
    std::function<uint32(uint32, uint32)> const& rng, int8 shownHour)
{
    if (machine.Active)
    {
        uint8 const cap = GetEpisodeTickCap(machine.Kind);
        if (!cap || machine.EpisodeTicks >= cap)
        {
            EndOverhaulEpisode(machine, rng);
            return machine.RowId;
        }

        if (machine.PhaseTicksLeft > 0)
            --machine.PhaseTicksLeft;

        while (machine.PhaseTicksLeft == 0)
        {
            ++machine.CurrentStep;
            if (machine.CurrentStep >= machine.StepCount)
            {
                EndOverhaulEpisode(machine, rng);
                return machine.RowId;
            }
            WeatherOverhaulStep const& step = machine.Steps[machine.CurrentStep];
            machine.RowId = step.RowId;
            machine.Intensity = step.Intensity;
            machine.LightningStormId = step.LightningStormId;
            machine.PhaseTicksLeft = step.Ticks;
        }

        ++machine.EpisodeTicks;
        return machine.RowId;
    }

    if (machine.ClearCooldown > 0)
    {
        --machine.ClearCooldown;
        machine.RowId = 1;
        machine.Intensity = 0.0f;
        machine.LightningStormId = 0;
        return machine.RowId;
    }

    ResetBuildState(machine);
    machine.RowId = 1;
    machine.Intensity = 0.0f;
    machine.LightningStormId = 0;
    machine.Kind = WeatherEpisodeKind::None;

    WeatherEpisodeKind chosenKind = WeatherEpisodeKind::None;
    WeatherEpisodeVariant chosenVariant = WeatherEpisodeVariant::Default;
    if (!ChooseEpisode(data, season, shownHour, rng, chosenKind, chosenVariant))
    {
        EndOverhaulEpisode(machine, rng);
        return machine.RowId;
    }

    WeatherProfile const* profile = GetWeatherProfile(data.ProfileId);
    if (!BuildSelectedEpisode(machine, chosenKind, chosenVariant, data, profile, shownHour, rng) || !machine.StepCount)
    {
        EndOverhaulEpisode(machine, rng);
        return machine.RowId;
    }

    machine.Active = true;
    machine.CurrentStep = 0;
    machine.EpisodeTicks = 1;
    WeatherOverhaulStep const& first = machine.Steps[0];
    machine.RowId = first.RowId;
    machine.Intensity = first.Intensity;
    machine.LightningStormId = first.LightningStormId;
    machine.PhaseTicksLeft = first.Ticks;
    return machine.RowId;
}

/// Create the Weather object
Weather::Weather(Map* map, uint32 zoneId, WeatherData const* weatherChances, WeatherOverhaulData const* overhaulData)
    : m_map(map), m_zone(zoneId), m_weatherChances(weatherChances), m_overhaul(sWorld->getBoolConfig(CONFIG_WEATHER_OVERHAUL))
{
    m_type = WEATHER_TYPE_FINE;
    m_intensity = 0;

    if (m_overhaul)
    {
        if (overhaulData)
            m_overhaulData = *overhaulData;
        uint32 const dayCycleSpeed = sWorld->getIntConfig(CONFIG_FOREVER_DAY_CYCLE_SPEED);
        uint32 const maxSpeedup = sWorld->getIntConfig(CONFIG_WEATHER_OVERHAUL_MAX_TICK_SPEEDUP);
        uint32 const tickInterval = GetOverhaulTickIntervalMs(dayCycleSpeed, maxSpeedup);
        m_timer.SetInterval(tickInterval);
        m_machine.ClearCooldown = uint8(urand(0, 2));
        WeatherProfile const* profile = GetWeatherProfile(m_overhaulData.ProfileId);
        TC_LOG_INFO("misc", "WORLD: Starting weather overhaul for zone {} (profile {}, tick every {} ms, day cycle x{}, max speedup x{}, thunder {}%, blizzard {}%).",
            m_zone, profile ? profile->Name : "unknown", tickInterval, dayCycleSpeed, maxSpeedup, uint32(m_overhaulData.ThunderChance), uint32(m_overhaulData.BlizzardChance));
    }
    else
    {
        m_timer.SetInterval(sWorld->getIntConfig(CONFIG_INTERVAL_CHANGEWEATHER));
        TC_LOG_INFO("misc", "WORLD: Starting weather system for zone {} (change every {} minutes).", m_zone, (uint32)(m_timer.GetInterval() / (MINUTE*IN_MILLISECONDS)));
    }
}

/// Launch a weather update
bool Weather::Update(uint32 diff)
{
    if (m_timer.GetCurrent() >= 0)
        m_timer.Update(diff);
    else
        m_timer.SetCurrent(0);

    ///- If the timer has passed, ReGenerate the weather
    if (m_timer.Passed())
    {
        m_timer.Reset();
        // update only if Regenerate has changed the weather
        if (ReGenerate())
        {
            ///- Weather will be removed if not updated (no players in zone anymore)
            if (!UpdateWeather())
                return false;
        }
    }

    sScriptMgr->OnWeatherUpdate(this, diff);
    return true;
}

/// Calculate the new weather
bool Weather::ReGenerate()
{
    if (m_overhaul)
    {
        if (!m_overhaulData.HasSeasonChances)
        {
            m_machine = WeatherOverhaulMachine{};
            m_type = WEATHER_TYPE_FINE;
            m_intensity = 0.0f;
            return false;
        }

        //78 days between January 1st and March 20nd; 365/4=91 days by season
        // season source http://aa.usno.navy.mil/data/docs/EarthSeasons.html
        time_t gtime = GameTime::GetGameTime();
        struct tm ltime;
        localtime_r(&gtime, &ltime);
        uint32 season = ((ltime.tm_yday - 78 + 365) / 91) % 4;

        DayCycle::SkyClock const sky = DayCycle::ShownClock(int64(gtime), sWorld->getIntConfig(CONFIG_FOREVER_DAY_CYCLE_SPEED), DayCycle::SkyMode::Auto);

        uint32 const oldRow = m_machine.RowId;
        float const oldIntensity = m_machine.Intensity;
        uint32 const oldStorm = m_machine.LightningStormId;
        AdvanceWeatherOverhaul(m_machine, m_overhaulData.SeasonChances[season], m_overhaulData,
            [](uint32 lo, uint32 hi) { return urand(lo, hi); }, sky.Hour);
        if (m_machine.RowId == oldRow && m_machine.Intensity == oldIntensity && m_machine.LightningStormId == oldStorm)
            return false;

        m_type = LegacyWeatherTypeForRow(m_machine.RowId);
        m_intensity = m_machine.Intensity;
        return true;
    }

    if (!m_weatherChances)
    {
        m_type = WEATHER_TYPE_FINE;
        m_intensity = 0.0f;
        return false;
    }

    /// Weather statistics:
    ///- 30% - no change
    ///- 30% - weather gets better (if not fine) or change weather type
    ///- 30% - weather worsens (if not fine)
    ///- 10% - radical change (if not fine)
    uint32 u = urand(0, 99);

    if (u < 30)
        return false;

    // remember old values
    WeatherType old_type = m_type;
    float old_intensity = m_intensity;

    //78 days between January 1st and March 20nd; 365/4=91 days by season
    // season source http://aa.usno.navy.mil/data/docs/EarthSeasons.html
    time_t gtime = GameTime::GetGameTime();
    struct tm ltime;
    localtime_r(&gtime, &ltime);
    uint32 season = ((ltime.tm_yday - 78 + 365) / 91) % 4;

    static char const* seasonName[WEATHER_SEASONS] = { "spring", "summer", "fall", "winter" };

    TC_LOG_INFO("misc", "Generating a change in {} weather for zone {}.", seasonName[season], m_zone);

    if ((u < 60) && (m_intensity < 0.33333334f))                // Get fair
    {
        m_type = WEATHER_TYPE_FINE;
        m_intensity = 0.0f;
    }

    if ((u < 60) && (m_type != WEATHER_TYPE_FINE))          // Get better
    {
        m_intensity -= 0.33333334f;
        return true;
    }

    if ((u < 90) && (m_type != WEATHER_TYPE_FINE))          // Get worse
    {
        m_intensity += 0.33333334f;
        return true;
    }

    if (m_type != WEATHER_TYPE_FINE)
    {
        /// Radical change:
        ///- if light -> heavy
        ///- if medium -> change weather type
        ///- if heavy -> 50% light, 50% change weather type

        if (m_intensity < 0.33333334f)
        {
            m_intensity = 0.9999f;                              // go nuts
            return true;
        }
        else
        {
            if (m_intensity > 0.6666667f)
            {
                                                            // Severe change, but how severe?
                uint32 rnd = urand(0, 99);
                if (rnd < 50)
                {
                    m_intensity -= 0.6666667f;
                    return true;
                }
            }
            m_type = WEATHER_TYPE_FINE;                     // clear up
            m_intensity = 0;
        }
    }

    // At this point, only weather that isn't doing anything remains but that have weather data
    uint32 chance1 = m_weatherChances->data[season].rainChance;
    uint32 chance2 = chance1 + m_weatherChances->data[season].snowChance;
    uint32 chance3 = chance2 + m_weatherChances->data[season].stormChance;

    uint32 rnd = urand(1, 100);
    if (rnd <= chance1)
        m_type = WEATHER_TYPE_RAIN;
    else if (rnd <= chance2)
        m_type = WEATHER_TYPE_SNOW;
    else if (rnd <= chance3)
        m_type = WEATHER_TYPE_STORM;
    else
        m_type = WEATHER_TYPE_FINE;

    /// New weather statistics (if not fine):
    ///- 85% light
    ///- 7% medium
    ///- 7% heavy
    /// If fine 100% sun (no fog)

    if (m_type == WEATHER_TYPE_FINE)
    {
        m_intensity = 0.0f;
    }
    else if (u < 90)
    {
        m_intensity = rand_norm() * 0.3333f;
    }
    else
    {
        // Severe change, but how severe?
        rnd = urand(0, 99);
        if (rnd < 50)
            m_intensity = rand_norm() * 0.3333f + 0.3334f;
        else
            m_intensity = rand_norm() * 0.3333f + 0.6667f;
    }

    // return true only in case weather changes
    return m_type != old_type || m_intensity != old_intensity;
}

void Weather::SendWeatherUpdateToPlayer(Player* player)
{
    WorldPackets::Misc::Weather weather(GetWeatherState(), m_intensity);
    player->SendDirectMessage(weather.Write());
    player->SendLightningStormUpdate(GetLightningStormId());
}

void Weather::SendFineWeatherUpdateToPlayer(Player* player)
{
    WorldPackets::Misc::Weather weather(WEATHER_STATE_FINE);
    player->SendDirectMessage(weather.Write());
    player->SendLightningStormUpdate(0);
}

/// Send the new weather to all players in the zone
bool Weather::UpdateWeather()
{
    ///- Send the weather packet to all players in this zone
    if (m_intensity >= 1)
        m_intensity = 0.9999f;
    else if (m_intensity < 0)
        m_intensity = 0.0001f;

    WeatherState state = GetWeatherState();
    char const* wthstr = m_overhaul ? OverhaulRowName(m_machine.RowId) : nullptr;

    WorldPackets::Misc::Weather weather(state, m_intensity);

    //- Returns false if there were no players found to update
    if (!m_map->SendZoneMessage(m_zone, weather.Write()))
        return false;

    if (m_overhaul)
    {
        uint32 lightningStormId = GetLightningStormId();
        for (MapReference const& ref : m_map->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (player->IsInWorld() && player->GetZoneId() == m_zone)
                player->SendLightningStormUpdate(lightningStormId);
        }
    }

    ///- Log the event
    if (!wthstr)
    {
        switch (state)
        {
            case WEATHER_STATE_FOG:
                wthstr = "fog";
                break;
            case WEATHER_STATE_LIGHT_RAIN:
                wthstr = "light rain";
                break;
            case WEATHER_STATE_MEDIUM_RAIN:
                wthstr = "medium rain";
                break;
            case WEATHER_STATE_HEAVY_RAIN:
                wthstr = "heavy rain";
                break;
            case WEATHER_STATE_LIGHT_SNOW:
                wthstr = "light snow";
                break;
            case WEATHER_STATE_MEDIUM_SNOW:
                wthstr = "medium snow";
                break;
            case WEATHER_STATE_HEAVY_SNOW:
                wthstr = "heavy snow";
                break;
            case WEATHER_STATE_LIGHT_SANDSTORM:
                wthstr = "light sandstorm";
                break;
            case WEATHER_STATE_MEDIUM_SANDSTORM:
                wthstr = "medium sandstorm";
                break;
            case WEATHER_STATE_HEAVY_SANDSTORM:
                wthstr = "heavy sandstorm";
                break;
            case WEATHER_STATE_THUNDERS:
                wthstr = "thunders";
                break;
            case WEATHER_STATE_BLACKRAIN:
                wthstr = "blackrain";
                break;
            case WEATHER_STATE_PRE_STORM:
                wthstr = "overcast";
                break;
            case WEATHER_STATE_FINE:
            default:
                wthstr = "fine";
                break;
        }
    }

    if (m_overhaul)
        TC_LOG_INFO("misc", "Change the weather of zone {} to {} (row {}, intensity {:.2f}, storm {}).", m_zone, wthstr, m_machine.RowId, m_intensity, GetLightningStormId());
    else
        TC_LOG_INFO("misc", "Change the weather of zone {} to {}.", m_zone, wthstr);
    sScriptMgr->OnWeatherChange(this, state, m_intensity);
    return true;
}

/// Set the weather
void Weather::SetWeather(WeatherType type, float intensity)
{
    if (m_overhaul)
    {
        WeatherPhase phase = PhaseForLegacyWeather(type, intensity);
        WeatherState rowState = GetOverhaulWeatherState(phase);
        uint32 const rowId = rowState == WEATHER_STATE_FINE ? 1u : uint32(rowState);
        float const rowIntensity = GetOverhaulPhaseIntensity(phase);
        uint32 const storm = GetLightningStormIdForPhase(phase);
        if (rowId == 1 && phase == WeatherPhase::Clear)
        {
            if (!m_machine.Active && m_machine.RowId == 1 && m_machine.LightningStormId == 0 && m_intensity == 0.0f)
                return;
        }
        else if (m_machine.Active && m_machine.StepCount == 1 && m_machine.RowId == rowId && m_machine.Intensity == rowIntensity && m_machine.LightningStormId == storm)
            return;

        m_machine = WeatherOverhaulMachine{};
        if (phase == WeatherPhase::Clear)
        {
            m_machine.ClearCooldown = 3;
        }
        else
        {
            m_machine.Active = true;
            m_machine.Kind = EpisodeKindForPhase(phase);
            m_machine.PeakRowId = rowId;
            m_machine.Steps[0] = { rowId, rowIntensity, 5, storm };
            m_machine.StepCount = 1;
            m_machine.CurrentStep = 0;
            m_machine.PhaseTicksLeft = 5;
            m_machine.EpisodeTicks = 0;
            m_machine.RowId = rowId;
            m_machine.Intensity = rowIntensity;
            m_machine.LightningStormId = storm;
        }
        m_type = LegacyWeatherTypeForPhase(phase);
        m_intensity = rowIntensity;
        UpdateWeather();
        return;
    }

    if (m_type == type && m_intensity == intensity)
        return;

    m_type = type;
    m_intensity = intensity;
    UpdateWeather();
}

uint32 Weather::GetLightningStormId() const
{
    return m_overhaul ? m_machine.LightningStormId : 0;
}

/// Get the sound number associated with the current weather
WeatherState Weather::GetWeatherState() const
{
    if (m_overhaul)
        return m_machine.RowId == 1 ? WEATHER_STATE_FINE : WeatherState(m_machine.RowId);

    if (m_intensity < 0.27f)
        return WEATHER_STATE_FINE;

    switch (m_type)
    {
        case WEATHER_TYPE_RAIN:
            if (m_intensity < 0.40f)
                return WEATHER_STATE_LIGHT_RAIN;
            else if (m_intensity < 0.70f)
                return WEATHER_STATE_MEDIUM_RAIN;
            else
                return WEATHER_STATE_HEAVY_RAIN;
        case WEATHER_TYPE_SNOW:
            if (m_intensity < 0.40f)
                return WEATHER_STATE_LIGHT_SNOW;
            else if (m_intensity < 0.70f)
                return WEATHER_STATE_MEDIUM_SNOW;
            else
                return WEATHER_STATE_HEAVY_SNOW;
        case WEATHER_TYPE_STORM:
            if (m_intensity < 0.40f)
                return WEATHER_STATE_LIGHT_SANDSTORM;
            else if (m_intensity < 0.70f)
                return WEATHER_STATE_MEDIUM_SANDSTORM;
            else
                return WEATHER_STATE_HEAVY_SANDSTORM;
        case WEATHER_TYPE_BLACKRAIN:
            return WEATHER_STATE_BLACKRAIN;
        case WEATHER_TYPE_THUNDERS:
            return WEATHER_STATE_THUNDERS;
        case WEATHER_TYPE_FINE:
        default:
            return WEATHER_STATE_FINE;
    }
}
