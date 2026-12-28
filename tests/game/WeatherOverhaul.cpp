#include "tc_catch2.h"

#include "../../src/server/game/Weather/Weather.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace
{
WeatherSeasonChances Season(uint32 rain, uint32 snow, uint32 storm)
{
    return { rain, snow, storm };
}

std::function<uint32(uint32, uint32)> ConstantRng(uint32 value)
{
    return [value](uint32 lo, uint32 hi) { return std::clamp(value, lo, hi); };
}

class Lcg
{
    public:
        explicit Lcg(uint64 seed) : _state(seed) { }

        uint32 Next(uint32 lo, uint32 hi)
        {
            _state = _state * 6364136223846793005ULL + 1442695040888963407ULL;
            uint32 span = hi - lo + 1;
            return lo + uint32((_state >> 33) % span);
        }

        std::function<uint32(uint32, uint32)> Func()
        {
            return [this](uint32 lo, uint32 hi) { return Next(lo, hi); };
        }

    private:
        uint64 _state;
};

std::vector<WeatherPhase> RunEpisodeTransitions(WeatherOverhaulMachine& machine, WeatherSeasonChances const& season, WeatherOverhaulData const& data, std::function<uint32(uint32, uint32)> const& rng, std::vector<WeatherPhase>* allTicks = nullptr)
{
    machine.ClearCooldown = 0;
    std::vector<WeatherPhase> transitions;
    WeatherPhase phase = AdvanceWeatherOverhaul(machine, season, data, rng);
    if (phase == WeatherPhase::Clear)
        return transitions;

    transitions.push_back(phase);
    if (allTicks)
        allTicks->push_back(phase);

    for (int i = 0; i < 64 && machine.Active; ++i)
    {
        phase = AdvanceWeatherOverhaul(machine, season, data, rng);
        if (phase == WeatherPhase::Clear)
            break;
        if (allTicks)
            allTicks->push_back(phase);
        if (transitions.back() != phase)
            transitions.push_back(phase);
    }
    return transitions;
}

bool Contains(std::vector<WeatherPhase> const& phases, WeatherPhase phase)
{
    return std::find(phases.begin(), phases.end(), phase) != phases.end();
}

bool IsThunderPhase(WeatherPhase phase)
{
    return phase == WeatherPhase::ThunderLight || phase == WeatherPhase::ThunderHeavy;
}
}

TEST_CASE("Overhaul thunderstorm rain follows the planned stage order", "[WeatherOverhaul]")
{
    WeatherOverhaulMachine machine;
    WeatherOverhaulData data;
    data.ThunderChance = 100;
    data.BlizzardChance = 0;

    std::vector<WeatherPhase> allTicks;
    std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, Season(100, 0, 0), data, ConstantRng(30), &allTicks);
    std::vector<WeatherPhase> expected = {
        WeatherPhase::PreStorm, WeatherPhase::LightRain, WeatherPhase::MediumRain,
        WeatherPhase::ThunderLight, WeatherPhase::ThunderHeavy, WeatherPhase::MediumRain
    };
    CHECK(transitions == expected);
    CHECK(allTicks.size() <= WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP);
    CHECK(machine.ClearCooldown == 8);
}

TEST_CASE("Overhaul rain peaks obey light, medium, heavy and thunder limits", "[WeatherOverhaul]")
{
    WeatherOverhaulData data;
    data.ThunderChance = 0;
    data.BlizzardChance = 0;
    WeatherSeasonChances season = Season(100, 0, 0);

    {
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(30));
        CHECK(transitions == std::vector<WeatherPhase>{ WeatherPhase::PreStorm, WeatherPhase::LightRain });
        CHECK_FALSE(Contains(transitions, WeatherPhase::MediumRain));
        CHECK_FALSE(Contains(transitions, WeatherPhase::HeavyRain));
        CHECK_FALSE(Contains(transitions, WeatherPhase::ThunderLight));
    }
    {
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(60));
        CHECK(transitions == std::vector<WeatherPhase>{ WeatherPhase::PreStorm, WeatherPhase::LightRain, WeatherPhase::MediumRain, WeatherPhase::LightRain });
        CHECK_FALSE(Contains(transitions, WeatherPhase::HeavyRain));
        CHECK_FALSE(Contains(transitions, WeatherPhase::ThunderLight));
    }
    {
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(90));
        CHECK(transitions == std::vector<WeatherPhase>{ WeatherPhase::PreStorm, WeatherPhase::LightRain, WeatherPhase::MediumRain, WeatherPhase::HeavyRain, WeatherPhase::MediumRain, WeatherPhase::LightRain });
        CHECK_FALSE(Contains(transitions, WeatherPhase::ThunderLight));
    }
}

