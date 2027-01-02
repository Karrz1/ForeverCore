#include "tc_catch2.h"

#include "../../src/server/game/Weather/Weather.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <sstream>
#include <string>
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

struct StartedEpisode
{
    WeatherEpisodeKind Kind = WeatherEpisodeKind::None;
    WeatherEpisodeVariant Variant = WeatherEpisodeVariant::Default;
    std::vector<WeatherOverhaulStep> Steps;
    uint32 PeakRowId = 1;
};

StartedEpisode Snapshot(WeatherOverhaulMachine const& machine)
{
    StartedEpisode episode;
    episode.Kind = machine.Kind;
    episode.Variant = machine.Variant;
    episode.PeakRowId = machine.PeakRowId;
    episode.Steps.assign(machine.Steps, machine.Steps + machine.StepCount);
    return episode;
}

StartedEpisode StartOne(WeatherOverhaulData const& data, WeatherSeasonChances const& season, uint32 rngValue, int8 hour)
{
    WeatherOverhaulMachine machine;
    machine.ClearCooldown = 0;
    AdvanceWeatherOverhaul(machine, season, data, ConstantRng(rngValue), hour);
    REQUIRE(machine.Active);
    return Snapshot(machine);
}

std::vector<StartedEpisode> RollEpisodes(WeatherOverhaulData const& data, WeatherSeasonChances const& season, int8 hour, Lcg& rng, int attempts)
{
    std::vector<StartedEpisode> episodes;
    for (int i = 0; i < attempts; ++i)
    {
        WeatherOverhaulMachine machine;
        machine.ClearCooldown = 0;
        AdvanceWeatherOverhaul(machine, season, data, rng.Func(), hour);
        if (machine.Active)
            episodes.push_back(Snapshot(machine));
    }
    return episodes;
}

bool HasRow(StartedEpisode const& episode, uint32 rowId)
{
    for (WeatherOverhaulStep const& step : episode.Steps)
        if (step.RowId == rowId)
            return true;
    return false;
}

int FirstRowIndex(StartedEpisode const& episode, uint32 rowId)
{
    for (size_t i = 0; i < episode.Steps.size(); ++i)
        if (episode.Steps[i].RowId == rowId)
            return int(i);
    return -1;
}

bool HasStep(StartedEpisode const& episode, uint32 rowId, float intensity)
{
    for (WeatherOverhaulStep const& step : episode.Steps)
        if (step.RowId == rowId && std::fabs(step.Intensity - intensity) <= 0.001f)
            return true;
    return false;
}

std::function<uint32(uint32, uint32)> SequenceRng(std::vector<uint32> values)
{
    auto next = std::make_shared<size_t>(0);
    auto const sequence = std::make_shared<std::vector<uint32>>(std::move(values));
    return [sequence, next](uint32 lo, uint32 hi)
    {
        if (*next >= sequence->size())
            return lo;
        return std::clamp((*sequence)[(*next)++], lo, hi);
    };
}

uint32 TotalTicks(StartedEpisode const& episode)
{
    uint32 ticks = 0;
    for (WeatherOverhaulStep const& step : episode.Steps)
        ticks += step.Ticks;
    return ticks;
}

WeatherOverhaulData IsolatedProfile(WeatherProfileId profile)
{
    WeatherOverhaulData data = MakeOverhaulData(uint8(profile));
    data.DryThunderChance = 0;
    data.FogChance = 0;
    data.SandChance = 0;
    data.SnowChance = 0;
    data.MaxSandPeak = 0;
    data.MaxSnowPeak = 0;
    return data;
}

std::set<uint32> EpisodeRows(std::vector<StartedEpisode> const& episodes)
{
    std::set<uint32> rows;
    for (StartedEpisode const& episode : episodes)
        for (WeatherOverhaulStep const& step : episode.Steps)
            rows.insert(step.RowId);
    return rows;
}

std::set<uint32> ReadOnlyRows(std::vector<StartedEpisode> const& episodes, std::initializer_list<uint32> interesting)
{
    std::set<uint32> rows;
    for (StartedEpisode const& episode : episodes)
        for (WeatherOverhaulStep const& step : episode.Steps)
            for (uint32 row : interesting)
                if (step.RowId == row)
                    rows.insert(row);
    return rows;
}

struct SqlRow
{
    uint32 Zone = 0;
    uint32 ProfileId = 0;
    uint32 Thunder = 0;
    uint32 Blizzard = 0;
    int Dry = -1;
    int Thundersnow = -1;
    int Fog = -1;
    int Snow = -1;
    int Sand = -1;
    int MaxSand = -1;
    int MaxSnow = -1;
    uint32 Enabled = 0;
};

int ParseOptional(std::ssub_match const& match)
{
    return match.str() == "NULL" ? -1 : std::stoi(match.str());
}
}

TEST_CASE("Overhaul sandstorm ladder follows caps, order, and rare lightning", "[WeatherOverhaul]")
{
    WeatherOverhaulData data = IsolatedProfile(WeatherProfileId::DesertSand);
    data.SandChance = 32;
    data.MaxSandPeak = 4;

    StartedEpisode extreme = StartOne(data, Season(0, 0, 100), 95, 12);
    REQUIRE(extreme.Kind == WeatherEpisodeKind::Sandstorm);
    REQUIRE(extreme.Variant == WeatherEpisodeVariant::SandExtreme);
    CHECK(HasRow(extreme, 529));
    CHECK(HasRow(extreme, 599));
    CHECK(HasRow(extreme, 600));
    CHECK(HasRow(extreme, 598));
    CHECK(HasRow(extreme, 602));
    int row599 = FirstRowIndex(extreme, 599);
    int row600 = FirstRowIndex(extreme, 600);
    int row598 = FirstRowIndex(extreme, 598);
    int row632First = FirstRowIndex(extreme, 632);
    int row602 = FirstRowIndex(extreme, 602);
    int row603 = FirstRowIndex(extreme, 603);
    CHECK(row599 < row600);
    CHECK(row600 < row598);
    CHECK(row598 < row632First);
    CHECK(row632First < row602);
    CHECK(row602 < row603);
    for (WeatherOverhaulStep const& step : extreme.Steps)
    {
        CHECK((IsValidClientLightningStormId(step.LightningStormId) || step.LightningStormId == 0));
        CHECK(step.LightningStormId != WEATHER_LIGHTNING_STORM_THUNDER_HEAVY);
        if (step.LightningStormId)
            CHECK((step.RowId == 603 || step.RowId == 602));
    }
    CHECK(extreme.Steps.back().LightningStormId == 0);
    CHECK(TotalTicks(extreme) <= WEATHER_OVERHAUL_SAND_TICK_CAP);

    StartedEpisode standard = StartOne(data, Season(0, 0, 100), 30, 12);
    REQUIRE(standard.Variant == WeatherEpisodeVariant::SandStandard);
    CHECK(HasRow(standard, 601));
    CHECK(HasRow(standard, 632));
    CHECK_FALSE(HasRow(standard, 602));
    CHECK_FALSE(HasRow(standard, 603));
    CHECK(TotalTicks(standard) >= 10);
    CHECK(TotalTicks(standard) <= 12);

    StartedEpisode light = StartOne(data, Season(0, 0, 100), 10, 12);
    REQUIRE(light.Variant == WeatherEpisodeVariant::SandLight);
    CHECK(HasRow(light, 529));
    CHECK(HasRow(light, 599));
    CHECK(HasRow(light, 600));
    CHECK(HasRow(light, 598));
    CHECK_FALSE(HasRow(light, 601));
    CHECK_FALSE(HasRow(light, 632));
    CHECK_FALSE(HasRow(light, 602));

    WeatherOverhaulData desolace = IsolatedProfile(WeatherProfileId::AridFlat);
    desolace.SandChance = 45;
    desolace.MaxSandPeak = 3;
    for (uint32 rngValue : { 1u, 30u, 60u, 95u, 99u })
    {
        StartedEpisode episode = StartOne(desolace, Season(0, 0, 100), rngValue, 12);
        REQUIRE(episode.Kind == WeatherEpisodeKind::Sandstorm);
        CHECK_FALSE(HasRow(episode, 602));
        CHECK(episode.Steps.back().LightningStormId == 0);
        CHECK(TotalTicks(episode) <= WEATHER_OVERHAUL_SAND_TICK_CAP);
    }

    WeatherOverhaulData needles = IsolatedProfile(WeatherProfileId::DesertSand);
    needles.SandChance = 32;
    needles.MaxSandPeak = 3;
    StartedEpisode capped = StartOne(needles, Season(0, 0, 100), 99, 12);
    REQUIRE(capped.Variant == WeatherEpisodeVariant::SandDustWall);
    CHECK(HasRow(capped, 603));
    CHECK_FALSE(HasRow(capped, 602));
}

