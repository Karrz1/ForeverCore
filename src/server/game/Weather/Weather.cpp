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

WeatherState ToLegacyWeatherState(WeatherState state)
{
    switch (state)
    {
        case WEATHER_STATE_PRE_STORM:            return WEATHER_STATE_FINE;
        case WEATHER_STATE_OVERHAUL_HEAVY_RAIN:  return WEATHER_STATE_HEAVY_RAIN;
        case WEATHER_STATE_THUNDER_LIGHT:
        case WEATHER_STATE_THUNDER_HEAVY:        return WEATHER_STATE_THUNDERS;
        case WEATHER_STATE_BLIZZARD:             return WEATHER_STATE_HEAVY_SNOW;
        default:                                 return state;
    }
}

namespace
{
    WeatherType LegacyWeatherTypeForPhase(WeatherPhase phase)
    {
        switch (phase)
        {
            case WeatherPhase::Clear:
            case WeatherPhase::PreStorm:
                return WEATHER_TYPE_FINE;
            case WeatherPhase::LightRain:
            case WeatherPhase::MediumRain:
            case WeatherPhase::HeavyRain:
                return WEATHER_TYPE_RAIN;
            case WeatherPhase::ThunderLight:
            case WeatherPhase::ThunderHeavy:
                return WEATHER_TYPE_THUNDERS;
            case WeatherPhase::LightSnow:
            case WeatherPhase::MediumSnow:
            case WeatherPhase::HeavySnow:
            case WeatherPhase::Blizzard:
                return WEATHER_TYPE_SNOW;
            case WeatherPhase::LightSand:
            case WeatherPhase::MediumSand:
            case WeatherPhase::HeavySand:
                return WEATHER_TYPE_STORM;
            default:
                return WEATHER_TYPE_FINE;
        }
    }

