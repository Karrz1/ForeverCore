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

/// \addtogroup world
/// @{
/// \file

#ifndef __WEATHER_H
#define __WEATHER_H

#include "Common.h"
#include "SharedDefines.h"
#include "Timer.h"
#include <array>
#include <functional>

class Map;
class Player;

#define WEATHER_SEASONS 4
struct WeatherSeasonChances
{
    uint32 rainChance;
    uint32 snowChance;
    uint32 stormChance;
};

struct WeatherData
{
    WeatherSeasonChances data[WEATHER_SEASONS];
    uint32 ScriptId;
};

/// Resolved per-zone overhaul settings. Optional SQL columns are NULL means "use the profile default";
/// the loader resolves those into these fields. Thunder and blizzard are conversion chances inside a
/// rain or snow episode. Dry, fog, snow and sand are relative selection weights on a 1..100 roll.
struct WeatherOverhaulData
{
    uint8 ThunderChance = 20;
    uint8 BlizzardChance = 25;
    uint8 DryThunderChance = 0;
    uint8 ThundersnowChance = 0;
    uint8 FogChance = 0;
    uint8 SnowChance = 0;
    uint8 SandChance = 0;
    uint8 MaxSandPeak = 2;
    uint8 MaxSnowPeak = 3;
    uint8 ProfileId = 0;
    WeatherSeasonChances SeasonChances[WEATHER_SEASONS]{};
    bool Enabled = true;
    bool HasSeasonChances = false;
};

inline constexpr uint32 WEATHER_OVERHAUL_BASE_TICK_MS = 2 * MINUTE * IN_MILLISECONDS;
inline constexpr uint32 WEATHER_OVERHAUL_MIN_TICK_MS = 15000;
inline constexpr uint32 WEATHER_OVERHAUL_MAX_TICK_SPEEDUP_LIMIT = 8;
inline constexpr uint8 WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP = 14;
inline constexpr uint8 WEATHER_OVERHAUL_SNOW_TICK_CAP = 18;
inline constexpr uint8 WEATHER_OVERHAUL_SAND_TICK_CAP = 12;
inline constexpr uint8 WEATHER_OVERHAUL_FOG_TICK_CAP = 10;
inline constexpr uint8 WEATHER_OVERHAUL_ASH_TICK_CAP = 8;
inline constexpr uint8 WEATHER_OVERHAUL_AMBIENCE_TICK_CAP = 6;
inline constexpr uint8 WEATHER_OVERHAUL_DRY_THUNDER_TICK_CAP = 6;
inline constexpr uint8 WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP = WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP;
inline constexpr uint32 WEATHER_OVERHAUL_HEAVY_RAIN_ROW = 569;
// Client Lightning.db2 ids (build 1.60.1.71542): 133 for light thunder, 134 for heavy thunder.
inline constexpr uint32 WEATHER_LIGHTNING_STORM_THUNDER_LIGHT = 133;
inline constexpr uint32 WEATHER_LIGHTNING_STORM_THUNDER_HEAVY = 134;

enum WeatherState : uint32
{
    WEATHER_STATE_FINE              = 0,
    WEATHER_STATE_FOG               = 1, // Used in some instance encounters.
    WEATHER_STATE_DRIZZLE           = 2,
    WEATHER_STATE_LIGHT_RAIN        = 3,
    WEATHER_STATE_MEDIUM_RAIN       = 4,
    WEATHER_STATE_HEAVY_RAIN        = 5,
    WEATHER_STATE_LIGHT_SNOW        = 6,
    WEATHER_STATE_MEDIUM_SNOW       = 7,
    WEATHER_STATE_HEAVY_SNOW        = 8,
    WEATHER_STATE_LIGHT_SANDSTORM   = 22,
    WEATHER_STATE_MEDIUM_SANDSTORM  = 41,
    WEATHER_STATE_HEAVY_SANDSTORM   = 42,
    WEATHER_STATE_THUNDERS          = 86,
    WEATHER_STATE_BLACKRAIN         = 90,
    WEATHER_STATE_BLACKSNOW         = 106,
    // Overhaul states that are sent as client Weather.db2 row ids directly.
    WEATHER_STATE_PRE_STORM         = 581,
    WEATHER_STATE_THUNDER_LIGHT     = 585,
    WEATHER_STATE_THUNDER_HEAVY     = 586,
    WEATHER_STATE_BLIZZARD          = 631,
    WEATHER_STATE_OVERHAUL_HEAVY_RAIN = WEATHER_OVERHAUL_HEAVY_RAIN_ROW
};

