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

struct WeatherOverhaulData
{
    uint8 ThunderChance = 20;
    uint8 BlizzardChance = 25;
    bool Enabled = true;
};

inline constexpr uint32 WEATHER_OVERHAUL_TICK_INTERVAL = 2 * MINUTE * IN_MILLISECONDS;
inline constexpr uint8 WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP = 12;
inline constexpr uint8 WEATHER_OVERHAUL_SAND_TICK_CAP = 8;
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

enum class WeatherEpisodeKind : uint8
{
    None,
    Rain,
    Snow,
    Sandstorm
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
    WeatherPhase Phase = WeatherPhase::Clear;
    uint8 Ticks = 0;
};

struct WeatherOverhaulMachine
{
    static constexpr uint8 MaxSteps = 16;

    WeatherPhase Phase = WeatherPhase::Clear;
    WeatherEpisodeKind Kind = WeatherEpisodeKind::None;
    WeatherPhase Peak = WeatherPhase::Clear;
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

/// Maps raw overhaul client row ids (569, 581, 585, 586, 631) to the legacy
/// WeatherState used by achievement and condition DB values. Other values pass through unchanged.
TC_GAME_API WeatherState ToLegacyWeatherState(WeatherState state);

TC_GAME_API WeatherState GetOverhaulWeatherState(WeatherPhase phase);
TC_GAME_API float GetOverhaulPhaseIntensity(WeatherPhase phase);
TC_GAME_API uint32 GetLightningStormIdForPhase(WeatherPhase phase);
TC_GAME_API uint32 GetLightningStormIdForWeatherState(WeatherState state);
TC_GAME_API bool IsValidClientLightningStormId(uint32 lightningStormId);
TC_GAME_API WeatherPhase PhaseForLegacyWeather(WeatherType type, float intensity);
TC_GAME_API WeatherPhase AdvanceWeatherOverhaul(WeatherOverhaulMachine& machine, WeatherSeasonChances const& season, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng);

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
        uint32 GetScriptId() const { return m_weatherChances->ScriptId; }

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
