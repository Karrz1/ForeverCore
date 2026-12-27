// StrangerBoard - the real players a world bot may do a small kindness for (Playerbot.World.Kindness.*): a passing priest's
// Fortitude, a mage's Intellect or a druid's Mark on a player without it, a heal from a passing priest, druid, paladin or shaman for
// a hurt player, a hand for a player losing a fight to a mob, a resurrection for a player lying dead next to the bot. Each kindness is rare: one per player per kind per cooldown, whoever does it.
//
// Pure part: the table, the picks and the cooldown board. The world thread publishes the table once a second
// (WorldBotSpawner::PublishStrangers); the idle rules (Bot/States/Rules/AmbientRules.cpp, idle:kind_*) read it from any thread.
// Tested in tests/game/ClassicStrangerBoard.cpp.
#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace Playerbot::V2::Strangers
{

enum BuffBit : std::uint8_t { kFortitude = 1, kIntellect = 2, kMark = 4, kMight = 8, kWisdom = 16, kKings = 32 };   // paladin blessings, one bit each

struct Stranger
{
    std::uint64_t guid = 0;
    std::uint64_t group = 0;           // his group's guid counter, 0 = none
    std::uint32_t map = 0;
    float x = 0.f, y = 0.f, z = 0.f;
    bool alliance = true;
    std::uint8_t level = 1;
    bool alive = true;
    bool ghost = false;                // released: running back, nothing to resurrect
    std::uint8_t hp_pct = 100;
    std::uint32_t hp = 0, max_hp = 0; // for sizing a heal to what he is missing
    bool has_mana = false;
    std::uint8_t buffs = 0;            // BuffBit he has (from anyone)
    std::uint32_t might_spell = 0;     // the paladin blessing aura he carries, any rank (0 = none): rank compared by the giver
    std::uint32_t wisdom_spell = 0;
    std::uint32_t kings_spell = 0;
    std::uint64_t attacker = 0;        // guid counter of a creature fighting him, 0 = none (the bot finds it among its own enemies)
    std::uint8_t attacker_level = 0;
    std::uint8_t attacker_hp_pct = 0;
    bool pvp_flagged = false;          // flagged for PvP (or free-for-all): a heal would flag an unflagged healer
    bool pvp_fight = false;            // fighting a player or a player's pet, or in a duel: no stranger steps into that
    bool taming = false;               // a hunter channelling Tame Beast: the beast hitting him is to be his pet, no stranger kills it
};

enum class Kind : std::uint8_t { Buff, Help, Rez, Heal };   // two bits of the cooldown key

// A stranger this bot may help: same map and faction, not in the bot's group, within `range` yards.
inline bool Reachable(Stranger const& p, std::uint32_t map, bool alliance, std::uint64_t bot_group, float bx, float by, float range)
{
    return p.map == map && p.alliance == alliance && !(bot_group && p.group == bot_group)
        && std::hypot(p.x - bx, p.y - by) <= range;
}

// One kindness of a kind per player per cooldown, whoever does it (heal, help, resurrection).
// Kindness buffs use one cooldown per (player, BuffBit): a priest's Fortitude must not block a mage's Intellect or a paladin's
// blessing on the same player, and a paladin's Might, Wisdom and Kings each have their own slot. A buff cast reserves a short
// pending slot first; PublishStrangers promotes it to the full cooldown when it sees the aura on the target (ConfirmBuff), and a
// refused or missed cast lapses after kBuffPendingMs instead of locking the target out for the full cooldown.
class Cooldowns
{
public:
    static constexpr std::uint32_t kBuffPendingMs = 3000u;

    bool Take(std::uint64_t player, Kind k, std::uint32_t now_ms, std::uint32_t cooldown_ms)
    {
        std::lock_guard<std::mutex> g(mtx_);
        std::uint64_t const key = (player << 2) | std::uint64_t(k);
        auto it = last_.find(key);
        if (it != last_.end() && now_ms - it->second < cooldown_ms)
            return false;
        if (last_.size() > 4096)
            last_.clear();
        last_[key] = now_ms ? now_ms : 1u;
        return true;
    }

    // True while (player, bit) is inside a pending or confirmed buff cooldown. A lower-rank paladin blessing does not block a
    // strictly higher-rank candidate (rank_pos: 1-based position in SpellFamily::Ranks, 0 = rank not compared).
    bool BuffBlocked(std::uint64_t player, std::uint8_t bit, std::uint32_t now_ms, std::int32_t rank_pos = 0) const
    {
        std::lock_guard<std::mutex> g(mtx_);
        auto it = buffs_.find(BuffKey(player, bit));
        if (it == buffs_.end())
            return false;
        BuffCool const& b = it->second;
        if (now_ms - b.reserved_ms >= b.until_ms - b.reserved_ms)
            return false;
        if (b.rank_pos > 0 && rank_pos > 0 && rank_pos > b.rank_pos)
            return false;
        return true;
    }

    // Reserve (player, bit) for a cast now: pending for kBuffPendingMs. Fails when another bot already holds an active slot,
    // except that a strictly higher-rank paladin blessing may replace a lower-rank one.
    bool TakeBuff(std::uint64_t player, std::uint8_t bit, std::uint32_t now_ms, std::uint32_t spell = 0, std::int32_t rank_pos = 0)
    {
        std::lock_guard<std::mutex> g(mtx_);
        std::uint64_t const key = BuffKey(player, bit);
        auto it = buffs_.find(key);
        if (it != buffs_.end())
        {
            BuffCool const& b = it->second;
            bool const active = now_ms - b.reserved_ms < b.until_ms - b.reserved_ms;
            bool const higher_rank = b.rank_pos > 0 && rank_pos > 0 && rank_pos > b.rank_pos;
            if (active && !higher_rank)
                return false;
        }
        if (buffs_.size() > 16384)
            buffs_.clear();
        std::uint32_t const t = now_ms ? now_ms : 1u;
        buffs_[key] = BuffCool{ t, t + kBuffPendingMs, spell, rank_pos, false };
        return true;
    }

    // PublishStrangers saw this buff bit on the target: promote a pending world-bot reservation to the full cooldown, measured
    // from the reservation. No reservation means the buff came from the target's own party or a human, so no kindness cooldown
    // is created and after it fades the world bots may buff the target at once.
    void ConfirmBuff(std::uint64_t player, std::uint8_t bit, std::uint32_t full_cd_ms, std::int32_t rank_pos = 0)
    {
        std::lock_guard<std::mutex> g(mtx_);
        auto it = buffs_.find(BuffKey(player, bit));
        if (it == buffs_.end() || it->second.confirmed)
            return;
        BuffCool& b = it->second;
        if (rank_pos > b.rank_pos)
            b.rank_pos = rank_pos;
        b.confirmed = true;
        b.until_ms = b.reserved_ms + full_cd_ms;
    }

    // The emitter refused the cast before it was queued: drop a pending slot and leave a confirmed one alone. A non-zero spell
    // only releases the slot when it still holds that spell, so a failed lower-rank cast cannot erase a higher-rank reservation
    // another bot made in its place.
    void ReleaseBuff(std::uint64_t player, std::uint8_t bit, std::uint32_t spell = 0)
    {
        std::lock_guard<std::mutex> g(mtx_);
        auto it = buffs_.find(BuffKey(player, bit));
        if (it != buffs_.end() && !it->second.confirmed && (!spell || it->second.spell == spell))
            buffs_.erase(it);
    }

    void PruneBuffs(std::uint32_t now_ms)
    {
        std::lock_guard<std::mutex> g(mtx_);
        for (auto it = buffs_.begin(); it != buffs_.end();)
            if (now_ms - it->second.reserved_ms >= it->second.until_ms - it->second.reserved_ms)
                it = buffs_.erase(it);
            else
                ++it;
    }

private:
    struct BuffCool
    {
        std::uint32_t reserved_ms = 0;
        std::uint32_t until_ms = 0;
        std::uint32_t spell = 0;
        std::int32_t rank_pos = 0;
        bool confirmed = false;
    };
    static std::uint64_t BuffKey(std::uint64_t player, std::uint8_t bit) { return (player << 8) | bit; }

    mutable std::mutex mtx_;
    std::unordered_map<std::uint64_t, std::uint32_t> last_;
    std::unordered_map<std::uint64_t, BuffCool> buffs_;
};

// Who to buff: alive, out of a fight, missing the bot's buff `bit` (Intellect only for a mana user), not on that buff's cooldown,
// nearest first. The cooldown arguments are optional so the pure pick also works without the board.
inline Stranger const* PickBuffTarget(std::vector<Stranger> const& list, std::uint32_t map, bool alliance, std::uint64_t bot_group,
                                      float bx, float by, float range, std::uint8_t bit, Cooldowns const* cooldowns = nullptr,
                                      std::uint32_t now_ms = 0, std::int32_t rank_pos = 0)
{
    Stranger const* best = nullptr;
    float best_d = range + 1.f;
    for (Stranger const& p : list)
    {
        if (!p.alive || p.ghost || p.attacker || (p.buffs & bit)) continue;
        if (bit == kIntellect && !p.has_mana) continue;
        if (cooldowns && cooldowns->BuffBlocked(p.guid, bit, now_ms, rank_pos)) continue;
        if (!Reachable(p, map, alliance, bot_group, bx, by, range)) continue;
        float const d = std::hypot(p.x - bx, p.y - by);
        if (d < best_d) { best_d = d; best = &p; }
    }
    return best;
}

// Who to help: alive, at or under `hp_pct` and fighting a creature the bot can take on (no more than `level_over` above it).
inline Stranger const* PickHelpTarget(std::vector<Stranger> const& list, std::uint32_t map, bool alliance, std::uint64_t bot_group,
                                      float bx, float by, float range, std::uint8_t hp_pct, std::uint8_t bot_level, std::uint8_t level_over)
{
    Stranger const* best = nullptr;
    for (Stranger const& p : list)
    {
        if (!p.alive || !p.attacker || p.hp_pct > hp_pct || p.taming) continue;
        if (p.attacker_level > bot_level + level_over) continue;
        if (!Reachable(p, map, alliance, bot_group, bx, by, range)) continue;
        if (!best || p.hp_pct < best->hp_pct) best = &p;
    }
    return best;
}

// Who to heal: alive, at or under `hp_pct` health, not in a fight with a player or a duel, and not flagged for PvP unless the bot
// already is (healing a flagged player flags the healer). A fight with a mob is fine: that is when a heal helps most. Lowest first.
inline Stranger const* PickHealTarget(std::vector<Stranger> const& list, std::uint32_t map, bool alliance, std::uint64_t bot_group,
                                      float bx, float by, float range, std::uint8_t hp_pct, bool bot_pvp)
{
    Stranger const* best = nullptr;
    for (Stranger const& p : list)
    {
        if (!p.alive || p.ghost || p.hp_pct > hp_pct || p.pvp_fight || (p.pvp_flagged && !bot_pvp)) continue;
        if (!Reachable(p, map, alliance, bot_group, bx, by, range)) continue;
        if (!best || p.hp_pct < best->hp_pct) best = &p;
    }
    return best;
}

// Who to resurrect: dead and not released.
inline Stranger const* PickRezTarget(std::vector<Stranger> const& list, std::uint32_t map, bool alliance, std::uint64_t bot_group,
                                     float bx, float by, float range)
{
    for (Stranger const& p : list)
        if (!p.alive && !p.ghost && Reachable(p, map, alliance, bot_group, bx, by, range))
            return &p;
    return nullptr;
}

class Board
{
public:
    static Board& Get()
    {
        static Board b;
        return b;
    }
    void Publish(std::vector<Stranger> list)
    {
        auto next = std::make_shared<std::vector<Stranger> const>(std::move(list));
        std::lock_guard<std::mutex> g(mtx_);
        cur_ = std::move(next);
    }
    std::shared_ptr<std::vector<Stranger> const> Current() const
    {
        std::lock_guard<std::mutex> g(mtx_);
        return cur_;
    }
    Cooldowns cooldowns;
    std::atomic<std::uint32_t> buffs{0}, helps{0}, rezzes{0}, heals{0};
    std::atomic<std::uint32_t> cooldown_skips{0};   // a buff found a player another bot buffed within BuffCooldownSec
    std::atomic<std::uint32_t> cast_fails{0};       // the buff cast was refused (range, sight, facing, GCD)

private:
    mutable std::mutex mtx_;
    std::shared_ptr<std::vector<Stranger> const> cur_ = std::make_shared<std::vector<Stranger> const>();
};

} // namespace Playerbot::V2::Strangers