enum class WeatherProfileId : uint8
{
    Legacy = 0,
    AlpineSnow = 1,
    MountainForestHyjal = 2,
    GentleElven = 3,
    ElvenMarsh = 4,
    TemperateForest = 5,
    HighlandForest = 6,
    MountainWild = 7,
    AutumnCoast = 8,
    CoastalFarms = 9,
    RiverCoast = 10,
    HighlandCoast = 11,
    HighlandMeadow = 12,
    CoastalMarsh = 13,
    BlightedCoast = 14,
    BlightedForest = 15,
    HauntedHighland = 16,
    HauntedArcane = 17,
    AridFlat = 18,
    DesertSand = 19,
    Volcanic = 20,
    ScarredBadland = 21,
    JungleCoast = 22,
    JungleBasin = 23,
    SkyIsle = 24,
    CapitalTemperate = 25,
    CapitalArid = 26
};

/// Climate profile in code. SQL chooses a profile per zone and may tune its numeric chances and caps.
struct WeatherProfile
{
    WeatherProfileId Id = WeatherProfileId::Legacy;
    char const* Name = "Legacy";
    uint8 RainWeight = 0;
    uint8 ThunderChance = 0;
    uint8 DryWeight = 0;
    uint8 FogWeight = 0;
    uint8 SnowWeight = 0;
    uint8 SandWeight = 0;
    uint8 AshWeight = 0;
    uint8 BlizzardChance = 0;
    uint8 ThundersnowChance = 0;
    uint8 MaxSandPeak = 0;
    uint8 MaxSnowPeak = 0;
    bool AllowHeavyRain = true;
    bool AllowHeavyThunder = true;
    bool AllowDayFireflies = false;
    bool FogBreezeLead = false;
    uint8 SandLightningChance = 0;
    uint8 FogCoastal = 0;
    uint8 FogCreeping = 0;
    uint8 FogStormMist = 0;
    uint8 FogMountainMist = 0;
    uint8 FogWind = 0;
    uint8 FogDarkSquall = 0;
    uint8 FogSheltered = 0;
    uint8 FogFireflyMist = 0;
    uint8 SparklesDay = 0;
    uint8 SparklesDusk = 0;
    uint8 SparklesNight = 0;
    uint8 FirefliesDay = 0;
    uint8 FirefliesDusk = 0;
    uint8 FirefliesNight = 0;
    uint8 LeafFall = 0;
    uint8 EmberWind = 0;
    uint8 CoastalBreeze = 0;
    uint8 RisingWind = 0;
};

enum class WeatherEpisodeKind : uint8
{
    None,
    Rain,
    Thunderstorm,
    DryThunder,
    Fog,
    Sandstorm,
    Snow,
    Thundersnow,
    Ashfall,
    Ambience
};

enum class WeatherEpisodeVariant : uint8
{
    Default,
    DryClear,
    RainLight,
    RainMedium,
    RainHeavy,
    ThunderstormFull,
    ThunderstormSoft,
    SnowLight,
    SnowMedium,
    SnowHeavy,
    SnowBlizzard,
    ThundersnowBaked,
    ThundersnowOverlay,
    FogCoastal,
    FogCreeping,
    FogStormMist,
    FogMountainMist,
    FogWind,
    FogDarkSquall,
    FogSheltered,
    FogFireflyMist,
    SandLight,
    SandStandard,
    SandDustWall,
    SandExtreme,
    AmbienceSparkles,
    AmbienceFireflies,
    AmbienceLeafFall,
    AmbienceEmberWind,
    AmbienceCoastalBreeze,
    AmbienceRisingWind
};

enum class WeatherPhase : uint8
{
    Clear,
    PreStorm,
    LightRain,
    MediumRain,
    HeavyRain,
    ThunderLight,
    ThunderHeavy,
    LightSnow,
    MediumSnow,
    HeavySnow,
    Blizzard,
    LightSand,
    MediumSand,
    HeavySand
};

struct WeatherOverhaulStep
{
    uint32 RowId = 1;
    float Intensity = 0.0f;
    uint8 Ticks = 1;
    uint32 LightningStormId = 0; // 0, 133 or 134 in production; 135 is GM preview only
};

struct WeatherOverhaulMachine
{
    static constexpr uint8 MaxSteps = 24;

