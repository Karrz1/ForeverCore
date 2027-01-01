# ForeverBots Remote: managing bots and alts from an add-on

ForeverBots Remote lets a player manage their own bots from an add-on (the ForeverBots Panel is the reference client):
inventory, bank and hand-overs, gear comparison and enchanting, professions and crafting orders, the camp, camp supply runs and
"Prepare for Adventure". Everything runs over the existing PBC add-on channel of `Session/AddonControl.cpp`: no new network
channel. Items only move through the game's own functions (swap, split, equip, trade, mail,
vendor buy, repair, bank), and every request is checked on the server.

Created by Tempritscher (OxideGer).

## Contents

1. Install and configure
2. The wire format (for add-on authors)
3. Message reference
4. Answer codes
5. Rules every request follows (security)
6. Writing your own add-on: a minimal client
7. Extending the server: where to plug in
8. Files
9. Tests and known limits
10. Group features: interfaces for ports

---

## 1. Install and configure

- Database: the migrations of section 10 run by themselves at the start. Re-run CMake once (new `.cpp` files are collected by glob),
  build `worldserver` (and `tests`), restart.
- Vendor, repair and gather indexes are built once on first use from what the server already loaded (spawns, vendor lists,
  world loot tables; read only).

| Key (`conf/playerbot.conf.dist`) | Default | Meaning |
|---|---|---|
| `Playerbot.Remote.Enable` | 1 | Master switch. 0 = every request answers `off`. |
| `Playerbot.Remote.Scope` | 3 | 1 companions only, 2 own alts logged in as bots only, 3 both. The player's main is never managed. |
| `Playerbot.Remote.Supply.Reserve` | 3 | Camp supply: reserve factor 1x to 3x (a request may send its own). |
| `Playerbot.Remote.Supply.MaxCopper` | 0 | Most copper one supply plan may spend (0 = no limit). |
| `Playerbot.Remote.Supply.MaxStacks` | 0 | Most stacks one supply plan may buy (0 = no limit). |
| `Playerbot.Remote.Supply.VendorYards` | 1000 | How far a vendor may be (same map only). Also used by Prepare and repair. |
| `Playerbot.Remote.Prep.MinDurability` | 50 | Prepare: repair when the worst worn piece is below this percentage. |
| `Playerbot.Remote.Prep.MinFreeSlots` | 4 | Prepare: free bag slots a bot should have before an adventure. |
| `Playerbot.Remote.Prep.BuyTools` | 0 | Prepare: the bots also get the tools of their professions, an enchanter its runed rod. |
| `Playerbot.Remote.Sales.Enable` | 0 | Raid Inventory: sell. `.Single.Enable` and `.All.Enable` (both 1) switch the two kinds. |
| `Playerbot.Remote.Delete.Enable` | 0 | Raid Inventory: delete items for good. |
| `Playerbot.Remote.GearShare.Enable` | 0 | Raid Inventory: Distribute Gear. `.Auto.Enable` (0) = also by itself when the group is calm. |
| `Playerbot.Remote.QuestShare.Enable` | 0 | Raid Inventory: Share Quest Items. `.Auto.Enable` (0) = also by itself. |
| `Playerbot.Remote.QuestLoot.Enable` | 0 | Bots also loot ordinary drops an open quest of theirs still needs. |
| `Playerbot.Remote.GetItems.Enable` | 0 | Raid Inventory: trade and mail picked items. |
| `Playerbot.Remote.GoLoot.Enable` | 0 | Go Loot. |
| `Playerbot.Remote.Wardrobe.Enable` | 0 | Transmog for companions. |
| `Playerbot.Remote.Wardrobe.AltBots.Enable` | 0 | Transmog for a player's own characters played as bots. |
| `Playerbot.Remote.Wardrobe.AltBots.OwnOutfitWhenPlayed` | 1 | 1 = the character wears its own outfit when the player plays it. |
| `Playerbot.Remote.FishHere.Enable` | 0 | Fish Here. |
| `Playerbot.Remote.FishHere.Outfit` | 0 | Fish Here teaches Fishing and buys a pole where one is missing. |
| `Playerbot.GuildOrders.Enable` | 0 | Guild orders, by whisper and in the panel. `.CraftParts`, `.AuctionMaxGold`, `.Fish`, `.GuildBank`, `.WhileOffline`, `.WhileOfflineAlts`, `.KnowSpawns` (all 0) widen them. |
| `Playerbot.Professions.AutoLearn` | 0 | Bots learn trainer recipes and ranks by themselves. |
| `Playerbot.Behavior.LongWalksOnPath` | 0 | Long ways: whole legs, no detour to a first leg behind the bot. |
| `Playerbot.Enchanter.Service` | 0 | Enchanting page. `.BuyReagents`, `.Collect` (0) widen it, `.MaxQuality` (4) limits Collect. |