TEST_CASE("Overhaul snow ladder reaches blizzard only when its cap and chance allow", "[WeatherOverhaul]")
{
    WeatherOverhaulData alpine = IsolatedProfile(WeatherProfileId::AlpineSnow);
    alpine.SnowChance = 32;
    alpine.BlizzardChance = 30;
    alpine.ThundersnowChance = 0;
    alpine.MaxSnowPeak = 3;

    StartedEpisode blizzard = StartOne(alpine, Season(0, 100, 0), 30, 12);
    REQUIRE(blizzard.Kind == WeatherEpisodeKind::Snow);
    REQUIRE(blizzard.Variant == WeatherEpisodeVariant::SnowBlizzard);
    int r628 = FirstRowIndex(blizzard, 628);
    int r590 = FirstRowIndex(blizzard, 590);
    int r629 = FirstRowIndex(blizzard, 629);
    int r630 = FirstRowIndex(blizzard, 630);
    int r631 = FirstRowIndex(blizzard, 631);
    int r567 = FirstRowIndex(blizzard, 567);
    CHECK(r628 >= 0);
    CHECK(r628 < r590);
    CHECK(r590 < r629);
    CHECK(r629 < r630);
    CHECK(r630 < r631);
    CHECK(r631 < r567);
    CHECK(blizzard.Steps.front().RowId == 628);
    CHECK(blizzard.Steps.front().Intensity == 0.30f);
    CHECK(HasStep(blizzard, 628, 0.50f));
    CHECK(blizzard.Steps.back().RowId == 628);
    CHECK_FALSE(HasRow(blizzard, 592));
    CHECK(TotalTicks(blizzard) >= 11);
    CHECK(TotalTicks(blizzard) <= 18);
    for (WeatherOverhaulStep const& step : blizzard.Steps)
        CHECK(step.LightningStormId == 0);

    WeatherOverhaulData heavyNoWhiteout = alpine;
    heavyNoWhiteout.BlizzardChance = 0;
    StartedEpisode heavy = StartOne(heavyNoWhiteout, Season(0, 100, 0), 90, 12);
    REQUIRE(heavy.Variant == WeatherEpisodeVariant::SnowHeavy);
    CHECK(HasRow(heavy, 567));
    CHECK_FALSE(HasRow(heavy, 631));
    CHECK(TotalTicks(heavy) >= 10);
    CHECK(TotalTicks(heavy) <= 16);

    WeatherOverhaulData loch = MakeOverhaulData(uint8(WeatherProfileId::HighlandForest));
    loch.FogChance = 0;
    loch.DryThunderChance = 0;
    loch.SnowChance = 12;
    loch.MaxSnowPeak = 1;
    loch.BlizzardChance = 0;
    loch.ThundersnowChance = 0;
    for (uint32 rngValue : { 15u, 30u, 85u, 99u })
    {
        StartedEpisode light = StartOne(loch, Season(0, 100, 0), rngValue, 12);
        REQUIRE(light.Kind == WeatherEpisodeKind::Snow);
        REQUIRE(light.Variant == WeatherEpisodeVariant::SnowLight);
        CHECK_FALSE(HasRow(light, 631));
        CHECK_FALSE(HasRow(light, 567));
        CHECK_FALSE(HasRow(light, 592));
        CHECK(HasStep(light, 628, 0.30f));
        CHECK(HasRow(light, 628));
        CHECK(TotalTicks(light) <= 7);
    }
}

TEST_CASE("Overhaul rain keeps thunder rows paired with their storms", "[WeatherOverhaul]")
{
    WeatherOverhaulData temperate = IsolatedProfile(WeatherProfileId::TemperateForest);
    temperate.ThunderChance = 100;
    StartedEpisode storm = StartOne(temperate, Season(100, 0, 0), 30, 12);
    REQUIRE(storm.Kind == WeatherEpisodeKind::Thunderstorm);
    REQUIRE(storm.Variant == WeatherEpisodeVariant::ThunderstormFull);
    CHECK(storm.Steps.front().RowId == 581);
    CHECK(storm.Steps.back().RowId == 579);
    bool saw585 = false;
    bool saw586 = false;
    for (WeatherOverhaulStep const& step : storm.Steps)
    {
        if (step.RowId == 585)
        {
            saw585 = true;
            CHECK(step.LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_LIGHT);
        }
        if (step.RowId == 586)
        {
            saw586 = true;
            CHECK(step.LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_HEAVY);
        }
    }
    CHECK(saw585);
    CHECK(saw586);
    CHECK(FirstRowIndex(storm, 585) < FirstRowIndex(storm, 586));
    CHECK(storm.Steps.back().LightningStormId == 0);
    CHECK(TotalTicks(storm) >= 7);
    CHECK(TotalTicks(storm) <= 10);

    WeatherOverhaulData gentle = IsolatedProfile(WeatherProfileId::GentleElven);
    gentle.ThunderChance = 100;
    StartedEpisode soft = StartOne(gentle, Season(100, 0, 0), 30, 12);
    REQUIRE(soft.Kind == WeatherEpisodeKind::Thunderstorm);
    REQUIRE(soft.Variant == WeatherEpisodeVariant::ThunderstormSoft);
    CHECK_FALSE(HasRow(soft, 585));
    CHECK_FALSE(HasRow(soft, 586));
    for (WeatherOverhaulStep const& step : soft.Steps)
    {
        CHECK((step.LightningStormId == 0 || step.LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_LIGHT));
        CHECK(step.LightningStormId != WEATHER_LIGHTNING_STORM_THUNDER_HEAVY);
    }
    CHECK(soft.Steps.back().LightningStormId == 0);
    CHECK(HasRow(soft, 569));

    WeatherOverhaulData gentleDefault = MakeOverhaulData(uint8(WeatherProfileId::GentleElven));
    CHECK(gentleDefault.ThunderChance == 0);
    CHECK(GetWeatherProfile(uint8(WeatherProfileId::GentleElven))->AllowHeavyThunder == false);
    CHECK(GetWeatherProfile(uint8(WeatherProfileId::ElvenMarsh))->AllowHeavyThunder == false);
    CHECK(GetWeatherProfile(uint8(WeatherProfileId::MountainForestHyjal))->AllowHeavyThunder == false);
}

TEST_CASE("Overhaul dry thunder uses overcast or clear bases with zero-storm ends", "[WeatherOverhaul]")
{
    WeatherOverhaulData blasted = MakeOverhaulData(uint8(WeatherProfileId::ScarredBadland));
    blasted.DryThunderChance = 38;
    blasted.SandChance = 0;
    blasted.MaxSandPeak = 0;

    StartedEpisode overcast = StartOne(blasted, Season(0, 0, 0), 30, 12);
    REQUIRE(overcast.Kind == WeatherEpisodeKind::DryThunder);
    REQUIRE(overcast.Variant == WeatherEpisodeVariant::Default);
    CHECK(overcast.Steps.front().RowId == 581);
    CHECK(overcast.Steps.front().LightningStormId == 0);
    CHECK(overcast.Steps.back().RowId == 581);
    CHECK(overcast.Steps.back().LightningStormId == 0);
    bool sawLight = false;
    for (WeatherOverhaulStep const& step : overcast.Steps)
        if (step.LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_LIGHT)
            sawLight = true;
    CHECK(sawLight);
    CHECK(FirstRowIndex(overcast, 581) == 0);

    StartedEpisode clear = StartOne(blasted, Season(0, 0, 0), 15, 12);
    REQUIRE(clear.Kind == WeatherEpisodeKind::DryThunder);
    REQUIRE(clear.Variant == WeatherEpisodeVariant::DryClear);
    for (WeatherOverhaulStep const& step : clear.Steps)
        CHECK(step.RowId == 1);
    CHECK(clear.Steps.front().LightningStormId == 0);
    CHECK(clear.Steps.back().LightningStormId == 0);
    bool sawClearLight = false;
    for (WeatherOverhaulStep const& step : clear.Steps)
        if (step.LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_LIGHT)
            sawClearLight = true;
    CHECK(sawClearLight);

    WeatherOverhaulData gentle = MakeOverhaulData(uint8(WeatherProfileId::GentleElven));
    gentle.DryThunderChance = 8;
    gentle.FogChance = 0;
    for (uint32 rngValue : { 10u, 15u, 30u })
    {
        StartedEpisode dry = StartOne(gentle, Season(0, 0, 0), rngValue, 12);
        REQUIRE(dry.Kind == WeatherEpisodeKind::DryThunder);
        for (WeatherOverhaulStep const& step : dry.Steps)
            CHECK(step.LightningStormId != WEATHER_LIGHTNING_STORM_THUNDER_HEAVY);
    }
}