    uint32 RowId = 1;
    float Intensity = 0.0f;
    uint32 LightningStormId = 0;
    WeatherEpisodeKind Kind = WeatherEpisodeKind::None;
    WeatherEpisodeVariant Variant = WeatherEpisodeVariant::Default;
    uint32 PeakRowId = 1;
    WeatherOverhaulStep Steps[MaxSteps]{};
    uint8 StepCount = 0;
    uint8 CurrentStep = 0;
    uint8 PhaseTicksLeft = 0;
    uint8 EpisodeTicks = 0;
    uint8 ClearCooldown = 0;
    bool Active = false;
};

/// The Classic client's Weather.db2 keeps the legacy rows above (3-8, 22, 41, 42, 86) for their sounds only:
/// none of them has a WeatherXParticulate entry, so the client plays the ambience and draws nothing.
/// Returns the client row of the same type and strength that has particles; other ids pass through unchanged.
TC_GAME_API uint32 GetClientWeatherId(WeatherState state);

/// Maps raw overhaul client row ids to the legacy WeatherState used by achievement and condition DB values.
/// Other values pass through unchanged.
TC_GAME_API WeatherState ToLegacyWeatherState(WeatherState state);

TC_GAME_API WeatherState GetOverhaulWeatherState(WeatherPhase phase);
TC_GAME_API float GetOverhaulPhaseIntensity(WeatherPhase phase);
TC_GAME_API uint32 GetLightningStormIdForPhase(WeatherPhase phase);
TC_GAME_API uint32 GetLightningStormIdForWeatherState(WeatherState state);
TC_GAME_API bool IsValidClientLightningStormId(uint32 lightningStormId);
TC_GAME_API bool IsBakedThunderRow(uint32 rowId);

struct WeatherPreviewStormPlan
{
    bool SendStorm = false;
    uint32 StormId = 0;
};

TC_GAME_API WeatherPreviewStormPlan ResolveWeatherPreviewStorm(bool overhaulEnabled, bool clearRow, bool stormSpecified, uint32 requestedStormId);
TC_GAME_API bool IsZoneWeatherOverrideActive(uint32 weatherId, uint32 lightningStormId);
TC_GAME_API uint32 GetZoneWeatherStormForClient(bool overhaulEnabled, uint32 storedLightningStormId);
TC_GAME_API WeatherPhase PhaseForLegacyWeather(WeatherType type, float intensity);

TC_GAME_API WeatherProfile const* GetWeatherProfile(uint8 profileId);
TC_GAME_API WeatherOverhaulData MakeOverhaulData(uint8 profileId);
TC_GAME_API bool ResolveOverhaulSeasons(WeatherOverhaulData& data, WeatherData const* baseData,
    std::array<int32, WEATHER_SEASONS * 3> const& overrides);
TC_GAME_API uint32 GetOverhaulTickIntervalMs(uint32 dayCycleSpeed, uint32 maxSpeedup);
TC_GAME_API bool IsNightShown(int8 shownHour);
TC_GAME_API bool IsDuskBand(int8 shownHour);

TC_GAME_API uint32 AdvanceWeatherOverhaul(WeatherOverhaulMachine& machine, WeatherSeasonChances const& season, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng, int8 shownHour = 12);

/// Weather for one zone
class TC_GAME_API Weather
{
    public:

        Weather(Map* map, uint32 zoneId, WeatherData const* weatherChances, WeatherOverhaulData const* overhaulData = nullptr);
        ~Weather() { }

        bool Update(uint32 diff);
        bool ReGenerate();
        bool UpdateWeather();

        void SendWeatherUpdateToPlayer(Player* player);
        static void SendFineWeatherUpdateToPlayer(Player* player);
        void SetWeather(WeatherType type, float intensity);

        WeatherState GetWeatherState() const;
        uint32 GetLightningStormId() const;
        bool IsOverhaulEnabled() const { return m_overhaul; }
        /// For which zone is this weather?
        uint32 GetZone() const { return m_zone; }
        uint32 GetScriptId() const { return m_weatherChances ? m_weatherChances->ScriptId : 0; }

    private:
        Map* m_map;
        uint32 m_zone;
        WeatherType m_type;
        float m_intensity;
        IntervalTimer m_timer;
        WeatherData const* m_weatherChances;
        bool m_overhaul;
        WeatherOverhaulData m_overhaulData;
        WeatherOverhaulMachine m_machine;
};
#endif