TEST_CASE("Overhaul snow reaches blizzard only when blizzard chance allows it", "[WeatherOverhaul]")
{
    WeatherSeasonChances season = Season(0, 100, 0);

    {
        WeatherOverhaulData data;
        data.BlizzardChance = 100;
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> allTicks;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(30), &allTicks);
        std::vector<WeatherPhase> expected = {
            WeatherPhase::LightSnow, WeatherPhase::MediumSnow, WeatherPhase::HeavySnow,
            WeatherPhase::Blizzard, WeatherPhase::HeavySnow, WeatherPhase::MediumSnow, WeatherPhase::LightSnow
        };
        CHECK(transitions == expected);
        CHECK(allTicks.size() <= WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP);
        CHECK(GetOverhaulWeatherState(WeatherPhase::Blizzard) == WEATHER_STATE_BLIZZARD);
    }
    {
        WeatherOverhaulData data;
        data.BlizzardChance = 0;
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(90));
        std::vector<WeatherPhase> expected = {
            WeatherPhase::LightSnow, WeatherPhase::MediumSnow, WeatherPhase::HeavySnow,
            WeatherPhase::MediumSnow, WeatherPhase::LightSnow
        };
        CHECK(transitions == expected);
        CHECK_FALSE(Contains(transitions, WeatherPhase::Blizzard));
    }
}

TEST_CASE("Overhaul sandstorms stay within their cap and peaks", "[WeatherOverhaul]")
{
    WeatherSeasonChances season = Season(0, 0, 100);
    WeatherOverhaulData data;

    {
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> allTicks;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(30), &allTicks);
        CHECK(transitions == std::vector<WeatherPhase>{ WeatherPhase::LightSand, WeatherPhase::MediumSand });
        CHECK_FALSE(Contains(transitions, WeatherPhase::HeavySand));
        CHECK(allTicks.size() <= WEATHER_OVERHAUL_SAND_TICK_CAP);
    }
    {
        WeatherOverhaulMachine machine;
        std::vector<WeatherPhase> allTicks;
        std::vector<WeatherPhase> transitions = RunEpisodeTransitions(machine, season, data, ConstantRng(90), &allTicks);
        CHECK(transitions == std::vector<WeatherPhase>{ WeatherPhase::LightSand, WeatherPhase::MediumSand, WeatherPhase::HeavySand, WeatherPhase::MediumSand });
        CHECK(allTicks.size() <= WEATHER_OVERHAUL_SAND_TICK_CAP);
    }
}

TEST_CASE("Overhaul hard cap clears an overlong episode", "[WeatherOverhaul]")
{
    WeatherOverhaulMachine machine;
    machine.Active = true;
    machine.Kind = WeatherEpisodeKind::Rain;
    machine.Peak = WeatherPhase::HeavyRain;
    machine.Phase = WeatherPhase::HeavyRain;
    machine.Steps[0] = { WeatherPhase::HeavyRain, 40 };
    machine.StepCount = 1;
    machine.PhaseTicksLeft = 40;
    machine.EpisodeTicks = 0;

    WeatherOverhaulData data;
    WeatherSeasonChances season = Season(100, 0, 0);
    int nonClearTicks = 0;
    WeatherPhase phase = WeatherPhase::Clear;
    for (int i = 0; i < 20; ++i)
    {
        phase = AdvanceWeatherOverhaul(machine, season, data, ConstantRng(30));
        if (phase != WeatherPhase::Clear)
            ++nonClearTicks;
    }
    CHECK(nonClearTicks == WEATHER_OVERHAUL_RAIN_SNOW_TICK_CAP);
    CHECK(phase == WeatherPhase::Clear);
    CHECK_FALSE(machine.Active);
}