TEST_CASE("Overhaul templates never overlay storms on baked thunder rows and end clear of storm", "[WeatherOverhaul]")
{
    uint32 const bakedRows[] = { 487, 589, 613, 626, 635 };
    for (uint32 row : bakedRows)
        CHECK(IsBakedThunderRow(row));
    uint32 const retiredRows[] = { 511, 527, 592, 597, 612 };
    for (uint32 row : retiredRows)
        CHECK_FALSE(IsBakedThunderRow(row));
    uint32 const clearRows[] = { 538, 560, 567, 569, 585, 598, 603, 624, 632 };
    for (uint32 row : clearRows)
        CHECK_FALSE(IsBakedThunderRow(row));

    WeatherSeasonChances seasons[] = { Season(30, 10, 5), Season(10, 35, 5), Season(30, 0, 20), Season(10, 25, 20) };
    int8 const hours[] = { 12, 17, 22 };
    int episodeCount = 0;
    uint64 seed = 0xC0FFEE12ULL;
    for (uint8 profileId = 1; profileId <= 26; ++profileId)
    {
        WeatherOverhaulData data = MakeOverhaulData(profileId);
        for (WeatherSeasonChances const& season : seasons)
        {
            for (int8 hour : hours)
            {
                Lcg rng(seed++ + profileId * 1009ULL);
                for (int i = 0; i < 12; ++i)
                {
                    WeatherOverhaulMachine machine;
                    machine.ClearCooldown = 0;
                    AdvanceWeatherOverhaul(machine, season, data, rng.Func(), hour);
                    if (!machine.Active)
                        continue;
                    ++episodeCount;
                    REQUIRE(machine.StepCount > 0);
                    for (uint8 s = 0; s < machine.StepCount; ++s)
                    {
                        WeatherOverhaulStep const& step = machine.Steps[s];
                        bool const retired = std::find(std::begin(retiredRows), std::end(retiredRows), step.RowId) != std::end(retiredRows);
                        CHECK_FALSE(retired);
                        if (IsBakedThunderRow(step.RowId))
                            CHECK(step.LightningStormId == 0);
                        CHECK(step.LightningStormId != 135);
                        CHECK(step.Ticks > 0);
                    }
                    CHECK(machine.Steps[machine.StepCount - 1].LightningStormId == 0);
                }
            }
        }
    }
    CHECK(episodeCount > 1000);
}

TEST_CASE("Overhaul fog and snow variants avoid addon-contradictory retired rows", "[WeatherOverhaul]")
{
    auto startWith = [](WeatherOverhaulData const& data, WeatherSeasonChances const& season, std::vector<uint32> sequence, int8 hour)
    {
        WeatherOverhaulMachine machine;
        machine.ClearCooldown = 0;
        AdvanceWeatherOverhaul(machine, season, data, SequenceRng(std::move(sequence)), hour);
        REQUIRE(machine.Active);
        return Snapshot(machine);
    };

    {
        WeatherOverhaulData autumn = IsolatedProfile(WeatherProfileId::AutumnCoast);
        autumn.FogChance = 100;
        StartedEpisode squall = StartOne(autumn, Season(0, 0, 0), 45, 12);
        REQUIRE(squall.Kind == WeatherEpisodeKind::Fog);
        REQUIRE(squall.Variant == WeatherEpisodeVariant::FogDarkSquall);
        CHECK(squall.PeakRowId == 569);
        REQUIRE(squall.Steps.size() == 3);
        CHECK(squall.Steps[0].RowId == 581);
        CHECK(squall.Steps[0].LightningStormId == 0);
        CHECK(squall.Steps[1].RowId == 569);
        CHECK(squall.Steps[1].Intensity == 0.95f);
        CHECK(squall.Steps[1].Ticks == 2);
        CHECK(squall.Steps[1].LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_HEAVY);
        CHECK(squall.Steps[2].RowId == 538);
        CHECK_FALSE(HasRow(squall, 612));
    }
    {
        WeatherOverhaulData mountain = IsolatedProfile(WeatherProfileId::MountainWild);
        mountain.FogChance = 100;
        StartedEpisode wind = StartOne(mountain, Season(0, 0, 0), 60, 12);
        REQUIRE(wind.Kind == WeatherEpisodeKind::Fog);
        REQUIRE(wind.Variant == WeatherEpisodeVariant::FogWind);
        CHECK(wind.PeakRowId == 525);
        REQUIRE(wind.Steps.size() == 3);
        CHECK(wind.Steps[0].RowId == 538);
        CHECK(wind.Steps[1].RowId == 525);
        CHECK(wind.Steps[1].Intensity == 1.00f);
        CHECK(wind.Steps[1].Ticks == 2);
        CHECK(wind.Steps[2].RowId == 538);
        CHECK_FALSE(HasRow(wind, 527));
    }
    {
        WeatherOverhaulData marsh = IsolatedProfile(WeatherProfileId::ElvenMarsh);
        marsh.FogChance = 100;
        StartedEpisode sheltered = StartOne(marsh, Season(0, 0, 0), 36, 12);
        REQUIRE(sheltered.Kind == WeatherEpisodeKind::Fog);
        REQUIRE(sheltered.Variant == WeatherEpisodeVariant::FogSheltered);
        CHECK(sheltered.PeakRowId == 525);
        REQUIRE(sheltered.Steps.size() == 3);
        CHECK(sheltered.Steps[0].RowId == 538);
        CHECK(sheltered.Steps[1].RowId == 525);
        CHECK(sheltered.Steps[1].Intensity == 1.00f);
        CHECK(sheltered.Steps[1].Ticks == 3);
        CHECK(sheltered.Steps[2].RowId == 538);
        CHECK_FALSE(HasRow(sheltered, 511));
    }
    {
        WeatherOverhaulData elven = IsolatedProfile(WeatherProfileId::GentleElven);
        elven.FogChance = 100;
        StartedEpisode creeping = startWith(elven, Season(0, 0, 0), { 22, 22, 2, 1 }, 12);
        REQUIRE(creeping.Kind == WeatherEpisodeKind::Fog);
        REQUIRE(creeping.Variant == WeatherEpisodeVariant::FogCreeping);
        CHECK(creeping.PeakRowId == 525);
        REQUIRE(creeping.Steps.size() == 3);
        CHECK(creeping.Steps[0].RowId == 525);
        CHECK(creeping.Steps[0].Ticks == 2);
        CHECK(creeping.Steps[1].RowId == 538);
        CHECK(creeping.Steps[1].Intensity == 0.85f);
        CHECK(creeping.Steps[1].Ticks == 1);
        CHECK(creeping.Steps[2].RowId == 525);
        CHECK(creeping.Steps[2].Ticks == 1);
        CHECK_FALSE(HasRow(creeping, 597));

        StartedEpisode plain = startWith(elven, Season(0, 0, 0), { 22, 22, 2, 2 }, 12);
        REQUIRE(plain.Variant == WeatherEpisodeVariant::FogCreeping);
        REQUIRE(plain.Steps.size() == 2);
        CHECK(plain.Steps[0].RowId == 525);
        CHECK(plain.Steps[0].Ticks == 2);
        CHECK(plain.Steps[1].RowId == 525);
        CHECK(plain.Steps[1].Ticks == 1);
        CHECK_FALSE(HasRow(plain, 597));
        CHECK_FALSE(HasRow(plain, 538));
    }
    {
        WeatherOverhaulData alpine = IsolatedProfile(WeatherProfileId::AlpineSnow);
        alpine.SnowChance = 100;
        alpine.ThundersnowChance = 100;
        alpine.MaxSnowPeak = 3;
        StartedEpisode baked = StartOne(alpine, Season(0, 100, 0), 1, 12);
        REQUIRE(baked.Kind == WeatherEpisodeKind::Thundersnow);
        REQUIRE(baked.Variant == WeatherEpisodeVariant::ThundersnowBaked);
        CHECK(baked.PeakRowId == 589);
        REQUIRE(baked.Steps.size() == 5);
        CHECK(baked.Steps[0].RowId == 628);
        CHECK(baked.Steps[0].Intensity == 0.30f);
        CHECK(baked.Steps[0].Ticks == 1);
        CHECK(baked.Steps[1].RowId == 635);
        CHECK(baked.Steps[2].RowId == 589);
        CHECK(baked.Steps[3].RowId == 590);
        CHECK(baked.Steps[4].RowId == 628);
        CHECK(baked.Steps[4].Intensity == 0.30f);
        CHECK_FALSE(HasRow(baked, 592));

        StartedEpisode overlay = startWith(alpine, Season(0, 100, 0), { 1, 1, 2, 1, 1, 1, 1, 1 }, 12);
        REQUIRE(overlay.Kind == WeatherEpisodeKind::Thundersnow);
        REQUIRE(overlay.Variant == WeatherEpisodeVariant::ThundersnowOverlay);
        CHECK(overlay.PeakRowId == 567);
        REQUIRE(overlay.Steps.size() == 11);
        CHECK(overlay.Steps.front().RowId == 628);
        CHECK(overlay.Steps.front().Intensity == 0.30f);
        CHECK(overlay.Steps.front().Ticks == 1);
        CHECK(overlay.Steps.back().RowId == 628);
        CHECK(overlay.Steps.back().Intensity == 0.30f);
        CHECK(overlay.Steps.back().Ticks == 1);
        bool sawStorm = false;
        for (WeatherOverhaulStep const& step : overlay.Steps)
            if (step.RowId == 567)
            {
                sawStorm = true;
                CHECK(step.LightningStormId == WEATHER_LIGHTNING_STORM_THUNDER_LIGHT);
            }
        CHECK(sawStorm);
        CHECK_FALSE(HasRow(overlay, 592));
    }
}

