// TrainerRules - Refactor #3 pass 10. Migrates idle:trainer (auto-bulk-
// train at any UNIT_NPC_FLAG_TRAINER within 5y when bot has >= 1g) and
// idle:dual_spec_switch (owner-pinned-role -> off-spec activation) out
// of the State_Idle linear cascade. Both fire at the same priority band
// just below the guild family — utility services for a bot that's
// already parked at a service NPC or has owner-pinned role mismatch.

#include "Bot/IdleRule.h"
#include "Group/GroupSnapshot.h"
#include "Bot/BotAI.h"
#include "Bot/BotSnapshotView.h"
#include "Bot/BotIntentEmitter.h"
#include "Bot/BotIntent.h"
#include "Bot/ClassTables.h"
#include "GameTime.h"
#include "UnitDefines.h"

#include <cmath>
#include <vector>

namespace Playerbot {

namespace {

// ---------- idle:trainer ----------
constexpr int32 kAutoTrainMinGold = 10000;   // 1 gold in copper
constexpr float kTrainerApproachYd = 15.0f;  // walk the last yards to a nearby trainer (class, profession or pet)
constexpr uint32 kTrainerMilestoneFloorMs = 60000u;

// The trainer is usable when its per-guid lockout is not armed, or when a learning milestone (level, skill, pet) landed since
// the last pass and the one-minute floor has passed. Per-NPC lockout stops capital-quarter ping-pong between adjacent trainers.
static bool TrainerCandidateUsable(BotSnapshotView const& s, BotAI& ai, NearbyUnit const& trainer, uint32 now_ms)
{
    if (!ai.action_recently_tried(BotAI::ActionKind::TrainerLearn, trainer.guid.GetCounter(), now_ms))
        return true;
    if (s.learning_state_stamp() == ai.trainer_state_stamp())
        return false;
    return now_ms - ai.trainer_state_ms() >= kTrainerMilestoneFloorMs;
}

bool TrainerGate(BotSnapshotView const& s, BotAI& ai, GroupSnapshotView const&, uint32)
{
    if (s.gold() < kAutoTrainMinGold) return false;
    if (!s.is_alive() || s.in_combat() || s.is_casting() || s.raw().movement.is_mounted) return false;
    if (s.is_in_instance() || s.in_battleground()) return false;
    const uint32 now_ms = GameTime::GetGameTimeMS();
    for (NearbyUnit const* trainer : s.npcs_with_flag_within(UNIT_NPC_FLAG_TRAINER, kTrainerApproachYd))
        if (trainer && TrainerCandidateUsable(s, ai, *trainer, now_ms))
            return true;
    return false;
}

bool TrainerFire(BotSnapshotView const& s, BotAI& ai, GroupSnapshotView const&, BotIntentEmitter& emit, uint32)
{
    float bx, by, bz; s.position(bx, by, bz);
    const uint32 now_ms = GameTime::GetGameTimeMS();
    for (NearbyUnit const* trainer : s.npcs_with_flag_within(UNIT_NPC_FLAG_TRAINER, kTrainerApproachYd))
    {
        if (!trainer || !TrainerCandidateUsable(s, ai, *trainer, now_ms))
            continue;
        const float d2 = BotSnapshotView::npc_dist_sq(bx, by, bz, *trainer);
        const float interact = BotSnapshotView::npc_interact_dist(*trainer);
        if (d2 <= interact * interact)
        {
            emit.trainer_buy_all(trainer->guid);
            ai.note_action_retry(BotAI::ActionKind::TrainerLearn, trainer->guid.GetCounter(), now_ms);
            ai.set_trainer_state_stamp(s.learning_state_stamp());
            ai.set_trainer_state_ms(now_ms);
            ai.walk_stall_reset();
            ai.set_last_rule_fired("idle:trainer");
            return true;
        }
        // Within approach range but not yet in server interact range: walk to the trainer. Three no-progress windows lock this
        // trainer out (2 min) so an unreachable one cannot hold the rule forever.
        const uint8 strikes = ai.walk_stall_note(bx, by, now_ms);
        if (strikes >= 3)
        {
            ai.note_action_retry(BotAI::ActionKind::TrainerLearn, trainer->guid.GetCounter(), now_ms);
            ai.set_trainer_state_stamp(s.learning_state_stamp());
            ai.set_trainer_state_ms(now_ms);
            ai.walk_stall_reset();
            continue;
        }
        emit.move_to(trainer->x, trainer->y, trainer->z, true);
        ai.set_last_rule_fired("idle:trainer_approach");
        return true;
    }
    return false;
}

// ---------- idle:dual_spec_switch ----------
bool DualSpecGate(BotSnapshotView const& s, BotAI& ai, GroupSnapshotView const&,uint32)
{
    if (!s.is_alive() || s.in_combat() || s.is_casting()) return false;
    if (s.raw().movement.is_mounted) return false;
    const Role pinned = ai.effective_role(s);
    if (pinned == Role::Unknown || pinned == Role::Dps) return false;
    if (pinned == s.my_role()) return false;
    const uint8 cls = s.cls();
    const uint32 target_spec =
        (pinned == Role::Tank)   ? TankSpecForClass(cls) :
        (pinned == Role::Healer) ? HealerSpecForClass(cls) :
                                    0u;
    if (target_spec == 0) return false;
    if (uint32(s.spec()) == target_spec) return false;
    const uint32 ds_now_ms = GameTime::GetGameTimeMS();
    const uint64 ds_key = uint64(s.bot_id());
    return !ai.action_recently_tried(BotAI::ActionKind::DualSpec, ds_key, ds_now_ms);
}

bool DualSpecFire(BotSnapshotView const& s, BotAI& ai, GroupSnapshotView const&,BotIntentEmitter& emit, uint32)
{
    const Role pinned = ai.effective_role(s);
    const uint8 cls = s.cls();
    const uint32 target_spec =
        (pinned == Role::Tank)   ? TankSpecForClass(cls) :
        (pinned == Role::Healer) ? HealerSpecForClass(cls) :
                                    0u;
    if (target_spec == 0) return false;
    emit.emit(ActivateSpecIntent{target_spec});
    const uint32 ds_now_ms = GameTime::GetGameTimeMS();
    ai.note_action_retry(BotAI::ActionKind::DualSpec,
                         uint64(s.bot_id()), ds_now_ms);
    ai.set_last_rule_fired("idle:dual_spec_switch");
    return true;
}

} // anonymous namespace

void RegisterTrainerRules(IdleRuleRegistry& r)
{
    {
        IdleRule rule;
        rule.name     = "idle:trainer";
        rule.priority = 230;
        rule.gate     = &TrainerGate;
        rule.fire     = &TrainerFire;
        rule.min_interval_ms = 3000;
        r.register_rule(std::move(rule));
    }
    {
        IdleRule rule;
        rule.name     = "idle:dual_spec_switch";
        rule.priority = 228;
        rule.gate     = &DualSpecGate;
        rule.fire     = &DualSpecFire;
        r.register_rule(std::move(rule));
    }
}

} // namespace Playerbot