TEST_CASE("Overhaul clear cooldown always gives at least three clear ticks", "[WeatherOverhaul]")
{
    WeatherOverhaulMachine machine;
    WeatherOverhaulData data;
    WeatherSeasonChances season = Season(45, 25, 20);
    Lcg rng(0x5EED1234ULL);
    auto func = rng.Func();

    WeatherPhase lastPhase = WeatherPhase::Clear;
    bool watchingClear = false;
    int clearTicksAfterEnd = 0;
    int episodes = 0;

    for (int i = 0; i < 300000 && episodes < 2000; ++i)
    {
        WeatherPhase phase = AdvanceWeatherOverhaul(machine, season, data, func);
        if (lastPhase != WeatherPhase::Clear && phase == WeatherPhase::Clear)
        {
            watchingClear = true;
            clearTicksAfterEnd = 0;
        }
        else if (watchingClear)
        {
            if (phase == WeatherPhase::Clear)
                ++clearTicksAfterEnd;
            else
            {
                CHECK(clearTicksAfterEnd >= 3);
                watchingClear = false;
                ++episodes;
            }
        }
        lastPhase = phase;
    }
    CHECK(episodes >= 2000);
}

TEST_CASE("Overhaul thunder and blizzard episode shares match configured chances", "[WeatherOverhaul]")
{
    {
        WeatherOverhaulMachine machine;
        WeatherOverhaulData data;
        data.ThunderChance = 20;
        WeatherSeasonChances season = Season(100, 0, 0);
        Lcg rng(0xABCDEF01ULL);
        auto func = rng.Func();

        WeatherPhase lastPhase = WeatherPhase::Clear;
        bool inRainEpisode = false;
        bool sawThunder = false;
        int rainEpisodes = 0;
        int thunderEpisodes = 0;

        for (int i = 0; i < 300000; ++i)
        {
            WeatherPhase phase = AdvanceWeatherOverhaul(machine, season, data, func);
            if (phase == WeatherPhase::PreStorm && lastPhase != WeatherPhase::PreStorm && !inRainEpisode)
            {
                inRainEpisode = true;
                sawThunder = false;
                ++rainEpisodes;
            }
            if (inRainEpisode && IsThunderPhase(phase))
                sawThunder = true;
            if (lastPhase != WeatherPhase::Clear && phase == WeatherPhase::Clear && inRainEpisode)
            {
                if (sawThunder)
                    ++thunderEpisodes;
                inRainEpisode = false;
            }
            lastPhase = phase;
        }
        REQUIRE(rainEpisodes > 5000);
        double share = double(thunderEpisodes) / double(rainEpisodes);
        CHECK(std::fabs(share - 0.20) <= 0.03);
    }
    {
        WeatherOverhaulMachine machine;
        WeatherOverhaulData data;
        data.BlizzardChance = 25;
        WeatherSeasonChances season = Season(0, 100, 0);
        Lcg rng(0x10293847ULL);
        auto func = rng.Func();

        WeatherPhase lastPhase = WeatherPhase::Clear;
        bool inSnowEpisode = false;
        bool sawBlizzard = false;
        int snowEpisodes = 0;
        int blizzardEpisodes = 0;

        for (int i = 0; i < 300000; ++i)
        {
            WeatherPhase phase = AdvanceWeatherOverhaul(machine, season, data, func);
            if (phase == WeatherPhase::LightSnow && lastPhase != WeatherPhase::LightSnow && !inSnowEpisode)
            {
                inSnowEpisode = true;
                sawBlizzard = false;
                ++snowEpisodes;
            }
            if (inSnowEpisode && phase == WeatherPhase::Blizzard)
                sawBlizzard = true;
            if (lastPhase != WeatherPhase::Clear && phase == WeatherPhase::Clear && inSnowEpisode)
            {
                if (sawBlizzard)
                    ++blizzardEpisodes;
                inSnowEpisode = false;
            }
            lastPhase = phase;
        }
        REQUIRE(snowEpisodes > 5000);
        double share = double(blizzardEpisodes) / double(snowEpisodes);
        CHECK(std::fabs(share - 0.25) <= 0.03);
    }
}