TEST_CASE("Overhaul night gating allows fireflies and sparkles only where approved", "[WeatherOverhaul]")
{
    Lcg rng(0xF1E5F1E5ULL);
    WeatherSeasonChances season = Season(30, 0, 0);
    WeatherOverhaulData temperate = MakeOverhaulData(uint8(WeatherProfileId::TemperateForest));
    auto dayTemperate = RollEpisodes(temperate, season, 12, rng, 12000);
    auto nightTemperate = RollEpisodes(temperate, season, 22, rng, 12000);
    CHECK(ReadOnlyRows(dayTemperate, { 624, 620 }).empty());
    CHECK(ReadOnlyRows(nightTemperate, { 624, 620 }).count(624) == 1);
    CHECK(ReadOnlyRows(nightTemperate, { 523 }).empty());

    WeatherOverhaulData coastalMarsh = MakeOverhaulData(uint8(WeatherProfileId::CoastalMarsh));
    auto dayMarsh = RollEpisodes(coastalMarsh, season, 12, rng, 8000);
    auto nightMarsh = RollEpisodes(coastalMarsh, season, 22, rng, 8000);
    CHECK(ReadOnlyRows(dayMarsh, { 624, 620 }).empty());
    CHECK(ReadOnlyRows(nightMarsh, { 624, 620 }).count(624) == 1);

    WeatherOverhaulData hazy = MakeOverhaulData(uint8(WeatherProfileId::HauntedArcane));
    auto dayArcane = RollEpisodes(hazy, season, 12, rng, 12000);
    auto nightArcane = RollEpisodes(hazy, season, 22, rng, 12000);
    size_t daySparkles = 0;
    size_t nightSparkles = 0;
    for (StartedEpisode const& e : dayArcane)
        if (HasRow(e, 523))
            ++daySparkles;
    for (StartedEpisode const& e : nightArcane)
        if (HasRow(e, 523))
            ++nightSparkles;
    CHECK(daySparkles > 0);
    CHECK(nightSparkles > daySparkles);
    CHECK(ReadOnlyRows(dayArcane, { 624, 620 }).empty());
    CHECK(ReadOnlyRows(nightArcane, { 624 }).count(624) == 1);

    for (WeatherProfileId sparkleNoDay : { WeatherProfileId::GentleElven, WeatherProfileId::ElvenMarsh, WeatherProfileId::AutumnCoast, WeatherProfileId::SkyIsle })
    {
        WeatherOverhaulData data = MakeOverhaulData(uint8(sparkleNoDay));
        auto day = RollEpisodes(data, season, 12, rng, 9000);
        auto night = RollEpisodes(data, season, 22, rng, 9000);
        CHECK(ReadOnlyRows(day, { 523 }).empty());
        CHECK(ReadOnlyRows(night, { 523 }).count(523) == 1);
        if (sparkleNoDay == WeatherProfileId::AutumnCoast || sparkleNoDay == WeatherProfileId::SkyIsle)
        {
            CHECK(ReadOnlyRows(day, { 624, 620 }).empty());
            CHECK(ReadOnlyRows(night, { 624 }).count(624) == 1);
        }
    }

    for (WeatherProfileId elven : { WeatherProfileId::GentleElven, WeatherProfileId::ElvenMarsh, WeatherProfileId::MountainForestHyjal })
    {
        WeatherOverhaulData data = MakeOverhaulData(uint8(elven));
        auto day = RollEpisodes(data, season, 12, rng, 12000);
        auto night = RollEpisodes(data, season, 22, rng, 12000);
        CHECK(ReadOnlyRows(day, { 624 }).count(624) == 1);
        CHECK(ReadOnlyRows(night, { 624 }).count(624) == 1);
        if (elven != WeatherProfileId::ElvenMarsh)
        {
            CHECK(ReadOnlyRows(night, { 620 }).count(620) == 1);
            CHECK(ReadOnlyRows(day, { 523 }).empty());
            CHECK(ReadOnlyRows(night, { 523 }).count(523) == 1);
        }
    }
}

TEST_CASE("Overhaul tick interval follows capped day cycle speed", "[WeatherOverhaul]")
{
    CHECK(GetOverhaulTickIntervalMs(1, 4) == 120000);
    CHECK(GetOverhaulTickIntervalMs(2, 4) == 60000);
    CHECK(GetOverhaulTickIntervalMs(3, 4) == 40000);
    CHECK(GetOverhaulTickIntervalMs(4, 4) == 30000);
    CHECK(GetOverhaulTickIntervalMs(12, 4) == 30000);
    CHECK(GetOverhaulTickIntervalMs(24, 4) == 30000);
    CHECK(GetOverhaulTickIntervalMs(12, 8) == 15000);
    CHECK(GetOverhaulTickIntervalMs(24, 8) == 15000);
    CHECK(GetOverhaulTickIntervalMs(24, 1) == 120000);
    CHECK(IsNightShown(18));
    CHECK(IsNightShown(5));
    CHECK(IsNightShown(23));
    CHECK_FALSE(IsNightShown(6));
    CHECK_FALSE(IsNightShown(17));
    CHECK(IsDuskBand(17));
    CHECK(IsDuskBand(6));
    CHECK_FALSE(IsDuskBand(18));
}

TEST_CASE("Overhaul thunder, blizzard, and dry selection shares match configured chances", "[WeatherOverhaul]")
{
    {
        WeatherOverhaulData data = IsolatedProfile(WeatherProfileId::TemperateForest);
        data.ThunderChance = 20;
        Lcg rng(0xABCDEF01ULL);
        int rainEpisodes = 0;
        int thunderEpisodes = 0;
        for (int i = 0; i < 200000; ++i)
        {
            WeatherOverhaulMachine machine;
            machine.ClearCooldown = 0;
            AdvanceWeatherOverhaul(machine, Season(100, 0, 0), data, rng.Func(), 12);
            if (!machine.Active)
                continue;
            if (machine.Kind == WeatherEpisodeKind::Rain)
                ++rainEpisodes;
            else if (machine.Kind == WeatherEpisodeKind::Thunderstorm)
                ++thunderEpisodes;
        }
        REQUIRE(rainEpisodes + thunderEpisodes > 5000);
        double share = double(thunderEpisodes) / double(rainEpisodes + thunderEpisodes);
        CHECK(std::fabs(share - 0.20) <= 0.03);
    }
    {
        WeatherOverhaulData data = IsolatedProfile(WeatherProfileId::AlpineSnow);
        data.SnowChance = 32;
        data.BlizzardChance = 25;
        data.ThundersnowChance = 0;
        data.MaxSnowPeak = 3;
        Lcg rng(0x10293847ULL);
        int snowEpisodes = 0;
        int blizzardEpisodes = 0;
        for (int i = 0; i < 200000; ++i)
        {
            WeatherOverhaulMachine machine;
            machine.ClearCooldown = 0;
            AdvanceWeatherOverhaul(machine, Season(0, 100, 0), data, rng.Func(), 12);
            if (!machine.Active || machine.Kind != WeatherEpisodeKind::Snow)
                continue;
            ++snowEpisodes;
            bool sawBlizzard = false;
            for (uint8 s = 0; s < machine.StepCount; ++s)
                if (machine.Steps[s].RowId == 631)
                    sawBlizzard = true;
            if (sawBlizzard)
                ++blizzardEpisodes;
        }
        REQUIRE(snowEpisodes > 5000);
        double share = double(blizzardEpisodes) / double(snowEpisodes);
        CHECK(std::fabs(share - 0.25) <= 0.03);
    }
    {
        WeatherOverhaulData data = MakeOverhaulData(uint8(WeatherProfileId::ScarredBadland));
        data.DryThunderChance = 35;
        data.SandChance = 0;
        data.MaxSandPeak = 0;
        Lcg rng(0x55443322ULL);
        int attempts = 120000;
        int active = 0;
        int dry = 0;
        for (int i = 0; i < attempts; ++i)
        {
            WeatherOverhaulMachine machine;
            machine.ClearCooldown = 0;
            AdvanceWeatherOverhaul(machine, Season(15, 0, 5), data, rng.Func(), 12);
            if (machine.Active)
                ++active;
            if (machine.Active && machine.Kind == WeatherEpisodeKind::DryThunder)
                ++dry;
        }
        REQUIRE(active > 30000);
        double share = double(dry) / double(attempts);
        CHECK(std::fabs(share - 0.35) <= 0.02);
    }
}