    WeatherEpisodeKind EpisodeKindForPhase(WeatherPhase phase)
    {
        switch (phase)
        {
            case WeatherPhase::PreStorm:
            case WeatherPhase::LightRain:
            case WeatherPhase::MediumRain:
            case WeatherPhase::HeavyRain:
            case WeatherPhase::ThunderLight:
            case WeatherPhase::ThunderHeavy:
                return WeatherEpisodeKind::Rain;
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

    bool AppendOverhaulStep(WeatherOverhaulMachine& machine, WeatherPhase phase, uint8 ticks, uint8 cap)
    {
        if (!ticks)
            return true;

        uint8 used = 0;
        for (uint8 i = 0; i < machine.StepCount; ++i)
            used += machine.Steps[i].Ticks;
        if (used >= cap)
            return false;
        if (ticks > cap - used)
            ticks = cap - used;
        if (!ticks || machine.StepCount >= WeatherOverhaulMachine::MaxSteps)
            return false;

        machine.Steps[machine.StepCount++] = { phase, ticks };
        return true;
    }

    WeatherPhase BuildOverhaulEpisode(WeatherOverhaulMachine& machine, WeatherEpisodeKind kind, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng)
    {
        machine.StepCount = 0;
        machine.CurrentStep = 0;
        machine.EpisodeTicks = 0;
        machine.PhaseTicksLeft = 0;

        WeatherPhase peak = WeatherPhase::Clear;
        if (kind == WeatherEpisodeKind::Rain)
        {
            bool thunder = rng(1, 100) <= data.ThunderChance;
            if (thunder)
                peak = WeatherPhase::ThunderHeavy;
            else
            {
                uint32 roll = rng(1, 100);
                if (roll <= 35)
                    peak = WeatherPhase::LightRain;
                else if (roll <= 75)
                    peak = WeatherPhase::MediumRain;
                else
                    peak = WeatherPhase::HeavyRain;
            }

            uint8 const cap = WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP;
            AppendOverhaulStep(machine, WeatherPhase::PreStorm, uint8(rng(1, 2)), cap);
            AppendOverhaulStep(machine, WeatherPhase::LightRain, uint8(rng(1, 2)), cap);
            switch (peak)
            {
                case WeatherPhase::LightRain:
                    break;
                case WeatherPhase::MediumRain:
                    AppendOverhaulStep(machine, WeatherPhase::MediumRain, uint8(rng(1, 3)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::LightRain, 1, cap);
                    break;
                case WeatherPhase::HeavyRain:
                    AppendOverhaulStep(machine, WeatherPhase::MediumRain, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::HeavyRain, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::MediumRain, 1, cap);
                    AppendOverhaulStep(machine, WeatherPhase::LightRain, uint8(rng(0, 1)), cap);
                    break;
                case WeatherPhase::ThunderHeavy:
                default:
                    AppendOverhaulStep(machine, WeatherPhase::MediumRain, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::ThunderLight, 1, cap);
                    AppendOverhaulStep(machine, WeatherPhase::ThunderHeavy, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::MediumRain, 1, cap);
                    break;
            }
        }
        else if (kind == WeatherEpisodeKind::Snow)
        {
            bool blizzard = rng(1, 100) <= data.BlizzardChance;
            if (blizzard)
                peak = WeatherPhase::Blizzard;
            else
            {
                uint32 roll = rng(1, 100);
                if (roll <= 40)
                    peak = WeatherPhase::LightSnow;
                else if (roll <= 75)
                    peak = WeatherPhase::MediumSnow;
                else
                    peak = WeatherPhase::HeavySnow;
            }

            uint8 const cap = WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP;
            AppendOverhaulStep(machine, WeatherPhase::LightSnow, uint8(rng(1, 2)), cap);
            switch (peak)
            {
                case WeatherPhase::LightSnow:
                    break;
                case WeatherPhase::MediumSnow:
                    AppendOverhaulStep(machine, WeatherPhase::MediumSnow, uint8(rng(1, 3)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::LightSnow, 1, cap);
                    break;
                case WeatherPhase::HeavySnow:
                    AppendOverhaulStep(machine, WeatherPhase::MediumSnow, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::HeavySnow, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::MediumSnow, 1, cap);
                    AppendOverhaulStep(machine, WeatherPhase::LightSnow, 1, cap);
                    break;
                case WeatherPhase::Blizzard:
                default:
                    AppendOverhaulStep(machine, WeatherPhase::MediumSnow, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::HeavySnow, 1, cap);
                    AppendOverhaulStep(machine, WeatherPhase::Blizzard, uint8(rng(1, 2)), cap);
                    AppendOverhaulStep(machine, WeatherPhase::HeavySnow, 1, cap);
                    AppendOverhaulStep(machine, WeatherPhase::MediumSnow, 1, cap);
                    AppendOverhaulStep(machine, WeatherPhase::LightSnow, 1, cap);
                    break;
            }
        }
        else if (kind == WeatherEpisodeKind::Sandstorm)
        {
            uint32 roll = rng(1, 100);
            peak = roll <= 60 ? WeatherPhase::MediumSand : WeatherPhase::HeavySand;

            uint8 const cap = WEATHER_OVERHAUL_SAND_TICK_CAP;
            AppendOverhaulStep(machine, WeatherPhase::LightSand, 1, cap);
            AppendOverhaulStep(machine, WeatherPhase::MediumSand, uint8(rng(1, 2)), cap);
            if (peak == WeatherPhase::HeavySand)
            {
                AppendOverhaulStep(machine, WeatherPhase::HeavySand, uint8(rng(1, 2)), cap);
                AppendOverhaulStep(machine, WeatherPhase::MediumSand, 1, cap);
            }
        }

        machine.Kind = kind;
        machine.Peak = peak;
        return peak;
    }

    void EndOverhaulEpisode(WeatherOverhaulMachine& machine, std::function<uint32(uint32, uint32)> const& rng)
    {
        machine.Active = false;
        machine.Kind = WeatherEpisodeKind::None;
        machine.Peak = WeatherPhase::Clear;
        machine.StepCount = 0;
        machine.CurrentStep = 0;
        machine.PhaseTicksLeft = 0;
        machine.EpisodeTicks = 0;
        machine.Phase = WeatherPhase::Clear;
        machine.ClearCooldown = uint8(rng(3, 8));
    }
}

WeatherState GetOverhaulWeatherState(WeatherPhase phase)
{
    switch (phase)
    {
        case WeatherPhase::Clear:        return WEATHER_STATE_FINE;
        case WeatherPhase::PreStorm:     return WEATHER_STATE_PRE_STORM;
        case WeatherPhase::LightRain:    return WEATHER_STATE_LIGHT_RAIN;
        case WeatherPhase::MediumRain:   return WEATHER_STATE_MEDIUM_RAIN;
        case WeatherPhase::HeavyRain:    return WEATHER_STATE_OVERHAUL_HEAVY_RAIN;
        case WeatherPhase::ThunderLight: return WEATHER_STATE_THUNDER_LIGHT;
        case WeatherPhase::ThunderHeavy: return WEATHER_STATE_THUNDER_HEAVY;
        case WeatherPhase::LightSnow:    return WEATHER_STATE_LIGHT_SNOW;
        case WeatherPhase::MediumSnow:   return WEATHER_STATE_MEDIUM_SNOW;
        case WeatherPhase::HeavySnow:    return WEATHER_STATE_HEAVY_SNOW;
        case WeatherPhase::Blizzard:     return WEATHER_STATE_BLIZZARD;
        case WeatherPhase::LightSand:    return WEATHER_STATE_LIGHT_SANDSTORM;
        case WeatherPhase::MediumSand:   return WEATHER_STATE_MEDIUM_SANDSTORM;
        case WeatherPhase::HeavySand:    return WEATHER_STATE_HEAVY_SANDSTORM;
        default:                         return WEATHER_STATE_FINE;
    }
}

float GetOverhaulPhaseIntensity(WeatherPhase phase)
{
    switch (phase)
    {
        case WeatherPhase::PreStorm:     return 1.0f;
        case WeatherPhase::LightRain:    return 0.40f;
        case WeatherPhase::MediumRain:   return 0.65f;
        case WeatherPhase::HeavyRain:    return 0.95f;
        case WeatherPhase::ThunderLight: return 0.60f;
        case WeatherPhase::ThunderHeavy: return 0.95f;
        case WeatherPhase::LightSnow:    return 0.35f;
        case WeatherPhase::MediumSnow:   return 0.60f;
        case WeatherPhase::HeavySnow:    return 0.80f;
        case WeatherPhase::Blizzard:     return 1.0f;
        case WeatherPhase::LightSand:    return 0.35f;
        case WeatherPhase::MediumSand:   return 0.55f;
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

WeatherPhase AdvanceWeatherOverhaul(WeatherOverhaulMachine& machine, WeatherSeasonChances const& season, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng)
{
    if (machine.Active)
    {
        uint8 const cap = machine.Kind == WeatherEpisodeKind::Sandstorm ? WEATHER_OVERHAUL_SAND_TICK_CAP : WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP;
        if (machine.EpisodeTicks >= cap)
        {
            EndOverhaulEpisode(machine, rng);
            return machine.Phase;
        }

        if (machine.PhaseTicksLeft > 0)
            --machine.PhaseTicksLeft;

        while (machine.PhaseTicksLeft == 0)
        {
            ++machine.CurrentStep;
            if (machine.CurrentStep >= machine.StepCount)
            {
                EndOverhaulEpisode(machine, rng);
                return machine.Phase;
            }
            machine.Phase = machine.Steps[machine.CurrentStep].Phase;
            machine.PhaseTicksLeft = machine.Steps[machine.CurrentStep].Ticks;
        }

        ++machine.EpisodeTicks;
        return machine.Phase;
    }

    if (machine.ClearCooldown > 0)
    {
        --machine.ClearCooldown;
        machine.Phase = WeatherPhase::Clear;
        return machine.Phase;
    }

    uint32 roll = rng(1, 100);
    uint32 rain = season.rainChance;
    uint32 snow = rain + season.snowChance;
    uint32 storm = snow + season.stormChance;

    WeatherEpisodeKind kind = WeatherEpisodeKind::None;
    if (roll <= rain)
        kind = WeatherEpisodeKind::Rain;
    else if (roll <= snow)
        kind = WeatherEpisodeKind::Snow;
    else if (roll <= storm)
        kind = WeatherEpisodeKind::Sandstorm;

    if (kind == WeatherEpisodeKind::None)
    {
        machine.Phase = WeatherPhase::Clear;
        machine.ClearCooldown = uint8(rng(3, 6));
        return machine.Phase;
    }

    machine.Active = true;
    machine.Kind = kind;
    machine.StepCount = 0;
    machine.CurrentStep = 0;
    machine.EpisodeTicks = 0;
    machine.PhaseTicksLeft = 0;
    BuildOverhaulEpisode(machine, kind, data, rng);
    if (!machine.StepCount)
    {
        EndOverhaulEpisode(machine, rng);
        return machine.Phase;
    }

    machine.Phase = machine.Steps[0].Phase;
    machine.PhaseTicksLeft = machine.Steps[0].Ticks;
    machine.EpisodeTicks = 1;
    return machine.Phase;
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
        m_timer.SetInterval(WEATHER_OVERHAUL_TICK_INTERVAL);
        m_machine.ClearCooldown = uint8(urand(0, 2));
        TC_LOG_INFO("misc", "WORLD: Starting weather overhaul for zone {} (tick every 2 minutes, thunder {}%, blizzard {}%).", m_zone, uint32(m_overhaulData.ThunderChance), uint32(m_overhaulData.BlizzardChance));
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
        if (!m_weatherChances)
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

        WeatherPhase oldPhase = m_machine.Phase;
        WeatherPhase newPhase = AdvanceWeatherOverhaul(m_machine, m_weatherChances->data[season], m_overhaulData,
            [](uint32 lo, uint32 hi) { return urand(lo, hi); });
        if (newPhase == oldPhase)
            return false;

        m_type = LegacyWeatherTypeForPhase(newPhase);
        m_intensity = GetOverhaulPhaseIntensity(newPhase);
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
    char const* wthstr;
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
        case WEATHER_STATE_OVERHAUL_HEAVY_RAIN:
            wthstr = "heavy rain";
            break;
        case WEATHER_STATE_THUNDER_LIGHT:
            wthstr = "light thunderstorm";
            break;
        case WEATHER_STATE_THUNDER_HEAVY:
            wthstr = "heavy thunderstorm";
            break;
        case WEATHER_STATE_BLIZZARD:
            wthstr = "blizzard";
            break;
        case WEATHER_STATE_FINE:
        default:
            wthstr = "fine";
            break;
    }

    TC_LOG_INFO("misc", "Change the weather of zone {} to {}.", m_zone, wthstr);
    if (m_overhaul)
        TC_LOG_INFO("misc", "Weather lightning for zone {}: storm {} ({}).", m_zone, GetLightningStormId(), wthstr);
    sScriptMgr->OnWeatherChange(this, state, m_intensity);
    return true;
}

/// Set the weather
void Weather::SetWeather(WeatherType type, float intensity)
{
    if (m_overhaul)
    {
        WeatherPhase phase = PhaseForLegacyWeather(type, intensity);
        float phaseIntensity = GetOverhaulPhaseIntensity(phase);
        if (m_machine.Phase == phase && m_intensity == phaseIntensity)
            return;

        m_machine = WeatherOverhaulMachine{};
        m_machine.Phase = phase;
        if (phase == WeatherPhase::Clear)
        {
            m_machine.ClearCooldown = 3;
        }
        else
        {
            m_machine.Active = true;
            m_machine.Kind = EpisodeKindForPhase(phase);
            m_machine.Peak = phase;
            m_machine.Steps[0] = { phase, 5 };
            m_machine.StepCount = 1;
            m_machine.CurrentStep = 0;
            m_machine.PhaseTicksLeft = 5;
            m_machine.EpisodeTicks = 0;
        }
        m_type = LegacyWeatherTypeForPhase(phase);
        m_intensity = phaseIntensity;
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
    return m_overhaul ? GetLightningStormIdForPhase(m_machine.Phase) : 0;
}

/// Get the sound number associated with the current weather
WeatherState Weather::GetWeatherState() const
{
    if (m_overhaul)
        return GetOverhaulWeatherState(m_machine.Phase);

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