TEST_CASE("Overhaul legacy weather mapping and client rows are stable", "[WeatherOverhaul]")
{
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_FINE, 1.0f) == WeatherPhase::Clear);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.26f) == WeatherPhase::Clear);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.27f) == WeatherPhase::LightRain);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.39f) == WeatherPhase::LightRain);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.40f) == WeatherPhase::MediumRain);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.69f) == WeatherPhase::MediumRain);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.70f) == WeatherPhase::HeavyRain);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_SNOW, 0.27f) == WeatherPhase::LightSnow);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_SNOW, 0.40f) == WeatherPhase::MediumSnow);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_SNOW, 0.70f) == WeatherPhase::HeavySnow);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_SNOW, 0.85f) == WeatherPhase::Blizzard);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_STORM, 0.27f) == WeatherPhase::LightSand);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_STORM, 0.40f) == WeatherPhase::MediumSand);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_STORM, 0.70f) == WeatherPhase::HeavySand);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_THUNDERS, 0.50f) == WeatherPhase::ThunderHeavy);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_BLACKRAIN, 0.50f) == WeatherPhase::HeavyRain);

    CHECK(GetClientWeatherId(WEATHER_STATE_FINE) == 1);
    CHECK(GetClientWeatherId(WEATHER_STATE_LIGHT_RAIN) == 625);
    CHECK(GetClientWeatherId(WEATHER_STATE_MEDIUM_RAIN) == 579);
    CHECK(GetClientWeatherId(WEATHER_STATE_HEAVY_RAIN) == 580);
    CHECK(GetClientWeatherId(WEATHER_STATE_LIGHT_SNOW) == 628);
    CHECK(GetClientWeatherId(WEATHER_STATE_MEDIUM_SNOW) == 629);
    CHECK(GetClientWeatherId(WEATHER_STATE_HEAVY_SNOW) == 630);
    CHECK(GetClientWeatherId(WEATHER_STATE_LIGHT_SANDSTORM) == 598);
    CHECK(GetClientWeatherId(WEATHER_STATE_MEDIUM_SANDSTORM) == 598);
    CHECK(GetClientWeatherId(WEATHER_STATE_HEAVY_SANDSTORM) == 632);
    CHECK(GetClientWeatherId(WEATHER_STATE_THUNDERS) == 584);
    CHECK(GetClientWeatherId(WEATHER_STATE_PRE_STORM) == 581);
    CHECK(GetClientWeatherId(WEATHER_STATE_THUNDER_LIGHT) == 585);
    CHECK(GetClientWeatherId(WEATHER_STATE_THUNDER_HEAVY) == 586);
    CHECK(GetClientWeatherId(WEATHER_STATE_BLIZZARD) == 631);
    CHECK(GetClientWeatherId(WEATHER_STATE_OVERHAUL_HEAVY_RAIN) == WEATHER_OVERHAUL_HEAVY_RAIN_ROW);
    CHECK(WEATHER_OVERHAUL_HEAVY_RAIN_ROW != 580);

    CHECK(GetOverhaulWeatherState(WeatherPhase::PreStorm) == WEATHER_STATE_PRE_STORM);
    CHECK(GetOverhaulWeatherState(WeatherPhase::ThunderLight) == WEATHER_STATE_THUNDER_LIGHT);
    CHECK(GetOverhaulWeatherState(WeatherPhase::ThunderHeavy) == WEATHER_STATE_THUNDER_HEAVY);
    CHECK(GetOverhaulWeatherState(WeatherPhase::Blizzard) == WEATHER_STATE_BLIZZARD);
    CHECK(GetOverhaulWeatherState(WeatherPhase::HeavyRain) == WEATHER_STATE_OVERHAUL_HEAVY_RAIN);
    CHECK(GetOverhaulPhaseIntensity(WeatherPhase::Clear) == 0.0f);
    CHECK(GetOverhaulPhaseIntensity(WeatherPhase::HeavyRain) >= 0.70f);
}