TEST_CASE("Overhaul legacy mappings and adapters cover every new row", "[WeatherOverhaul]")
{
    CHECK(ToLegacyWeatherState(WeatherState(581)) == WEATHER_STATE_FINE);
    CHECK(ToLegacyWeatherState(WeatherState(625)) == WEATHER_STATE_LIGHT_RAIN);
    CHECK(ToLegacyWeatherState(WeatherState(579)) == WEATHER_STATE_MEDIUM_RAIN);
    CHECK(ToLegacyWeatherState(WeatherState(569)) == WEATHER_STATE_HEAVY_RAIN);
    CHECK(ToLegacyWeatherState(WeatherState(585)) == WEATHER_STATE_THUNDERS);
    CHECK(ToLegacyWeatherState(WeatherState(586)) == WEATHER_STATE_THUNDERS);
    CHECK(ToLegacyWeatherState(WeatherState(628)) == WEATHER_STATE_LIGHT_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(590)) == WEATHER_STATE_MEDIUM_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(629)) == WEATHER_STATE_MEDIUM_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(630)) == WEATHER_STATE_HEAVY_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(631)) == WEATHER_STATE_HEAVY_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(567)) == WEATHER_STATE_HEAVY_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(589)) == WEATHER_STATE_LIGHT_SNOW);
    CHECK(ToLegacyWeatherState(WeatherState(635)) == WEATHER_STATE_LIGHT_SNOW);
    for (uint32 fogRow : { 634u, 538u, 525u, 613u, 626u, 620u })
        CHECK(ToLegacyWeatherState(WeatherState(fogRow)) == WEATHER_STATE_FOG);
    CHECK(ToLegacyWeatherState(WeatherState(599)) == WEATHER_STATE_LIGHT_SANDSTORM);
    CHECK(ToLegacyWeatherState(WeatherState(600)) == WEATHER_STATE_LIGHT_SANDSTORM);
    CHECK(ToLegacyWeatherState(WeatherState(598)) == WEATHER_STATE_MEDIUM_SANDSTORM);
    CHECK(ToLegacyWeatherState(WeatherState(601)) == WEATHER_STATE_MEDIUM_SANDSTORM);
    CHECK(ToLegacyWeatherState(WeatherState(603)) == WEATHER_STATE_MEDIUM_SANDSTORM);
    CHECK(ToLegacyWeatherState(WeatherState(632)) == WEATHER_STATE_HEAVY_SANDSTORM);
    CHECK(ToLegacyWeatherState(WeatherState(602)) == WEATHER_STATE_HEAVY_SANDSTORM);
    for (uint32 fineRow : { 487u, 523u, 524u, 528u, 529u, 560u, 624u })
        CHECK(ToLegacyWeatherState(WeatherState(fineRow)) == WEATHER_STATE_FINE);

    CHECK(GetOverhaulWeatherState(WeatherPhase::Clear) == WEATHER_STATE_FINE);
    CHECK(GetOverhaulWeatherState(WeatherPhase::PreStorm) == WEATHER_STATE_PRE_STORM);
    CHECK(GetOverhaulWeatherState(WeatherPhase::LightRain) == WEATHER_STATE_LIGHT_RAIN);
    CHECK(GetOverhaulWeatherState(WeatherPhase::MediumRain) == WeatherState(579));
    CHECK(GetOverhaulWeatherState(WeatherPhase::HeavyRain) == WEATHER_STATE_OVERHAUL_HEAVY_RAIN);
    CHECK(GetOverhaulWeatherState(WeatherPhase::ThunderLight) == WEATHER_STATE_THUNDER_LIGHT);
    CHECK(GetOverhaulWeatherState(WeatherPhase::ThunderHeavy) == WEATHER_STATE_THUNDER_HEAVY);
    CHECK(GetOverhaulWeatherState(WeatherPhase::LightSnow) == WEATHER_STATE_LIGHT_SNOW);
    CHECK(GetOverhaulWeatherState(WeatherPhase::MediumSnow) == WeatherState(629));
    CHECK(GetOverhaulWeatherState(WeatherPhase::HeavySnow) == WEATHER_STATE_HEAVY_SNOW);
    CHECK(GetOverhaulWeatherState(WeatherPhase::Blizzard) == WEATHER_STATE_BLIZZARD);
    CHECK(GetOverhaulWeatherState(WeatherPhase::LightSand) == WeatherState(599));
    CHECK(GetOverhaulWeatherState(WeatherPhase::MediumSand) == WeatherState(601));
    CHECK(GetOverhaulWeatherState(WeatherPhase::HeavySand) == WeatherState(632));
    CHECK(GetOverhaulPhaseIntensity(WeatherPhase::Clear) == 0.0f);
    CHECK(GetOverhaulPhaseIntensity(WeatherPhase::LightSand) == 0.30f);
    CHECK(GetOverhaulPhaseIntensity(WeatherPhase::HeavyRain) >= 0.70f);
    CHECK(GetOverhaulPhaseIntensity(WeatherPhase::HeavySand) == 0.85f);

    CHECK(GetClientWeatherId(WEATHER_STATE_FINE) == 1);
    CHECK(GetClientWeatherId(WEATHER_STATE_LIGHT_RAIN) == 625);
    CHECK(GetClientWeatherId(WEATHER_STATE_MEDIUM_RAIN) == 579);
    CHECK(GetClientWeatherId(WEATHER_STATE_HEAVY_RAIN) == 580);
    CHECK(GetClientWeatherId(WEATHER_STATE_LIGHT_SNOW) == 628);
    CHECK(GetClientWeatherId(WEATHER_STATE_MEDIUM_SNOW) == 629);
    CHECK(GetClientWeatherId(WEATHER_STATE_HEAVY_SNOW) == 630);
    CHECK(GetClientWeatherId(WEATHER_STATE_THUNDERS) == 584);
    CHECK(GetClientWeatherId(WeatherState(625)) == 625);
    CHECK(GetClientWeatherId(WeatherState(620)) == 620);

    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_FINE, 1.0f) == WeatherPhase::Clear);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.26f) == WeatherPhase::Clear);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.27f) == WeatherPhase::LightRain);
    CHECK(PhaseForLegacyWeather(WEATHER_TYPE_RAIN, 0.40f) == WeatherPhase::MediumRain);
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

    CHECK(GetLightningStormIdForPhase(WeatherPhase::ThunderLight) == 133);
    CHECK(GetLightningStormIdForPhase(WeatherPhase::ThunderHeavy) == 134);
    CHECK(GetLightningStormIdForPhase(WeatherPhase::HeavyRain) == 0);
    CHECK(IsValidClientLightningStormId(133));
    CHECK(IsValidClientLightningStormId(134));
    CHECK(IsValidClientLightningStormId(135));
    CHECK_FALSE(IsValidClientLightningStormId(0));
    CHECK_FALSE(IsValidClientLightningStormId(132));
    CHECK_FALSE(IsValidClientLightningStormId(136));

    WeatherState const legacyStates[] = {
        WEATHER_STATE_FINE, WEATHER_STATE_FOG, WEATHER_STATE_DRIZZLE,
        WEATHER_STATE_LIGHT_RAIN, WEATHER_STATE_MEDIUM_RAIN, WEATHER_STATE_HEAVY_RAIN,
        WEATHER_STATE_LIGHT_SNOW, WEATHER_STATE_MEDIUM_SNOW, WEATHER_STATE_HEAVY_SNOW,
        WEATHER_STATE_LIGHT_SANDSTORM, WEATHER_STATE_MEDIUM_SANDSTORM, WEATHER_STATE_HEAVY_SANDSTORM,
        WEATHER_STATE_THUNDERS, WEATHER_STATE_BLACKRAIN, WEATHER_STATE_BLACKSNOW
    };
    for (WeatherState legacy : legacyStates)
        CHECK(ToLegacyWeatherState(legacy) == legacy);
}

TEST_CASE("Overhaul hard cap clears an overlong episode", "[WeatherOverhaul]")
{
    WeatherOverhaulMachine machine;
    machine.Active = true;
    machine.Kind = WeatherEpisodeKind::Rain;
    machine.RowId = 569;
    machine.Intensity = 0.95f;
    machine.Steps[0] = { 569, 0.95f, 40, 0 };
    machine.StepCount = 1;
    machine.PhaseTicksLeft = 40;
    machine.EpisodeTicks = 0;

    WeatherOverhaulData data;
    WeatherSeasonChances season = Season(100, 0, 0);
    int nonClearTicks = 0;
    uint32 row = 1;
    for (int i = 0; i < 30; ++i)
    {
        row = AdvanceWeatherOverhaul(machine, season, data, ConstantRng(30));
        if (machine.Active)
            ++nonClearTicks;
        else if (row == 1 && nonClearTicks > 0)
            break;
    }
    CHECK(nonClearTicks == WEATHER_OVERHAUL_RAIN_THUNDER_TICK_CAP);
    CHECK(row == 1);
    CHECK_FALSE(machine.Active);
}

