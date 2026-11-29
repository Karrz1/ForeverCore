#include "SelfBotController.h"

#include "Bot/BotAI.h"
#include "Bot/BotArchetype.h"
#include "Bot/BotPersonality.h"
#include "Bot/BotRegistry.h"
#include "Bot/BotRng.h"
#include "Fleet/BotAccountMgr.h"
#include "Fleet/BotIdentityRegistry.h"
#include "Fleet/OwnerRegistry.h"
#include "Services.h"
#include "Session/HumanLogin.h"
#include "Threading/SnapshotPublisher.h"
#include "Threading/TickScheduler.h"
#include "Util/ConfigReader.h"
#include "Api/ClassicSpec.h"
#include "Bot/ClassTables.h"
#include "Log.h"
#include "MotionMaster.h"
#include "Player.h"
#include "WorldSession.h"

#include <mutex>
#include <unordered_map>

namespace Playerbot::SelfControl {

namespace {

// The key policy of each running self bot (who turned it on decides it). World thread only, but kept under a lock so a status read
// from anywhere stays safe. An entry outlives a logout harmlessly: the next Activate overwrites it, Deactivate erases it.
std::mutex g_keys_mtx;
std::unordered_map<BotId, KeyPolicy> g_keys;

KeyPolicy PolicyOf(BotId id)
{
    std::lock_guard lk(g_keys_mtx);
    auto it = g_keys.find(id);
    return it == g_keys.end() ? KeyPolicy::KeepKeys : it->second;
}

void SetPolicy(BotId id, KeyPolicy p)
{
    std::lock_guard lk(g_keys_mtx);
    g_keys[id] = p;
}

void ErasePolicy(BotId id)
{
    std::lock_guard lk(g_keys_mtx);
    g_keys.erase(id);
}

BotId IdOf(Player const* me) { return BotId(me->GetGUID().GetCounter()); }

// Hands the player's role choice to the running bot logic, as BotCommandParser's `setrole` does for a bot (BotAI::effective_role and
// the Classic spec override the rotation is picked by), without its PersistDeclaredRole: nothing is written for a player's own
// character. Auto clears both.
void ApplyRole(Player* me, SelfRole role)
{
    Role r = Role::Unknown;
    uint32 spec = 0;
    uint8 const cls = me->GetClass();
    switch (role)
    {
        case SelfRole::Tank:   r = Role::Tank;   spec = TankSpecForClass(cls);   break;
        case SelfRole::Healer: r = Role::Healer; spec = HealerSpecForClass(cls); break;
        case SelfRole::Dps:
        {
            r = Role::Dps;
            uint32 const inferred = Classic::InferClassicSpec(me);
            spec = (IsTankSpec(cls, uint16(inferred)) || IsHealerSpec(cls, uint16(inferred))) ? DpsSpecForClass(cls) : inferred;
            break;
        }
        default: break;
    }
    if (BotAI* ai = Services::Registry().ai(IdOf(me)))
        ai->set_role_override(r);
    Classic::SetSpecOverride(me, spec);
}

} // namespace

OnResult Activate(Player* me, KeyPolicy policy)
{
    if (!me || !me->GetSession() || !Services::Initialized())
        return OnResult::NotReady;
    BotId const id = IdOf(me);
    if (Services::Registry().has(id))
        return OnResult::AlreadyAttached;   // never a second attachment

    // CRITICAL: a TRANSIENT mark. A real human character is handed to the bot logic for this session only; a saved mark made
    // BotPopulationManager::LoginExisting grab the character at the next boot (2026-05-20: six alts locked out) and brought the
    // bot logic back at every login (Session/HumanLogin.h).
    if (!Services::Lifecycle().is_bot(id))
        Services::Lifecycle().mark_as_bot_transient(id);
    Services::Owners().SetOwner(id, me->GetSession()->GetAccountId(), /*player_guid=*/0u);

    BotPersonality const personality = Services::Config().random_personality()
        ? RandomPersonality(SeedForBot(id)) : DefaultPersonality();
    Services::Registry().register_bot(id, personality, BotRng{SeedForBot(id)});
    Services::Scheduler().register_bot(id, ActivityTier::Idle);

    Mask const features = Prefs::Instance().Get(id);
    if (BotAI* ai = Services::Registry().ai(id))
    {
        // A coherent archetype from a deterministic roll, no database write (the character is a human's own, marked transient).
        if (Services::Config().archetype_enabled())
            ai->set_archetype(RollArchetype(SeedForBot(id)));
        ai->set_self_features(features);
    }
    if (Prefs::Instance().GetRole(id) != SelfRole::Auto)
        ApplyRole(me, Prefs::Instance().GetRole(id));

    // With LockWhileMoving the client stops sending its movement every frame, which would overwrite each server MotionMaster
    // command (the bot's chase and point moves visibly fought the client). ControlUpdate is network state only: a crash cannot
    // lock the character, the next login gives the client control (Player::SendInitialPacketsAfterAddToMap).
    SetPolicy(id, policy);
    if (!ClientKeepsKeys(policy, features))
        me->SetClientControl(me, false);

    TC_LOG_INFO("playerbot.v2.self", "self bot on: {} ({}) {}", me->GetName(), id, Describe(features));
    return OnResult::Attached;
}

OffResult Deactivate(Player* me)
{
    if (!me || !me->GetSession() || !Services::Initialized())
        return OffResult::NotReady;
    BotId const id = IdOf(me);
    bool const was_attached = Services::Registry().has(id);
    bool const marked       = Services::Lifecycle().is_bot(id);
    if (!was_attached && !marked)
        return OffResult::NotAttached;

    if (was_attached)
    {
        Services::Scheduler().unregister_bot(id);
        Services::Snapshots().remove(id);
        Services::Registry().unregister_bot(id);   // its intent queue goes with it: nothing queued runs afterwards
    }
    // As at logout: the player's own character loses the mark for good (a summoned alt kept it, and the bot logic came back at the
    // next login); a bot pool character someone plays by hand keeps its database row.
    V2::HumanLoginAction const action = V2::HumanClientAction(marked, false,
        marked && Services::Accounts().is_pool_account(me->GetSession()->GetAccountId()));
    if (action == V2::HumanLoginAction::Release)
        Services::Lifecycle().unmark_as_bot(id);
    else if (action == V2::HumanLoginAction::SkipThisLogin)
        Services::Lifecycle().unmark_as_bot_transient(id);
    Services::Owners().ClearOwner(id);
    // A pinned role's spec override would outlive the bot logic (Classic::EffectiveSpecId reads it for the player too): cleared.
    if (Prefs::Instance().GetRole(id) != SelfRole::Auto)
        Classic::SetSpecOverride(me, 0);

    // The bot logic's last move (a path to a quest giver, a follow, a chase) is a server spline the client cannot steer out of: it
    // kept the character for up to a minute after `off` (Discord 11-20). Stop it, then the keys go back to the client.
    me->GetMotionMaster()->Clear();
    me->StopMoving();
    me->SetClientControl(me, true);
    ErasePolicy(id);

    TC_LOG_INFO("playerbot.v2.self", "self bot off: {} ({})", me->GetName(), id);
    return OffResult::Detached;
}

void SetFeatures(Player* me, Mask mask)
{
    if (!me || !Services::Initialized())
        return;
    BotId const id = IdOf(me);
    mask = Sanitize(mask);
    Mask const before = Prefs::Instance().Get(id);
    Prefs::Instance().Set(id, mask);
    if (!Services::Registry().has(id))
        return;   // kept for the next `on`
    if (BotAI* ai = Services::Registry().ai(id))
        ai->set_self_features(mask);
    // Movement handed to the player or back. A bot move still running when Move goes off is stopped, or it would carry the
    // character on to its end; only on that change, so a player who already walks himself is never stopped by a later `set`.
    if ((before & Move) && !(mask & Move))
    {
        me->GetMotionMaster()->Clear();
        me->StopMoving();
    }
    KeyPolicy const policy = PolicyOf(id);
    if (ClientKeepsKeys(policy, before) != ClientKeepsKeys(policy, mask))
        me->SetClientControl(me, ClientKeepsKeys(policy, mask));
    TC_LOG_DEBUG("playerbot.v2.self", "self bot features: {} ({}) {}", me->GetName(), id, Describe(mask));
}

RoleResult SetRole(Player* me, SelfRole role)
{
    if (!me || !Services::Initialized())
        return RoleResult::NotReady;
    if (!ClassCanRole(me->GetClass(), role))
        return RoleResult::NotForClass;
    BotId const id = IdOf(me);
    Prefs::Instance().SetRole(id, role);
    if (Services::Registry().has(id))
        ApplyRole(me, role);
    TC_LOG_DEBUG("playerbot.v2.self", "self bot role: {} ({}) {}", me->GetName(), id, RoleName(role));
    return RoleResult::Set;
}

void SetMode(Player* me, SelfMode mode)
{
    if (!me)
        return;
    Prefs::Instance().SetMode(IdOf(me), mode);
}

SelfStatus Query(Player const* me)
{
    SelfStatus st;
    if (!me || !Services::Initialized())
        return st;
    BotId const id = IdOf(me);
    st.marked   = Services::Lifecycle().is_bot(id);
    st.attached = Services::Registry().has(id);
    st.features = Prefs::Instance().Get(id);
    st.role     = Prefs::Instance().GetRole(id);
    st.mode     = Prefs::Instance().GetMode(id);
    st.keys     = PolicyOf(id);
    st.client_keys = !st.attached || ClientKeepsKeys(st.keys, st.features);
    return st;
}

} // namespace Playerbot::SelfControl
