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

#include "WeatherMgr.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "MapUtils.h"
#include "ObjectMgr.h"
#include "Timer.h"
#include "Weather.h"
#include "World.h"
#include <array>

namespace WeatherMgr
{

namespace
{
    std::unordered_map<uint32, WeatherData> _weatherData;
    std::unordered_map<uint32, WeatherOverhaulData> _overhaulData;

    void LoadWeatherOverhaulData()
    {
        _overhaulData.clear();

        if (!sWorld->getBoolConfig(CONFIG_WEATHER_OVERHAUL))
            return;

        uint32 oldMSTime = getMSTime();
        uint32 count = 0;

        QueryResult result = WorldDatabase.Query("SELECT zone, thunder_chance, blizzard_chance, enabled, profile_id, "
            "dry_thunder_chance, thundersnow_chance, fog_chance, snow_chance, sand_chance, max_sand_peak, max_snow_peak, "
            "spring_rain_chance, spring_snow_chance, spring_storm_chance, "
            "summer_rain_chance, summer_snow_chance, summer_storm_chance, "
            "fall_rain_chance, fall_snow_chance, fall_storm_chance, "
            "winter_rain_chance, winter_snow_chance, winter_storm_chance "
            "FROM game_weather_overhaul");
        if (!result)
        {
            TC_LOG_ERROR("sql.sql", ">> Loaded 0 weather overhaul definitions. Weather.Overhaul is enabled but DB table `game_weather_overhaul` is empty or missing; no overhaul weather will be generated.");
            return;
        }

        do
        {
            Field* fields = result->Fetch();

            uint32 zone_id = fields[0].GetUInt32();
            uint32 profileId = fields[4].GetUInt8();
            WeatherProfile const* profile = GetWeatherProfile(profileId);
            if (!profile)
            {
                WeatherOverhaulData disabled;
                disabled.ProfileId = uint8(profileId);
                disabled.Enabled = false;
                _overhaulData[zone_id] = disabled;
                TC_LOG_ERROR("sql.sql", "Weather overhaul for zone {} has unknown profile_id {}; zone disabled.", zone_id, profileId);
                ++count;
                continue;
            }

            WeatherOverhaulData data = MakeOverhaulData(uint8(profileId));
            data.Enabled = fields[3].GetUInt8() != 0;

            auto readChance = [&](uint32 index, uint8& target, char const* column)
            {
                if (fields[index].IsNull())
                    return;
                uint32 value = fields[index].GetUInt8();
                if (value > 100)
                {
                    TC_LOG_ERROR("sql.sql", "Weather overhaul for zone {} has {} > 100%; using profile default {}%.", zone_id, column, uint32(target));
                    return;
                }
                target = uint8(value);
            };
            auto readCap = [&](uint32 index, uint8& target, char const* column, uint32 maximum)
            {
                if (fields[index].IsNull())
                    return;
                uint32 value = fields[index].GetUInt8();
                if (value > maximum)
                {
                    TC_LOG_ERROR("sql.sql", "Weather overhaul for zone {} has {} {} above maximum {}; using profile default {}.", zone_id, column, value, maximum, uint32(target));
                    return;
                }
                target = uint8(value);
            };

            readChance(1, data.ThunderChance, "thunder_chance");
            readChance(2, data.BlizzardChance, "blizzard_chance");
            readChance(5, data.DryThunderChance, "dry_thunder_chance");
            readChance(6, data.ThundersnowChance, "thundersnow_chance");
            readChance(7, data.FogChance, "fog_chance");
            readChance(8, data.SnowChance, "snow_chance");
            readChance(9, data.SandChance, "sand_chance");
            readCap(10, data.MaxSandPeak, "max_sand_peak", 4);
            readCap(11, data.MaxSnowPeak, "max_snow_peak", 3);

            if (data.Enabled)
            {
                static char const* const seasonColumns[WEATHER_SEASONS * 3] = {
                    "spring_rain_chance", "spring_snow_chance", "spring_storm_chance",
                    "summer_rain_chance", "summer_snow_chance", "summer_storm_chance",
                    "fall_rain_chance", "fall_snow_chance", "fall_storm_chance",
                    "winter_rain_chance", "winter_snow_chance", "winter_storm_chance"
                };
                std::array<int32, WEATHER_SEASONS * 3> overrides;
                overrides.fill(-1);
                for (uint8 i = 0; i < WEATHER_SEASONS * 3; ++i)
                {
                    Field const& field = fields[12 + i];
                    if (field.IsNull())
                        continue;

                    uint32 value = field.GetUInt8();
                    if (value > 100)
                    {
                        TC_LOG_ERROR("sql.sql", "Weather overhaul for zone {} has {} > 100%; falling back to game_weather.", zone_id, seasonColumns[i]);
                        continue;
                    }
                    overrides[i] = int32(value);
                }

                if (!ResolveOverhaulSeasons(data, Trinity::Containers::MapGetValuePtr(_weatherData, zone_id), overrides))
                {
                    data.Enabled = false;
                    TC_LOG_ERROR("sql.sql", "Weather overhaul for zone {} has incomplete season chances and no base game_weather row; zone disabled.", zone_id);
                }
            }

            _overhaulData[zone_id] = data;
            ++count;
        }
        while (result->NextRow());

        if (!count)
        {
            _overhaulData.clear();
            TC_LOG_ERROR("sql.sql", ">> Loaded 0 weather overhaul definitions. Weather.Overhaul is enabled but DB table `game_weather_overhaul` is empty; no overhaul weather will be generated.");
            return;
        }

        TC_LOG_INFO("server.loading", ">> Loaded {} weather overhaul definitions in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
    }
}

WeatherData const* GetWeatherData(uint32 zone_id)
{
    return Trinity::Containers::MapGetValuePtr(_weatherData, zone_id);
}

WeatherOverhaulData const* GetOverhaulData(uint32 zone_id)
{
    return Trinity::Containers::MapGetValuePtr(_overhaulData, zone_id);
}

void LoadWeatherData()
{
    uint32 oldMSTime = getMSTime();

    uint32 count = 0;

    QueryResult result = WorldDatabase.Query("SELECT "
        "zone, spring_rain_chance, spring_snow_chance, spring_storm_chance,"
        "summer_rain_chance, summer_snow_chance, summer_storm_chance,"
        "fall_rain_chance, fall_snow_chance, fall_storm_chance,"
        "winter_rain_chance, winter_snow_chance, winter_storm_chance,"
        "ScriptName FROM game_weather");

    if (!result)
    {
        TC_LOG_INFO("server.loading", ">> Loaded 0 weather definitions. DB table `game_weather` is empty.");
    }
    else
    {
        do
        {
            Field* fields = result->Fetch();

            uint32 zone_id = fields[0].GetUInt32();

            WeatherData& wzc = _weatherData[zone_id];

            for (uint8 season = 0; season < WEATHER_SEASONS; ++season)
            {
                wzc.data[season].rainChance  = fields[season * (MAX_WEATHER_TYPE-1) + 1].GetUInt8();
                wzc.data[season].snowChance  = fields[season * (MAX_WEATHER_TYPE-1) + 2].GetUInt8();
                wzc.data[season].stormChance = fields[season * (MAX_WEATHER_TYPE-1) + 3].GetUInt8();

                if (wzc.data[season].rainChance > 100)
                {
                    wzc.data[season].rainChance = 25;
                    TC_LOG_ERROR("sql.sql", "Weather for zone {} season {} has wrong rain chance > 100%", zone_id, season);
                }

                if (wzc.data[season].snowChance > 100)
                {
                    wzc.data[season].snowChance = 25;
                    TC_LOG_ERROR("sql.sql", "Weather for zone {} season {} has wrong snow chance > 100%", zone_id, season);
                }

                if (wzc.data[season].stormChance > 100)
                {
                    wzc.data[season].stormChance = 25;
                    TC_LOG_ERROR("sql.sql", "Weather for zone {} season {} has wrong storm chance > 100%", zone_id, season);
                }
            }

            wzc.ScriptId = sObjectMgr->GetScriptId(fields[13].GetStringView());

            ++count;
        }
        while (result->NextRow());

        TC_LOG_INFO("server.loading", ">> Loaded {} weather definitions in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
    }

    LoadWeatherOverhaulData();
}

} // namespace