## 2. The wire format (for add-on authors)

The same envelope as every other PBC message (ForeverBots, ForeverBots Panel, the Creator):

```
1|<seq hex>|<part>|<parts>|<MTYPE>|<field 1>|<field 2>|...
```

- **Prefix** `PBC`. Register it with `C_ChatInfo.RegisterAddonMessagePrefix("PBC")`.
- **Channel:** `RAID` or `PARTY` when in a group, otherwise `WHISPER` to yourself. The server reads the message off the
  sender's session; nobody else gets a request.
- **seq** is a hex number you pick per request; the answer carries the same seq, so you can match answers to requests.
- **Escaping inside a field:** `\` → `\\`, `|` → `\p`. Fields are joined by `|`.
- **Parts:** a client message carries about 255 bytes; split the payload into parts (`<part>|<parts>`, 1-based) of about 200
  bytes. Answers come the same way, as add-on messages, or, on clients that drop those, as hidden system lines starting with
  `PBC~`.
- **Pages:** long answers (inventory, professions, camp, supply, prepare) are paged by the server (about 11 KB a page):
  `<page>|<pages>` near the front of the answer; ask for the next page with the page number. Leave about half a second between
  page requests.
- **Tokens:** every action (`*_ACT`, `*_RUN`, `*_CANCEL`, `CRAFT_ORDER`) carries a token you make up (12 random characters is
  enough). The server does each token once per account (the last 64 are remembered); a repeated token answers `dup` and does
  nothing. Resending after a timeout is therefore safe.
- **Rate limits per account:** 6 reads and 8 actions a second (`busy` beyond that).
- **Bots** are named by their character guid (low part), as the roster and `INV_RESP` give it.

## 3. Message reference

The full record layout of every answer is in the header comment of the file named; this is the map.

| Area | Request → Answer | Header |
|---|---|---|
| Inventory, bank, key ring | `INV_REQ <bot>\|<areas>\|<page>` → `INV_RESP` (containers `C,...`, items `I,...`; `live` or `saved` read only) | `Session/AddonRemote.h` |
| Item actions | `INV_ACT <bot>\|<token>\|<op>\|<item guid>\|<container>\|<slot>\|<count>\|<args>` with op `move`, `split`, `equip`, `unequip`, `give`, `enchant` → `INV_ACT_RESP <bot>\|<token>\|<answer>\|<detail>` | `Session/AddonRemote.h` |
| Gear overview | `EQUIP_REQ <page>` → `EQUIP_RESP` (bots `B,...`, worn pieces `E,...`: ilvl, lowest durability) | `Session/AddonRemote.h` |
| Compare a piece | `EQUIP_CMP <bot>\|<holder>\|<item guid>` → `EQUIP_CMP_RESP` (verdict `upgrade`, `side`, `down`, `later`, `unusable`; scores) | `Session/AddonRemote.h`, `Api/RemoteEquipRules.h` |
| Professions and recipes | `PROF_REQ <bot or 0>\|<page>` → `PROF_RESP` (`B,...`, skills `P,...`, recipes `R,...` with reagents, tools, focus) | `Session/AddonRemote.h` |
| Who has a material | `MAT_FIND <item>\|<wanted>` → `MAT_RESP` (holders `H,...`, a hand-over plan `A,...`) | `Session/AddonRemote.h` |
| Craft plan (read only) | `CRAFT_PLAN <bot>\|<page>\|<item>:<count>\|...` → `CRAFT_PLAN_RESP` (`R`, `X`, `M`, `A` records) | `Session/AddonRemote.h`, `Api/RemoteProfessionRules.h` |
| Crafting order | `CRAFT_ORDER <bot>\|<token>\|<item>\|<count>` → `CRAFT_ORDER_RESP` (queues the existing `craft` order) | `Session/AddonRemote.h` |
| Camp | `CAMP_REQ <page>` → `CAMP_RESP` (your fire `F`, catalog `K`, each bot's status `S`) | `Session/RemoteCamp.h` |
| Place a camp feature | `CAMP_ACT <token>\|place\|<spell>\|<bot or 0>`, `CAMP_ACT <token>\|cancel\|<spell>\|<bot>` → `CAMP_ACT_RESP` | `Session/RemoteCamp.h` |
| Camp supply plan | `SUPPLY_PLAN <reserve>\|<max copper>\|<max stacks>\|<spell>[:<sets>]\|...` → `SUPPLY_RESP` (lines `L`, hand-overs `G`, tools `T`) | `Session/RemoteSupply.h` |
| Supply runs | `SUPPLY_RUN <token>\|<plan id>\|<gather 0/1>`, `SUPPLY_CANCEL <token>\|<bot or 0>` | `Session/RemoteSupply.h` |
| Prepare for Adventure | `PREP_REQ <page>` → `PREP_RESP` (camp status, per bot marks `B`, supplies `H`, repair `R`, tools `T`, jobs `J`) | `Session/RemotePrep.h` |
| Prepare runs | `PREP_RUN <token>\|<bot or 0>\|<supply 0/1>`, `PREP_CANCEL <token>\|<bot or 0>` | `Session/RemotePrep.h` |
| Raid Inventory | `GROUP_CAPS_REQ`, `GROUP_INV_REQ`, `GROUP_PLAN` → `GROUP_RUN` → `GROUP_STATUS`, `GROUP_CANCEL` | `Session/GroupOrders.h` |
| Go Loot | `GROUP_LOOT <token>\|<once, on, off or state>` → `GROUP_LOOT_RESP` | `Session/GroupOrders.h` |
| Transmog | `LOOK_CAPS_REQ`, `LOOK_FIND_REQ`, `LOOK_GET_REQ`, `LOOK_SET` | `Session/BotWardrobe.h` |
| Fish Here | `GROUP_FISH <token>\|<on, off or state>\|<how many>` → `GROUP_FISH_RESP` | `Session/GroupOrders.h` |
| Guild orders | `ORDER_CAPS_REQ`, `ORDER_LIST_REQ`, `ORDER_ITEMS_REQ`, `ORDER_NEW`, `ORDER_CANCEL`, `ORDER_LOG_REQ`, `ORDER_RECRUIT` | `Session/GuildOrderDesk.h` |
| Enchanting | `ENCH_CAPS_REQ`, `ENCH_LIST_REQ`, `ENCH_START`, `ENCH_STOP` | `Session/EnchantDesk.h` |
| Progress | `EVENT_PUSH info\|<bot>\|<camp, supply, prep, group, fish, order or enchant>\|<step>` (server → add-on, unasked) | each header above |

A typical trip: `CAMP_REQ` → `SUPPLY_PLAN` → `INV_ACT give` for the hand-overs → `SUPPLY_RUN` → `PREP_REQ` → `PREP_RUN` (with
`supply 1` the plan's buys ride along) → at the camp spot `CAMP_ACT place` per feature → `PREP_REQ` shows `equipped`.

## 4. Answer codes

The first field of every action answer, and the state of a refused request (`Api/RemoteInventoryRules.h`):

| Code | Meaning |
|---|---|
| `ok` | done (for runs: started) |
| `dup` | this token was done before; nothing done again |
| `busy` | rate limit; try again in a moment |
| `off` | `Playerbot.Remote.Enable` is 0, or `Scope` excludes this kind of bot |
| `auth` | not one of your bots |
| `offline` | the bot is not logged in as a bot (stored data is read only) |
| `bad` | malformed request (field count, number range, unknown op) |
| `changed` | the item is no longer where or what you saw: refresh and retry |
| `state` | the bot is in combat, dead, on a flight, trading or casting |
| `banker` | a bank place needs a banker in reach of the bot |
| `refused` | the game refused it (no room, wrong slot, cannot use ...) |
| `bound` | soulbound or quest item: cannot be traded |
| `far` | trade partner out of trade range |
| `target` | trade partner not valid |

Camp, supply and prepare add their own status words (`ready`, `missing`, `full`, `tools`, `nofire`, `path`, `time` ...); the
headers list them.

## 5. Rules every request follows (security)

| Check | Where |
|---|---|
| Does the bot belong to the player? | `ResolveBot` (`Session/AddonRemoteAccess.h`): an OwnerRegistry companion or a character of the same account, filtered by `Scope`; the player's own main never counts |
| Is the bot active? | logged in as a bot (headless); otherwise only stored data is read (`saved`) |
| Is the request well formed? | known message types and ops only; field count and ranges checked (`bad`) |
| Is the item still there? | guid + container + slot + entry + count must match the server's state, else `changed` |
| May the bot act now? | state lock: combat, dead, flight, trade, casting (`state`); then the game's own checks |
| Done twice? | token ledger per account; plan id and age; one run or job per bot |
| Trades between bots | bots still decline every bot-to-bot trade, except one pair the server arms for a short window for an `INV_ACT give` it started (`Bot/BotAI.cpp`) |
| Database | items move only through game functions (trade, mail, buy, bank, repair); own tables hold only what section 10 names |
| Threads | add-on messages are handled on the world thread (`PROCESS_THREADUNSAFE`) |

## 6. Writing your own add-on: a minimal client

```lua
-- One request, one answer. A real client also splits long payloads into parts and joins answer parts (see the panel's
-- ForeverBotsPanel_Net.lua, GPL-2.0, which you may copy).
local PREFIX = "PBC"
C_ChatInfo.RegisterAddonMessagePrefix(PREFIX)