TEST_CASE("Overhaul clear cooldown always gives at least three clear ticks across all kinds", "[WeatherOverhaul]")
{
    bool seenKinds[10] = {};
    uint64 seed = 0x5EED1234ULL;
    for (uint8 profileId = 1; profileId <= 26; ++profileId)
    {
        WeatherOverhaulData data = MakeOverhaulData(profileId);
        Lcg rng(seed++ + profileId * 7919ULL);
        WeatherOverhaulMachine machine;
        machine.ClearCooldown = 0;
        bool watchingClear = false;
        int clearTicksAfterEnd = 0;
        for (int i = 0; i < 4000; ++i)
        {
            bool const wasActive = machine.Active;
            AdvanceWeatherOverhaul(machine, Season(30, 15, 10), data, rng.Func(), 12);
            if (wasActive && !machine.Active)
            {
                CHECK(machine.ClearCooldown >= 3);
                CHECK(machine.ClearCooldown <= 6);
                watchingClear = true;
                clearTicksAfterEnd = 0;
            }
            else if (watchingClear)
            {
                if (!machine.Active)
                    ++clearTicksAfterEnd;
                else
                {
                    CHECK(clearTicksAfterEnd >= 3);
                    watchingClear = false;
                }
            }
            if (machine.Active)
                seenKinds[size_t(machine.Kind)] = true;
        }
    }
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Rain)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Thunderstorm)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::DryThunder)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Fog)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Sandstorm)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Snow)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Thundersnow)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Ashfall)]);
    CHECK(seenKinds[size_t(WeatherEpisodeKind::Ambience)]);
}

TEST_CASE("Overhaul preview and stored zone storm keep lightning decoupled", "[WeatherOverhaul]")
{
    WeatherPreviewStormPlan omitted = ResolveWeatherPreviewStorm(true, false, false, 0);
    CHECK_FALSE(omitted.SendStorm);
    CHECK(omitted.StormId == 0);

    WeatherPreviewStormPlan explicitStorm = ResolveWeatherPreviewStorm(true, false, true, 134);
    CHECK(explicitStorm.SendStorm);
    CHECK(explicitStorm.StormId == 134);

    WeatherPreviewStormPlan explicitOff = ResolveWeatherPreviewStorm(true, false, true, 0);
    CHECK(explicitOff.SendStorm);
    CHECK(explicitOff.StormId == 0);

    WeatherPreviewStormPlan clearOmitted = ResolveWeatherPreviewStorm(true, true, false, 0);
    CHECK(clearOmitted.SendStorm);
    CHECK(clearOmitted.StormId == 0);

    WeatherPreviewStormPlan clearWithDryLightning = ResolveWeatherPreviewStorm(true, true, true, 134);
    CHECK(clearWithDryLightning.SendStorm);
    CHECK(clearWithDryLightning.StormId == 134);

    WeatherPreviewStormPlan legacy = ResolveWeatherPreviewStorm(false, false, false, 134);
    CHECK(legacy.SendStorm);
    CHECK(legacy.StormId == 0);

    CHECK(IsZoneWeatherOverrideActive(WEATHER_STATE_FINE, 133));
    CHECK_FALSE(IsZoneWeatherOverrideActive(WEATHER_STATE_FINE, 0));
    CHECK(IsZoneWeatherOverrideActive(WEATHER_STATE_THUNDERS, 0));
    CHECK(GetZoneWeatherStormForClient(true, 133) == 133);
    CHECK(GetZoneWeatherStormForClient(true, 0) == 0);
    CHECK(GetZoneWeatherStormForClient(false, 133) == 0);
}

TEST_CASE("Overhaul SQL mapping covers all zones, profiles, caps, and volcanic ash", "[WeatherOverhaul]")
{
    std::filesystem::path const sqlPath = std::filesystem::path(TC_SOURCE_DIR) / "sql" / "custom" / "world" / "2026_12_28_01_world_forever_weather_v2.sql";
    std::ifstream in(sqlPath);
    REQUIRE(in.is_open());

    std::regex const rowPattern(R"(^\s*\((\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(\d+)\))");
    std::vector<SqlRow> rows;
    std::string line;
    while (std::getline(in, line))
    {
        std::smatch match;
        if (!std::regex_search(line, match, rowPattern))
            continue;
        SqlRow row;
        row.Zone = std::stoul(match[1].str());
        row.ProfileId = std::stoul(match[2].str());
        row.Thunder = std::stoul(match[3].str());
        row.Blizzard = std::stoul(match[4].str());
        row.Dry = ParseOptional(match[5]);
        row.Thundersnow = ParseOptional(match[6]);
        row.Fog = ParseOptional(match[7]);
        row.Snow = ParseOptional(match[8]);
        row.Sand = ParseOptional(match[9]);
        row.MaxSand = ParseOptional(match[10]);
        row.MaxSnow = ParseOptional(match[11]);
        row.Enabled = std::stoul(match[12].str());
        rows.push_back(row);
    }

    REQUIRE(rows.size() == 60);
    std::set<uint32> zones;
    std::set<uint32> profiles;
    int enabledCount = 0;
    int disabledCount = 0;
    for (SqlRow const& row : rows)
    {
        CHECK(zones.insert(row.Zone).second);
        WeatherProfile const* profile = GetWeatherProfile(uint8(row.ProfileId));
        REQUIRE(profile != nullptr);
        if (row.Enabled)
        {
            ++enabledCount;
            CHECK(row.ProfileId >= 1);
            CHECK(row.ProfileId <= 26);
            CHECK(row.Thunder <= 100);
            CHECK(row.Blizzard <= 100);
            profiles.insert(row.ProfileId);
        }
        else
        {
            ++disabledCount;
            CHECK(row.ProfileId == 0);
        }
    }
    CHECK(enabledCount == 49);
    CHECK(disabledCount == 11);
    CHECK(profiles.size() == 26);

    auto findRow = [&rows](uint32 zone) -> SqlRow const&
    {
        for (SqlRow const& row : rows)
            if (row.Zone == zone)
                return row;
        FAIL("Zone missing from SQL mapping: " << zone);
        return rows.front();
    };
    auto resolved = [](SqlRow const& row)
    {
        WeatherOverhaulData data = MakeOverhaulData(uint8(row.ProfileId));
        data.ThunderChance = uint8(row.Thunder);
        data.BlizzardChance = uint8(row.Blizzard);
        if (row.Dry >= 0) data.DryThunderChance = uint8(row.Dry);
        if (row.Thundersnow >= 0) data.ThundersnowChance = uint8(row.Thundersnow);
        if (row.Fog >= 0) data.FogChance = uint8(row.Fog);
        if (row.Snow >= 0) data.SnowChance = uint8(row.Snow);
        if (row.Sand >= 0) data.SandChance = uint8(row.Sand);
        if (row.MaxSand >= 0) data.MaxSandPeak = uint8(row.MaxSand);
        if (row.MaxSnow >= 0) data.MaxSnowPeak = uint8(row.MaxSnow);
        return data;
    };

    for (uint32 zone : { 405u, 14u, 17u, 400u })
    {
        SqlRow const& row = findRow(zone);
        CHECK(row.Enabled == 1);
        CHECK(resolved(row).MaxSandPeak <= 3);
        CHECK(resolved(row).MaxSandPeak >= 2);
    }
    CHECK(resolved(findRow(405)).SandChance == 45);
    CHECK(resolved(findRow(17)).DryThunderChance == 36);

    SqlRow const& loch = findRow(38);
    CHECK(loch.Enabled == 1);
    CHECK(resolved(loch).MaxSnowPeak == 1);
    CHECK(resolved(loch).BlizzardChance == 0);
    CHECK(resolved(loch).SnowChance > 0);
    WeatherOverhaulData lochSnow = resolved(loch);
    lochSnow.DryThunderChance = 0;
    lochSnow.FogChance = 0;
    for (uint32 rngValue : { 10u, 50u, 95u })
    {
        StartedEpisode episode = StartOne(lochSnow, Season(0, 100, 0), rngValue, 12);
        REQUIRE(episode.Kind == WeatherEpisodeKind::Snow);
        CHECK_FALSE(HasRow(episode, 631));
    }

    for (uint32 zone : { 45u, 215u, 1638u, 40u })
    {
        SqlRow const& row = findRow(zone);
        WeatherOverhaulData data = resolved(row);
        CHECK(data.MaxSandPeak == 1);
        REQUIRE(data.SandChance > 0);
        data.DryThunderChance = 0;
        data.FogChance = 0;
        data.SnowChance = 0;
        StartedEpisode episode = StartOne(data, Season(0, 0, 100), 95, 12);
        REQUIRE(episode.Kind == WeatherEpisodeKind::Sandstorm);
        CHECK(episode.Variant == WeatherEpisodeVariant::SandLight);
        CHECK_FALSE(HasRow(episode, 601));
        CHECK_FALSE(HasRow(episode, 632));
        CHECK_FALSE(HasRow(episode, 603));
        CHECK_FALSE(HasRow(episode, 602));
    }

    SqlRow const& hyjal = findRow(616);
    CHECK(hyjal.ProfileId == uint8(WeatherProfileId::MountainForestHyjal));
    CHECK(hyjal.Enabled == 1);
    CHECK(hyjal.Blizzard >= 10);
    CHECK(hyjal.Blizzard <= 15);
    CHECK(resolved(hyjal).MaxSnowPeak == 3);

    for (uint32 zone : { 46u, 51u })
    {
        SqlRow const& row = findRow(zone);
        CHECK(row.ProfileId == uint8(WeatherProfileId::Volcanic));
        CHECK(row.Enabled == 1);
    }
    WeatherOverhaulData volcanic = resolved(findRow(46));
    volcanic.DryThunderChance = 0;
    volcanic.SandChance = 0;
    volcanic.MaxSandPeak = 0;
    StartedEpisode ash = StartOne(volcanic, Season(0, 0, 0), 30, 12);
    REQUIRE(ash.Kind == WeatherEpisodeKind::Ashfall);
    CHECK(HasRow(ash, 487));
    for (WeatherOverhaulStep const& step : ash.Steps)
        CHECK(step.LightningStormId == 0);
    CHECK(TotalTicks(ash) >= 3);
    CHECK(TotalTicks(ash) <= 5);

    for (uint32 zone : { 4u, 490u, 616u })
    {
        SqlRow const& row = findRow(zone);
        WeatherProfile const* profile = GetWeatherProfile(uint8(row.ProfileId));
        REQUIRE(profile != nullptr);
        CHECK(profile->AshWeight == 0);
    }
    CHECK(resolved(findRow(4)).DryThunderChance == 38);
    CHECK(resolved(findRow(41)).DryThunderChance == 38);
    for (uint32 zone : { 28u, 139u })
    {
        CHECK(resolved(findRow(zone)).MaxSnowPeak == 0);
        CHECK(resolved(findRow(zone)).BlizzardChance == 0);
    }
    CHECK(resolved(findRow(16756)).MaxSnowPeak == 0);
    CHECK(findRow(16756).Enabled == 1);
    CHECK(findRow(1537).Enabled == 0);
    CHECK(findRow(1537).ProfileId == 0);
}

