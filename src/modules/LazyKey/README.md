# LazyKey: a one-button rotation

One key plays the character: each press casts the next spell of the player's class and role on the target, chosen by the server from
what the player knows, what is ready, what is already on the target and the resources. Every class has a rotation (the warlock its
own, `LazyLockRules.h`). It is a convenience for players, not a bot: it acts only when the player presses the key, as the player.

Moved from the Playerbot V2 module (`.playerbot lazy`, Karrz1), so a server gets it without building a bot module.

## Build and switch on

- CMake: `-DBUILD_LAZY_KEY=1`.
- Config: `worldserver.conf.d/lazy_key.conf.dist`, copy it to `lazy_key.conf` and set `LazyKey.Enable = 1`. Off by default: built
  but not enabled, `.lazy` only answers that it is turned off. Set it back to 0 to turn the command off without a rebuild.
- Database: `sql/custom/auth/2026_12_03_00_auth_command_lazy.sql` gives every player the command (permission 1005).

## Use

- `.lazy` casts the next spell for the role of the player's spec; `.lazy dps`, `.lazy tank`, `.lazy heal` play that role whatever the
  spec. Healers heal the most hurt group member in reach and fight when nobody is hurt.
- The add-on in `Addon/LazyKey` (copy it to the client's `Interface/AddOns`) binds the three forms to keys (Options, Keybindings,
  AddOns, "Lazy Key"). A key runs the command as the player's own chat line from a secure button, so it works in combat.
- The Classic client has one specialization per class, so the spec is taken from the vanilla talent spells the player knows
  (Shield Slam: Protection, Shadowform: Shadow...); a player whose build has none of them gets the class's damage spec and can name the
  role with the word.

## Files

| File | What it does |
| --- | --- |
| `LazyKeyRules.h`, `LazyLockRules.h` | The decision, on plain numbers (no game objects): unit-tested in `tests/game/LazyKeyRules.cpp` and `tests/game/LazyLockRules.cpp`. |
| `LazyKeyPress.cpp`, `LazyLockPress.cpp` | Gather those numbers from the live player, cast the choice, take a refused spell out of the choice for a few seconds. |
| `LazyKeyGame.cpp` | The game actions, each on the road the client's own request takes (cast, swing, pet bar Attack, item use), and the facts the rules need (highest known rank, readiness, spec and role, power). |
| `LazyKeyScripts.cpp` | The `.lazy` command. |

Each press logs its choice at debug level under `module.lazykey` (`Logger.module.lazykey=2,Server` in `worldserver.conf` shows it).