TEST_CASE("Overhaul raw weather rows normalize to legacy states for server consumers", "[WeatherOverhaul]")
{
    CHECK(ToLegacyWeatherState(WEATHER_STATE_OVERHAUL_HEAVY_RAIN) == WEATHER_STATE_HEAVY_RAIN);
    CHECK(ToLegacyWeatherState(WEATHER_STATE_PRE_STORM) == WEATHER_STATE_FINE);
    CHECK(ToLegacyWeatherState(WEATHER_STATE_THUNDER_LIGHT) == WEATHER_STATE_THUNDERS);
    CHECK(ToLegacyWeatherState(WEATHER_STATE_THUNDER_HEAVY) == WEATHER_STATE_THUNDERS);
    CHECK(ToLegacyWeatherState(WEATHER_STATE_BLIZZARD) == WEATHER_STATE_HEAVY_SNOW);

    WeatherState const legacyStates[] = {
        WEATHER_STATE_FINE, WEATHER_STATE_FOG, WEATHER_STATE_DRIZZLE,
        WEATHER_STATE_LIGHT_RAIN, WEATHER_STATE_MEDIUM_RAIN, WEATHER_STATE_HEAVY_RAIN,
        WEATHER_STATE_LIGHT_SNOW, WEATHER_STATE_MEDIUM_SNOW, WEATHER_STATE_HEAVY_SNOW,
        WEATHER_STATE_LIGHT_SANDSTORM, WEATHER_STATE_MEDIUM_SANDSTORM, WEATHER_STATE_HEAVY_SANDSTORM,
        WEATHER_STATE_THUNDERS, WEATHER_STATE_BLACKRAIN, WEATHER_STATE_BLACKSNOW
    };
    for (WeatherState legacy : legacyStates)
        CHECK(ToLegacyWeatherState(legacy) == legacy);

    CHECK(ToLegacyWeatherState(WEATHER_STATE_OVERHAUL_HEAVY_RAIN) == WeatherState(5));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_OVERHAUL_HEAVY_RAIN) != WeatherState(3));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_BLIZZARD) == WeatherState(8));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_BLIZZARD) != WeatherState(7));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_PRE_STORM) == WeatherState(0));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_PRE_STORM) != WeatherState(2));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_PRE_STORM) != WeatherState(3));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_THUNDER_LIGHT) == WeatherState(86));
    CHECK(ToLegacyWeatherState(WEATHER_STATE_THUNDER_HEAVY) == WeatherState(86));
}

TEST_CASE("Overhaul lightning storm ids map only thunder phases and states", "[WeatherOverhaul]")
{
    CHECK(GetLightningStormIdForPhase(WeatherPhase::ThunderLight) == WEATHER_LIGHTNING_STORM_THUNDER_LIGHT);
    CHECK(GetLightningStormIdForPhase(WeatherPhase::ThunderHeavy) == WEATHER_LIGHTNING_STORM_THUNDER_HEAVY);
    CHECK(WEATHER_LIGHTNING_STORM_THUNDER_LIGHT == 133);
    CHECK(WEATHER_LIGHTNING_STORM_THUNDER_HEAVY == 134);

    WeatherPhase const nonThunderPhases[] = {
        WeatherPhase::Clear, WeatherPhase::PreStorm,
        WeatherPhase::LightRain, WeatherPhase::MediumRain, WeatherPhase::HeavyRain,
        WeatherPhase::LightSnow, WeatherPhase::MediumSnow, WeatherPhase::HeavySnow, WeatherPhase::Blizzard,
        WeatherPhase::LightSand, WeatherPhase::MediumSand, WeatherPhase::HeavySand
    };
    for (WeatherPhase phase : nonThunderPhases)
        CHECK(GetLightningStormIdForPhase(phase) == 0);

    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_THUNDER_LIGHT) == 133);
    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_THUNDER_HEAVY) == 134);
    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_THUNDERS) == 134);
    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_PRE_STORM) == 0);
    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_FINE) == 0);
    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_HEAVY_RAIN) == 0);
    CHECK(GetLightningStormIdForWeatherState(WEATHER_STATE_BLIZZARD) == 0);

    CHECK(IsValidClientLightningStormId(133));
    CHECK(IsValidClientLightningStormId(134));
    CHECK(IsValidClientLightningStormId(135));
    CHECK_FALSE(IsValidClientLightningStormId(0));
    CHECK_FALSE(IsValidClientLightningStormId(132));
    CHECK_FALSE(IsValidClientLightningStormId(136));
}