TEST_CASE("Overhaul SQL keeps seasonal chances out of legacy game_weather", "[WeatherOverhaul]")
{
    std::filesystem::path const sqlPath = std::filesystem::path(TC_SOURCE_DIR) / "sql" / "custom" / "world" / "2026_12_28_00_world_forever_weather_overhaul.sql";
    std::ifstream in(sqlPath);
    REQUIRE(in.is_open());
    std::string const text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

    CHECK(text.find("INSERT INTO `game_weather`") == std::string::npos);
    CHECK(text.find("INSERT IGNORE INTO `game_weather`") == std::string::npos);

    char const* const seasonColumns[] = {
        "spring_rain_chance", "spring_snow_chance", "spring_storm_chance",
        "summer_rain_chance", "summer_snow_chance", "summer_storm_chance",
        "fall_rain_chance", "fall_snow_chance", "fall_storm_chance",
        "winter_rain_chance", "winter_snow_chance", "winter_storm_chance"
    };
    std::size_t const createStart = text.find("CREATE TABLE IF NOT EXISTS `game_weather_overhaul`");
    REQUIRE(createStart != std::string::npos);
    std::size_t const createEnd = text.find(") ENGINE=InnoDB", createStart);
    REQUIRE(createEnd != std::string::npos);
    std::string const createBlock = text.substr(createStart, createEnd - createStart);
    for (char const* column : seasonColumns)
        CHECK(createBlock.find(std::string("`") + column + "`") != std::string::npos);

    std::map<uint32, std::array<int, 12>> const expectedOverhaulSeasons = {
        { 4,     { 0,0,5, 0,0,10, 0,0,5, 0,0,0 } },
        { 8,     { 30,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 16,    { 30,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 40,    { 25,0,0, 15,0,0, 25,0,0, 25,0,0 } },
        { 46,    { 0,0,0, 0,0,0, 0,0,0, 0,0,0 } },
        { 51,    { 0,0,5, 0,0,10, 0,0,5, 0,0,0 } },
        { 130,   { 30,0,0, 25,0,0, 35,5,0, 30,10,0 } },
        { 331,   { 30,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 361,   { 25,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 406,   { 20,0,0, 15,0,0, 20,5,0, 15,10,0 } },
        { 493,   { 30,0,0, 25,0,0, 30,5,0, 25,15,0 } },
        { 1638,  { 15,0,0, 10,0,0, 20,0,0, 15,0,0 } },
        { 1657,  { 25,0,0, 20,0,0, 25,0,0, 25,0,0 } },
        { 16591, { 35,0,0, 30,0,0, 35,0,0, 30,0,0 } },
        { 16593, { 25,0,0, 20,0,0, 30,0,0, 25,0,0 } },
        { 16651, { 25,0,0, 20,0,0, 25,0,0, 20,0,0 } },
        { 16756, { 30,0,0, 25,0,0, 35,0,0, 30,0,0 } },
        { 14,    { 0,0,5, 0,0,15, 0,0,10, 0,0,0 } },
        { 400,   { 0,0,5, 0,0,15, 0,0,10, 0,0,0 } },
        { 1637,  { 0,0,5, 0,0,15, 0,0,10, 0,0,0 } },
        { 616,   { 5,35,0, 5,10,0, 10,30,0, 5,55,0 } }
    };
    std::map<uint32, std::array<int, 12>> const expectedRepairTuples = {
        { 4,     { 15,0,5, 10,0,10, 15,0,5, 15,0,0 } },
        { 8,     { 30,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 16,    { 30,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 40,    { 25,0,0, 15,0,0, 25,0,0, 25,0,0 } },
        { 46,    { 10,0,0, 5,0,0, 10,0,0, 10,0,0 } },
        { 51,    { 5,0,5, 5,0,10, 5,0,5, 5,0,0 } },
        { 130,   { 30,0,0, 25,0,0, 35,5,0, 30,10,0 } },
        { 331,   { 30,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 361,   { 25,0,0, 25,0,0, 30,0,0, 25,0,0 } },
        { 406,   { 20,0,0, 15,0,0, 20,5,0, 15,10,0 } },
        { 493,   { 30,0,0, 25,0,0, 30,5,0, 25,15,0 } },
        { 1638,  { 15,0,0, 10,0,0, 20,0,0, 15,0,0 } },
        { 1657,  { 25,0,0, 20,0,0, 25,0,0, 25,0,0 } },
        { 16591, { 35,0,0, 30,0,0, 35,0,0, 30,0,0 } },
        { 16593, { 25,0,0, 20,0,0, 30,0,0, 25,0,0 } },
        { 16651, { 25,0,0, 20,0,0, 25,0,0, 20,0,0 } },
        { 16756, { 30,0,0, 25,0,0, 35,0,0, 30,0,0 } },
        { 14,    { 10,0,5, 5,0,15, 10,0,10, 15,0,0 } },
        { 400,   { 10,0,5, 5,0,15, 10,0,10, 15,0,0 } },
        { 1637,  { 10,0,5, 5,0,15, 10,0,10, 15,0,0 } },
        { 616,   { 5,35,0, 5,10,0, 10,30,0, 5,55,0 } }
    };
    REQUIRE(expectedOverhaulSeasons.size() == 21);
    REQUIRE(expectedRepairTuples.size() == 21);
    CHECK(expectedOverhaulSeasons.find(17) == expectedOverhaulSeasons.end());
    CHECK(expectedRepairTuples.find(17) == expectedRepairTuples.end());
    for (uint32 zone : { 4u, 14u, 46u, 51u, 400u, 1637u })
    {
        auto const& overhaulSeasons = expectedOverhaulSeasons.at(zone);
        auto const& repairSeasons = expectedRepairTuples.at(zone);
        CHECK(overhaulSeasons[0] == 0);
        CHECK(overhaulSeasons[3] == 0);
        CHECK(overhaulSeasons[6] == 0);
        CHECK(overhaulSeasons[9] == 0);
        CHECK(repairSeasons[0] > 0);
        CHECK(repairSeasons[3] > 0);
        CHECK(repairSeasons[6] > 0);
        CHECK(repairSeasons[9] > 0);
    }

    std::regex const rowPattern(R"(^\s*\((\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+),\s*(NULL|\d+)\))");
    std::map<uint32, std::array<int, 12>> rows;
    int enabledCount = 0;
    int disabledCount = 0;
    std::istringstream insertLines(text);
    std::string line;
    while (std::getline(insertLines, line))
    {
        std::smatch match;
        if (!std::regex_search(line, match, rowPattern))
            continue;

        uint32 zone = std::stoul(match[1].str());
        REQUIRE(rows.find(zone) == rows.end());
        std::array<int, 12> seasons{};
        for (size_t i = 0; i < seasons.size(); ++i)
            seasons[i] = ParseOptional(match[5 + i]);
        rows[zone] = seasons;

        if (std::stoul(match[4].str()) != 0)
            ++enabledCount;
        else
            ++disabledCount;
    }

    CHECK(rows.size() == 60);
    CHECK(enabledCount == 49);
    CHECK(disabledCount == 11);
    for (auto const& [zone, seasons] : rows)
    {
        auto const expected = expectedOverhaulSeasons.find(zone);
        if (expected != expectedOverhaulSeasons.end())
        {
            CHECK(seasons == expected->second);
            for (int value : seasons)
                CHECK((value >= 0 && value <= 100));
        }
        else
        {
            for (int value : seasons)
                CHECK(value == -1);
        }
    }

    std::regex const deletePattern(R"(^\s*\((\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*''\)[,;]?\s*$)");
    std::map<uint32, std::array<int, 12>> deletedRows;
    std::istringstream deleteLines(text);
    while (std::getline(deleteLines, line))
    {
        std::smatch match;
        if (!std::regex_search(line, match, deletePattern))
            continue;

        uint32 zone = std::stoul(match[1].str());
        REQUIRE(deletedRows.find(zone) == deletedRows.end());
        std::array<int, 12> seasons{};
        for (size_t i = 0; i < seasons.size(); ++i)
            seasons[i] = std::stoi(match[2 + i].str());
        deletedRows[zone] = seasons;
    }
    CHECK(deletedRows == expectedRepairTuples);
}

TEST_CASE("Overhaul dry zones with zero stored rain never produce wet episodes", "[WeatherOverhaul]")
{
    struct DryZone
    {
        uint32 Zone;
        WeatherProfileId Profile;
        std::array<int, 12> Seasons;
    };
    DryZone const zones[] = {
        { 4,    WeatherProfileId::ScarredBadland, { 0,0,5, 0,0,10, 0,0,5, 0,0,0 } },
        { 14,   WeatherProfileId::AridFlat,       { 0,0,5, 0,0,15, 0,0,10, 0,0,0 } },
        { 46,   WeatherProfileId::Volcanic,       { 0,0,0, 0,0,0, 0,0,0, 0,0,0 } },
        { 51,   WeatherProfileId::Volcanic,       { 0,0,5, 0,0,10, 0,0,5, 0,0,0 } },
        { 400,  WeatherProfileId::DesertSand,     { 0,0,5, 0,0,15, 0,0,10, 0,0,0 } },
        { 1637, WeatherProfileId::CapitalArid,    { 0,0,5, 0,0,15, 0,0,10, 0,0,0 } }
    };

    for (DryZone const& zone : zones)
    {
        WeatherOverhaulData data = MakeOverhaulData(uint8(zone.Profile));
        int dryEpisodes = 0;
        for (uint8 s = 0; s < 4; ++s)
        {
            WeatherSeasonChances season = Season(uint32(zone.Seasons[s * 3]), uint32(zone.Seasons[s * 3 + 1]), uint32(zone.Seasons[s * 3 + 2]));
            REQUIRE(season.rainChance == 0);
            Lcg rng(0xD15EA5E5ULL + zone.Zone * 131 + s);
            auto episodes = RollEpisodes(data, season, 12, rng, 20000);
            for (StartedEpisode const& e : episodes)
            {
                CHECK(e.Kind != WeatherEpisodeKind::Rain);
                CHECK(e.Kind != WeatherEpisodeKind::Thunderstorm);
                CHECK(e.Kind != WeatherEpisodeKind::Snow);
                CHECK(e.Kind != WeatherEpisodeKind::Thundersnow);
                if (e.Kind == WeatherEpisodeKind::DryThunder || e.Kind == WeatherEpisodeKind::Sandstorm || e.Kind == WeatherEpisodeKind::Ashfall)
                    ++dryEpisodes;
            }
        }
        CHECK(dryEpisodes > 0);
    }
}

TEST_CASE("Overhaul season resolver prefers overrides, falls back, and fails closed", "[WeatherOverhaul]")
{
    WeatherData base{};
    base.data[0] = Season(10, 20, 30);
    base.data[1] = Season(15, 25, 35);
    base.data[2] = Season(5, 0, 10);
    base.data[3] = Season(0, 40, 20);
    base.ScriptId = 42;

    std::array<int32, WEATHER_SEASONS * 3> overrides;
    overrides.fill(-1);

    {
        WeatherOverhaulData data = MakeOverhaulData(uint8(WeatherProfileId::Volcanic));
        REQUIRE(ResolveOverhaulSeasons(data, &base, overrides));
        CHECK(data.HasSeasonChances);
        for (uint8 season = 0; season < WEATHER_SEASONS; ++season)
        {
            CHECK(data.SeasonChances[season].rainChance == base.data[season].rainChance);
            CHECK(data.SeasonChances[season].snowChance == base.data[season].snowChance);
            CHECK(data.SeasonChances[season].stormChance == base.data[season].stormChance);
        }
    }
    {
        std::array<int32, WEATHER_SEASONS * 3> all = { 1,2,3, 4,5,6, 7,8,9, 10,11,12 };
        WeatherOverhaulData data = MakeOverhaulData(uint8(WeatherProfileId::DesertSand));
        REQUIRE(ResolveOverhaulSeasons(data, nullptr, all));
        CHECK(data.HasSeasonChances);
        CHECK(data.SeasonChances[0].rainChance == 1);
        CHECK(data.SeasonChances[0].snowChance == 2);
        CHECK(data.SeasonChances[0].stormChance == 3);
        CHECK(data.SeasonChances[3].rainChance == 10);
        CHECK(data.SeasonChances[3].snowChance == 11);
        CHECK(data.SeasonChances[3].stormChance == 12);
    }
    {
        std::array<int32, WEATHER_SEASONS * 3> partial = { 99, -1, -1, -1,7, -1, -1, -1,101, -1, -1, -1 };
        WeatherOverhaulData data = MakeOverhaulData(uint8(WeatherProfileId::Volcanic));
        REQUIRE(ResolveOverhaulSeasons(data, &base, partial));
        CHECK(data.HasSeasonChances);
        CHECK(data.SeasonChances[0].rainChance == 99);
        CHECK(data.SeasonChances[0].snowChance == 20);
        CHECK(data.SeasonChances[0].stormChance == 30);
        CHECK(data.SeasonChances[1].rainChance == 15);
        CHECK(data.SeasonChances[1].snowChance == 7);
        CHECK(data.SeasonChances[1].stormChance == 35);
        CHECK(data.SeasonChances[2].stormChance == 10);
    }
    {
        std::array<int32, WEATHER_SEASONS * 3> partial = { 99, -1, -1, -1,-1,-1, -1,-1,-1, -1,-1,-1 };
        WeatherOverhaulData data = MakeOverhaulData(uint8(WeatherProfileId::Volcanic));
        CHECK_FALSE(ResolveOverhaulSeasons(data, nullptr, partial));
        CHECK_FALSE(data.HasSeasonChances);
        CHECK(data.Enabled);
    }
}

TEST_CASE("Overhaul zone without legacy row generates weather from stored seasons", "[WeatherOverhaul]")
{
    std::array<int32, WEATHER_SEASONS * 3> const zone46 = { 0,0,0, 0,0,0, 0,0,0, 0,0,0 };
    WeatherOverhaulData data = MakeOverhaulData(uint8(WeatherProfileId::Volcanic));
    data.ThunderChance = 10;
    data.BlizzardChance = 0;
    data.DryThunderChance = 0;
    data.SandChance = 0;
    data.MaxSandPeak = 0;
    REQUIRE(ResolveOverhaulSeasons(data, nullptr, zone46));

    WeatherOverhaulMachine machine;
    machine.ClearCooldown = 0;
    AdvanceWeatherOverhaul(machine, data.SeasonChances[0], data, ConstantRng(30), 12);
    REQUIRE(machine.Active);
    CHECK(machine.Kind == WeatherEpisodeKind::Ashfall);
    StartedEpisode ash = Snapshot(machine);
    CHECK(HasRow(ash, 487));
}