local function Esc(s) return (tostring(s):gsub("\\", "\\\\"):gsub("|", "\\p")) end
local seq, waiting = 0, {}

local function Request(mtype, fields, cb)
    seq = seq + 1
    local id = string.format("%x", seq)
    for i = 1, #fields do fields[i] = Esc(fields[i]) end
    waiting[id] = cb
    local channel = IsInRaid() and "RAID" or IsInGroup() and "PARTY" or "WHISPER"
    C_ChatInfo.SendAddonMessage(PREFIX, table.concat({ "1", id, "1", "1", mtype, unpack(fields) }, "|"), channel,
                                channel == "WHISPER" and UnitName("player") or nil)
end

local f = CreateFrame("Frame")
f:RegisterEvent("CHAT_MSG_ADDON")
f:SetScript("OnEvent", function(_, _, prefix, text)
    if prefix ~= PREFIX then return end
    local _, id, part, parts, mtype, rest = text:match("^(%d+)|(%x+)|(%d+)|(%d+)|([%u_]+)|?(.*)$")
    local cb = id and waiting[id]
    if not cb or part ~= parts then return end      -- this sketch handles one-part answers only
    waiting[id] = nil
    local out = {}
    for field in (rest .. "|"):gmatch("(.-)|") do out[#out + 1] = (field:gsub("\\p", "|"):gsub("\\\\", "\\")) end
    cb(mtype, out)
end)

-- your bots' gear: EQUIP_RESP state|page|pages|records...
Request("EQUIP_REQ", { "1" }, function(mtype, f)
    print(mtype, f[1], "page", f[2], "of", f[3])
end)
```

Tips for add-on authors:
- Read first, act second: show what `*_REQ` returned and send its guids, containers and slots back unchanged in `INV_ACT`; the
  server refuses (`changed`) when anything moved in between, so a stale view never moves the wrong item.
- Make a new token per click, keep it for resends.
- Pages: ask page 1, read `<pages>`, then ask the rest about 0.6 s apart.
- Take only the answer types you asked for (`*_RESP`); other add-ons on the same prefix see the same answers.
- Listen to `EVENT_PUSH` for progress of runs and camp jobs instead of polling.
- Every text you show belongs in your own locale tables; the server sends codes and numbers, not sentences.

## 7. Extending the server: where to plug in

- **A new message type:** add it to `AddonRemote::Handles` and its `Dispatch` (`Session/AddonRemote.cpp`); `AddonControl.cpp`
  already forwards every type `Handles` names (and lets accounts without companions through, the handler checks ownership).
- **Ownership and paging:** call `ResolveBot(sess, guid)` first and stop on `access.answer`; use the page sender of
  `AddonRemoteAccess.h` for long answers.
- **Replies:** the `Wire` struct carries AddonControl's `send`, `escape` and `push` (EVENT_PUSH).
- **Rules without a world:** put decisions in a header under `Api/` (pure functions, like `RemoteSupplyRules.h`) and cover them
  in `tests/game/ClassicRemote*.cpp`; the session files only gather game state and call them.
- **Long jobs:** follow `RemoteSupply` / `RemoteCamp`: one job per bot, a tick from `PlayerbotV2.cpp`, a time limit, clean up on
  cancel, logout and death, report through `EVENT_PUSH`.
- **Shared tables:** the camp placement table lives in `src/server/game/Spells/ClassicCampPlacements.h` and is used by both the
  placement script (`classic_go_scripts.cpp`) and the camp manager, so the limit is counted the same way.

## 8. Files

New (under `src/modules/PlayerbotV2` unless noted):

| File | Content |
|---|---|
| `Api/RemoteInventoryRules.h` | wire places, ops, answer codes, token ledger, rate gate, bot-to-bot hand-over permit |
| `Api/RemoteTransfer.cpp` | safe hand-overs (trade, mail) |
| `Session/AddonRemote.h/.cpp` | `INV_*`, `EQUIP_*`, `PROF_REQ`, `MAT_FIND`, `CRAFT_*`; forwards camp, supply, prep |
| `Session/AddonRemoteAccess.h` | `ResolveBot`, your online bots, state lock, page sender |
| `Api/RemoteEquipRules.h` | upgrade / sidegrade / downgrade / later / unusable |
| `Api/RemoteProfessionRules.h` | material need, merging, spread over holders |
| `Api/RemoteCampRules.h`, `Session/RemoteCamp.h/.cpp` | camp status per bot and feature, place limit, Place Here jobs |
| `src/server/game/Spells/ClassicCampPlacements.h` | camp placement table, moved out of `classic_go_scripts.cpp` (unchanged) |
| `Api/RemoteSupplyRules.h`, `Session/RemoteSupply.h/.cpp` | supply planner, vendor / repair / gather index, vendor runs, path cache (2 min) |
| `Api/RemotePrepRules.h`, `Session/RemotePrep.h/.cpp` | Prepare for Adventure checks, buy amounts, central camp status |
| `tests/game/ClassicRemote{Inventory,Equip,Profession,Camp,Supply,Prep,Scenarios}.cpp` | unit tests |

Changed:

| File | Change |
|---|---|
| `Api/BotTradeShop.h/.cpp` | `BeginEnchant`: one start of an enchant for the panel and the `enchant` whisper |
| `Bot/BotCommandParser.cpp` | `OrderEnchant` uses `BeginEnchant` (same behaviour) |
| `Bot/BotAI.cpp` | bot-to-bot trade only for a pair and window the server armed |
| `Fleet/PlayerCraftOrders.h/.cpp` | `KnownOptions`, `CastsNow`, `MaxItems`, `PendingFor` made public |
| `PlayerbotV2.cpp` | tick for camp jobs and vendor runs |
| `Session/AddonControl.cpp` | forwards the remote message types |
| `Util/ConfigReader.h/.cpp`, `conf/playerbot.conf.dist` | the keys of section 1 |
| `src/server/scripts/Custom/Classic/world/classic_go_scripts.cpp` | uses `ClassicCampPlacements.h` (table moved, behaviour unchanged) |

Existing panel features (Repair, Buy Food, Buy Pots, Buy Bandages, talents, spec, every whisper command) are unchanged.

## 9. Tests and known limits

- `tests.exe "[remoteinv],[remoteequip],[remoteprof],[remotecamp],[remotesupply],[remoteprep],[remotescenario]"`; the 18
  scenarios of `[remotescenario]` cover full / partial / spread / missing materials, near and far vendors, short stock, too
  little gold, no bag room, gathering, multi-reagent recipes, shared materials, reserve changes, cancel, disconnect, the same item
  on several bots, a full camp and missing prerequisites.
- Known limits: vendors only on the same map; tools are only bought with `Playerbot.Remote.Prep.BuyTools`; supplies are bought by item, not by category; an
  alt without an OwnerRegistry entry takes an enchant by trade only inside your group.

## 10. Group features: interfaces for ports

This section is for people who want one of these features in another module or core. Every place where a feature hooks into the bots
carries a comment `PORT(<feature>)`, so `git grep "PORT(raid-inventory)"` lists all of them. Each feature has the same three parts:

- **Rules** (`Api/*Rules.h`, `Bot/*Rules.h`): plain C++ without engine types, with unit tests. Copy them as they are.
- **Server side** (`Session/*`, `Fleet/*`): works on `Player`, `Group`, `Item`. This is the part to adapt.
- **Panel page** (`Addon/ForeverBotsPanel/*.lua`): speaks only the messages of section 3. It needs no change when the server answers them.

What a module must offer so that the server side fits:

| Used here | What it does |
|---|---|
| `AddonRemote::Wire` | `send(session, seq, type, fields)`, `escape(text)`, `push(session, severity, bot, kind, step)` |
| `Services::Registry()` | is this character played by a bot now |
| `Services::SessionMgr().IsHeadless(guid)` | has this character no real client |
| `Services::Owners()` | which account a companion belongs to |
| `IntentQueue` / `BotIntentEmitter` | give a bot an order: move, sell, trade, mail, loot, cast, use an object |
| `Services::Config()` | the switches |

### 10.1 Raid Inventory (`PORT(raid-inventory)`)

| Part | File |
|---|---|
| Rules | `Api/RemoteGetRules.h` (`ParseWants`, `Givable`, `PickStacks`, `KeptFromDelete`), `Api/RemoteProfessionRules.h` (`Allocate`: who gives how much) |
| Server | `Session/GroupOrders.h/.cpp`: `Handles`, `Dispatch`, `Tick`, `OnSessionLogout`, `Busy` |
| Panel | `ForeverBotsPanel_AllBots.lua`, Sell in `ForeverBotsPanel_Inventory.lua`, `R.Group*` in `ForeverBotsPanel_Remote.lua` |
| Tests | `tests/game/ClassicRemoteGet.cpp`, the hand-over case in `ClassicBotTrade.cpp` |

A new group order is one function: add its name to `ActionOn` and to the list in `HandleCaps`, write a `PlanXyz` that fills
`plan.lines`, and call it in `HandlePlan`. Preview, confirm, progress, stop and the time limits come with it.

Example, 20 Linen Cloth from all bots to the asking player (`>` add-on, `<` server, seq and part numbers left out):

```
> GROUP_PLAN|rq1|GET_ITEMS|1|2589:20|trade
< GROUP_PLAN_RESP|rq1|ok|GET_ITEMS|7|60000|4|1|1|L,0,<bot>,<item guid>,2589,20,...,1,trade,
> GROUP_RUN|<token>|7
< GROUP_RUN_RESP|<token>|ok|7|1
< EVENT_PUSH|info|<bot>|group|7:1:done:20:
< EVENT_PUSH|info|0|group|7:end
```

### 10.2 Go Loot (`PORT(go-loot)`)

| Part | File |
|---|---|
| Rules | `Bot/GoLootRules.h`: `Assign(runners, bodies)` gives every bot a corpse of its own, `Over` ends a run |
| Server | `Fleet/GoLoot.h/.cpp`: `Start`, `Stop`, `Get`, `Tick` for the group; `Target`, `Done` for the bot |
| Bot | `Bot/States/Rules/LootDrainRules.cpp` (`GoLootStep`): walk to `Target`, loot once, call `Done` |
| Game | `API::go_loot` (`Api/PlayerbotAPI.cpp`): the corpse is opened as by a player with auto loot |
| Panel | `R.GoLoot` in `ForeverBotsPanel_Remote.lua`, two buttons in `ForeverBotsPanel.lua` |
| Tests | `tests/game/ClassicGoLoot.cpp` |

Without the panel, `GoLoot::Start(player, stay_on)` from a chat command does the same. A port has to look at two things: `Target` and
`Done` are called from the bot's map thread, and the round-robin turn (`Loot::roundRobinPlayer`) belongs to this core.

### 10.3 Transmog (`PORT(transmog)`)

| Part | File |
|---|---|
| Rules | `Bot/WardrobeRules.h`: `FitsSlot`, `ClassMayWear`, `ParseLooks` |
| Server | `Session/BotWardrobe.h/.cpp`: `Handles`, `Dispatch`, `OnSessionLogout`, `OnBotLogin`, `OnPlayerLogin` |
| Bot | nothing: the bot does not know about its look |
| Database | `playerbot_v2_bot_look` (`sql/playerbot_v2/0085_bot_look.sql`): bot, slot, item |
| Panel | `ForeverBotsPanel_Wardrobe.lua`, a button in `ForeverBotsPanel_Creator.lua` |
| Tests | `tests/game/ClassicWardrobe.cpp` |

The part that belongs to this client is how a look is shown: here it is the character's transmog outfit. A core without outfits sets the
visible item of the slot instead (the player field other clients read) after every equipment change and at login; messages, rules, table
and panel stay the same.

Example, a mage's helmet and staff look:

```
> LOOK_FIND_REQ|8|0|1|arcanist
< LOOK_FIND_RESP|ok|8|0|1|1|1|16795,4,60,1,Arcanist Crown
> LOOK_SET|<bot>|<token>|0:16795;15:18842
< LOOK_SET_RESP|<bot>|<token>|ok|0:16795;15:18842
```

### 10.4 Fish Here (`PORT(fish-here)`)

| Part | File |
|---|---|
| Rules | `Bot/FishRules.h`: `CatchChance`, `FarEnough` (places along the bank), `Over` and `Stops` (why it ends); `Bot/SwapGuard.h` |
| Server | `Fleet/FishJobs.h/.cpp`: `Start`, `Stop`, `State`, `OnOver`, `Tick` for the group; `Set`, `Get`, `Has`, `Clear` for one bot |
| Bot | `idle:fish_job` in `Bot/States/Rules/AmbientRules.cpp`; the fishing state in `Bot/BotSnapshotBuilder.cpp` |
| Water | `FishJobs::Shores`: dry places with water to cast into, found with `FishingWaterAngleFrom` (`Api/PlayerbotAPI.cpp`) |
| Panel | `R.Fish`, `R.AskFish` in `ForeverBotsPanel_Remote.lua`, two buttons in `ForeverBotsPanel.lua` |
| Tests | `tests/game/ClassicFishRules.cpp` |

A bot fishes as long as it has a job. Any other code can use that: `FishJobs::Set(bot, { map, x, y, z })` sends it to a place at the water,
`Clear` ends it, and the rule puts the weapon back into its hand.

### 10.5 Guild orders (`PORT(guild-orders)`)

| Part | File |
|---|---|
| Rules | `Bot/GuildOrder.h` (order text, refusals, farm spots, next step, mailbox), `Bot/CraftPlan.h` (`Make`: the steps to an item), `Bot/ProfessionTraining.h`, `Bot/LongWalk.h` |
| Server | `Fleet/GuildOrders.h/.cpp` (the orders), `Fleet/OrderCatalog.h/.cpp` (item lists), `Fleet/GuildBankStock.h/.cpp`, `Session/GuildOrderDesk.h/.cpp` (messages) |
| Bot | `idle:guild_order_farm` in `Bot/States/Rules/GatheringRules.cpp` |
| Game | `API::mail_send_item` reports what went out (`OnMailSent`); `playerbot_v2_server` in `PlayerbotV2Scripts.cpp` for `/ginvite` |
| Database | `playerbot_v2_guild_order`, `playerbot_v2_guild_order_log` (`sql/playerbot_v2/0086_guild_orders.sql`) |
| Panel | `ForeverBotsPanel_Orders.lua`, `ForeverBotsPanel_Professions.lua` (its tab "Recipes") |
| Tests | `tests/game/ClassicGuildOrder.cpp`, `ClassicCraftPlan.cpp` |

The bot's side asks only a few questions, all of them safe on any thread. A port needs one rule that acts on the answers:

| Call | Answer |
|---|---|
| `Goal(bot, map, x, y, z)` | where to go now |
| `StandWithin(bot)` | > 0: stand this close and wait (vendor, forge, mailbox); 0: look around there |
| `IsOrderNode(bot, entry)`, `IsOrderMob(bot, entry)` | gather or hunt this one |
| `Holds(bot, item)` | do not sell, post or drop it |
| `HasOrder(bot)`, `IsAway(bot)` | leave its own quests; do not log it out for having left the group |

`CraftPlan::Make(world, item, count)` gets the world as callbacks (what is in the bags, which recipes are known, who sells what) and
returns ordered steps. For 2 Copper Bars and nothing in the bags that is: gather 2 Copper Ore, then smelt 2 Copper Bars.

The parts are optional one by one: without `GuildBankStock` there is no guild bank, without `FishJobs` no fish, without `OrderCatalog` the
panel's list is empty and the item is linked or named.

```
> ORDER_NEW|<token>|<bot>|2770|20||0
< ORDER_NEW_RESP|<token>|ok
< EVENT_PUSH|info|<bot>|order|taken:2770:0:20
< EVENT_PUSH|info|<bot>|order|mailed:2770:20:20
```

### 10.6 Enchanting (`PORT(enchanting)`)

| Part | File |
|---|---|
| Rules | `Bot/DisenchantRules.h`: `ToDisenchant` (which piece goes), `Room` (bag slots left for the dust) |
| Server | `Session/EnchantDesk.h/.cpp`: `Handles`, `Dispatch`, `Tick`, `OnSessionLogout`; `TakeApart`, `Spare`, `CanDisenchant` |
| Trade | `TradeShop::BeginService`, `TakeServiceResult` (`Api/BotTradeShop.h/.cpp`): the bot's enchant in the trade window |
| Collect | `DISENCHANT_ALL` and `HandOver` in `Session/GroupOrders.cpp` (needs the Raid Inventory) |
| Panel | `ForeverBotsPanel_Enchant.lua` |
| Tests | `tests/game/ClassicDisenchantRules.cpp` |

The item never leaves the player: it lies in the slot that is not traded, and the game itself casts the enchant when both accept. A core
with the same slot (all Classic clients have it) needs only `TradeData::SetSpell` and the accept call. Enchanting alone works without
the Raid Inventory: leave out `Collect` and replace `HandOver` by a mail.

```
> ENCH_START|<token>|<bot>|7418
< ENCH_START_RESP|<token>|ok|
< EVENT_PUSH|info|<bot>|enchant|coming
< EVENT_PUSH|info|<bot>|enchant|open
< EVENT_PUSH|info|<bot>|enchant|done
```
