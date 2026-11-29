// SelfBotController - turns a player's own character into a self bot and back, for both ways in: `.playerbot self` (Commands/
// cs_playerbot_v2.cpp HandleSelf) and the add-on's SELF message (Session/AddonControl.cpp HandleSelfToggle). Both did the same
// steps in their own copy before; now they share this one, so on, off and the hand-back of control cannot drift apart.
//
// World thread only (command and add-on handlers): it touches the Player and the services' registries. The bot logic itself never
// calls in here; it reads the features from BotAI (SelfControl.h).
//
// Hand-back of control (`Deactivate`): the bot is unregistered (its intent queue goes with its registry entry, so nothing it queued
// runs afterwards), its last server move is stopped, the movement keys go back to the client, and the session mark is released as
// at logout (HumanLogin.h). A melee swing or a cast already running is left to the player: it is his character from then on.

#pragma once

#include "Bot/SelfControl.h"
#include <string>

class Player;

namespace Playerbot::SelfControl {

// Who holds the movement keys while the self bot runs.
//   KeepKeys        - the client keeps them; pressing a key interrupts the bot's current move (the `.playerbot self on` way).
//   LockWhileMoving - the server takes them while the bot may move, so client packets do not fight its splines (the add-on's
//                     self toggle); with Move off the client keeps them.
enum class KeyPolicy : uint8_t { KeepKeys = 0, LockWhileMoving = 1 };

// Does the client keep the movement keys? Pure; tested.
constexpr bool ClientKeepsKeys(KeyPolicy policy, Mask features)
{
    return policy == KeyPolicy::KeepKeys || !(features & Move);
}

struct SelfStatus
{
    bool      marked      = false;   // in the bot table (session mark or a pool character)
    bool      attached    = false;   // the bot logic is registered and drives the character
    Mask      features    = kAll;    // the player's choice (Prefs), also while off
    KeyPolicy keys        = KeyPolicy::KeepKeys;
    bool      client_keys = true;    // the client holds the movement keys right now
};

enum class OnResult : uint8_t { Attached, AlreadyAttached, NotReady };
enum class OffResult : uint8_t { Detached, NotAttached, NotReady };

OnResult  Activate(Player* me, KeyPolicy policy);
OffResult Deactivate(Player* me);
// Stores the player's choice, hands it to the running bot logic at once, and moves the keys where the policy says.
void      SetFeatures(Player* me, Mask mask);
SelfStatus Query(Player const* me);

// One line, key=value, the same for the chat reply and the add-on: "attached=1 marked=1 keys=client features=63 combat=on ...".
// Pure; tested.
inline std::string StatusLine(SelfStatus const& st)
{
    std::string out = "attached=";
    out += st.attached ? '1' : '0';
    out += " marked=";
    out += st.marked ? '1' : '0';
    out += " keys=";
    out += st.client_keys ? "client" : "server";
    out += " features=" + std::to_string(unsigned(st.features)) + ' ' + Describe(st.features);
    return out;
}

} // namespace Playerbot::SelfControl
