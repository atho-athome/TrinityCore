# FCADM: addon protocol of "ForeverCore Admin"

The GM addon "ForeverCore Admin" talks to the worldserver over addon messages with the prefix `FCADM`, sent as an
addon whisper to the player themselves. The worldserver intercepts them in `WorldSession::HandleChatAddonMessage`.
The channel exists only on the Forever ruleset (`Game.Ruleset = forever`); the GM addon is a Classic client addon and
the retail ruleset is out of scope. On the retail ruleset `FCADM` is an ordinary addon message, handled as before.
Test vectors for both sides: [`addon-protocol-vectors.txt`](addon-protocol-vectors.txt).

Protocol version: **1** (frame marker `v1`).

## Channel

- Prefix `FCADM`, chat type `WHISPER`, target: the sending player. The addon registers the prefix with
  `C_ChatInfo.RegisterAddonMessagePrefix` and sends with `C_ChatInfo.SendAddonMessage(prefix, frame, "WHISPER", <own name>)`.
- On the Forever ruleset the worldserver **never delivers an `FCADM` message to anyone**, whatever the chat type (whisper to someone else,
  party, raid, guild, officer, channel, instance) and whatever `Admin.Addon.Enable` says. Every `FCADM` message is
  consumed by the server; only the server itself answers.
- A frame is processed only when all of these hold; otherwise it is dropped without an answer:
  1. `Admin.Addon.Enable = 1` in `worldserver.conf` (default `0`);
  2. chat type `WHISPER` and the target is the sender: the target GUID is the sender's, or the target name is the
     sender's name, alone or as `Name-<realm>` with the normalized name of this realm;
  3. the session has the RBAC permission `ADMIN_ADDON_USE` (1101) on this realm;
  4. the session is within the rate limit (below).
- Answers go back the same way: an addon whisper with prefix `FCADM` from the player to the player, sent by the server.
  The addon accepts `FCADM` messages only when the sender is the player themselves.
- `IsLogged` is ignored; addon frames never go to the chat log.

## Frame

A frame is one addon message, at most **255 bytes** (UTF-8):

```
v1|<id>|<seq>/<total>|<op>|<data>
```

| Part      | Rule                                                                                                   |
|-----------|--------------------------------------------------------------------------------------------------------|
| `v1`      | protocol version 1, literally                                                                          |
| `<id>`    | message id, decimal `0`..`65535`, no leading zeros. The addon numbers its requests `1`..`65535` and wraps to `1`; an answer carries the id of its request; `0` is reserved for messages the server sends on its own |
| `<seq>`   | part number, decimal `1`..`<total>`, no leading zeros                                                  |
| `<total>` | number of parts, decimal `1`..`32`, no leading zeros                                                   |
| `<op>`    | operation, 1 to 16 characters `A`-`Z`, `0`-`9`, `_`, starting with a letter                           |
| `<data>`  | this part's slice of the payload, possibly empty; never contains `|` or a byte below `0x20` or `0x7F`  |

Anything else is the error `bad_frame`.

## Payload

The payload is the concatenation of `<data>` of parts `1`..`<total>`. It is a list of fields:

```
key=value;key=value;...
```

- An empty payload means no fields.
- `key`: 1 to 32 characters `a`-`z`, `0`-`9`, `_`. Each key at most once. Order is kept.
- `value`: any bytes, escaped: `%`, `;`, `=`, `|` and every byte below `0x20` or `0x7F` become `%XX` with two
  **uppercase** hex digits. Every other byte, UTF-8 included, stays as it is. The encoding is canonical: a receiver
  rejects lowercase hex, a truncated escape, a raw `=` in a value, an empty field (`;;`, trailing `;`), a missing `=`,
  an invalid key and a duplicate key with `bad_payload`.
- Lists inside a value are comma separated (`perms=1100,1101`), defined per operation.

## Splitting into parts

The sender splits deterministically, so both sides produce exactly the frames of the test vectors:

1. Find the smallest `n >= 1` for which the split below yields at most `n` parts.
2. For that `n`, every part gets the same budget `255 - len("v1|<id>|<n>/<n>|<op>|")` bytes of payload.
3. Fill parts greedily from the start of the payload: take as many bytes as the budget allows, but never end a part
   inside a `%XX` escape and never inside a UTF-8 sequence; move the end back to the start of that escape or sequence.
4. An empty payload is one part with empty `<data>`.
5. More than 32 parts: the message is too large and is not sent.

The receiver collects the parts of a message by `<id>`, in any order. All parts of one message must agree on
`<total>` and `<op>`, and each `<seq>` may arrive only once; otherwise `bad_frame`. A message is complete when all
`<total>` parts are there. An incomplete message is discarded after 10 seconds.

## Rate limit and repeats (worldserver)

- Per session at most **20 frames per second** on average with bursts of up to **40** (token bucket, 40 tokens,
  20 per second). Frames over the limit are dropped. The first dropped frame of a burst is answered with
  `ERR code=rate_limited` (id of that frame); the next ones get no answer until the bucket has tokens again.
- `ITEMSEARCH`, `NPCSEARCH`, `NEARBY`, `QUESTSEARCH`, `SPELLSEARCH` and `INSPECTNEAR` search on the game thread, so
  they share their own, stricter limit on top of that: at most **2 searches per second** on average with bursts of up
  to **8** per session (token bucket, 8 tokens, 2 per second, one bucket for all of them). A search over it is answered with `ERR code=rate_limited` (id of that request) every time and searches
  nothing; a request refused with `permission_denied` or `invalid` takes no search token. A `SPAWN` clicked on the
  world map of another map than the sender's loads that map's terrain on the game thread, so it takes a token from
  the same bucket and is answered with `ERR code=rate_limited` (not audited, nothing spawned) when the bucket is
  empty; every other `SPAWN` takes none.
  `INSPECT` reads the object, its auras and quests (or the quest or spell) on the game thread and makes the Admin
  service look up its matrix and findings, so it takes a token from the same bucket too and is answered with `ERR code=rate_limited` (nothing
  read, no event) when the bucket is empty.
  `TICKETS`, `TICKETTAKE`, `TICKETGOTO` and `TICKETCLOSE` make the admin-server read or write the ticket database and
  wait up to 10 seconds for its answer, so each takes a token from the same bucket too and is answered with
  `ERR code=rate_limited` (no event, nothing waits) when the bucket is empty.
- The worldserver keeps the answers to the last 16 complete requests of a session. An exact repeat of one of them
  (same id, op and payload) within **30 seconds** of the original request is not run again; the stored answer is sent
  once more. Addon retries therefore reuse the id, op and payload of the request. Any other request is run, even when
  its id is among the stored ones (a different op or payload, or later than 30 seconds).
- Answers to `ITEMSEARCH`, `NPCSEARCH`, `NEARBY`, `QUESTSEARCH`, `SPELLSEARCH`, `INSPECT` and `INSPECTNEAR` are not
  stored and do not count towards the 16, so searching or inspecting cannot push the answer to a `GIVEITEM` or another
  action out before its retry; a repeated search is searched again and a repeated `INSPECT` reads the object, quest or
  spell again.
  An `ERR code=rate_limited` answer is not stored either, so the retry of a `SPAWN` refused that way is run once the
  bucket has tokens again.
- An exact repeat (same id, op and payload) of a request whose answer is still pending (`CHARINFO` and the target
  actions below wait for the database or the Admin service) is dropped without an answer; the original request is
  answered once it finishes.
- A request with id `0` is answered with `ERR code=bad_frame` (id `0`): that id is reserved for messages the server
  sends on its own. The addon starts its ids at a random value per load, so a `/reload` does not reuse recent ids.
- Per session at most 4 incomplete messages at a time; a further new id discards the oldest.

## Errors

Answered only to sessions that pass the checks of the channel section, with the id of the frame or request:
`ERR` with field `code`.

| `code`         | Meaning                                                                         |
|----------------|---------------------------------------------------------------------------------|
| `bad_frame`    | the frame or the set of parts breaks the frame rules (id `0` if unreadable)    |
| `bad_payload`  | the payload of a complete message breaks the payload rules                      |
| `unknown_op`   | the operation does not exist (in this protocol version)                         |
| `rate_limited` | frame dropped by the rate limit                                                 |
| `too_large`    | the answer would need more than 32 parts                                        |
| `permission_denied` | the session lacks the permission named in the extra field `perm` (e.g. `perm=1108`) |
| `invalid`      | a field is missing, unknown, given in addition or out of range, or a name is empty |
| `not_found`    | no character has that name                                                      |
| `not_online`   | the character exists but is not in the world (`APPEAR`, `SUMMON`, `KICK`, `TPGOTO`, `TPSUMMON`) |
| `failed`       | the operation could not run now (e.g. in flight, combat, instance or battleground rules, oneself as target) |
| `higher_security` | the target character's account has a higher security level on this realm than the sender's account (Admin-API 1.26) |
| `already_banned` | `BAN`: the account, character or IP is already banned                         |
| `ip_not_known` | `BAN target=ip`: the account has no last IP to ban                              |
| `item_not_found` | `GIVEITEM`: no item has that entry                                            |
| `creature_not_found` | `SPAWN`: no creature has that entry                                       |
| `spawn_not_found` | `MOVESPAWN`, `DELSPAWN`: no spawn has that spawn id or guid                  |
| `no_ground`    | `SPAWN`: the map has no ground at that point                                    |
| `grid_not_loaded` | `SPAWN`: a temporary spawn into a grid that is not loaded                    |
| `map_not_persistent` | `SPAWN`: a persistent spawn on a map that cannot hold one                 |
| `no_target`    | `INSPECT`: no creature selected, or no gameobject within 30 yards               |
| `quest_not_found` | `INSPECT kind=quest`: no quest has that id                                   |
| `spell_not_found` | `INSPECT kind=spell`: no spell has that id                                   |
| `ticket_not_found` | `TICKETTAKE`, `TICKETGOTO`, `TICKETCLOSE`: no ticket of this realm has that id |
| `ticket_closed` | `TICKETTAKE`, `TICKETCLOSE`: the ticket is already closed                       |
| `no_position`  | `TICKETGOTO`: the ticket carries no position                                    |
| `unavailable`  | the worldserver cannot run or audit the action now (no audit stream, Admin service stopped or failing) |

## Operations

### `HELLO` (addon -> worldserver)

Sent by the addon after login and after `/reload`, and again when it gets no `CAPS` within 5 seconds (same id,
up to 3 tries).

| Field   | Value                                                       |
|---------|-------------------------------------------------------------|
| `addon` | addon version, e.g. `0.1.0`                                 |
| `proto` | highest protocol version the addon speaks, here `1`         |

### `CAPS` (worldserver -> addon, answer to `HELLO`)

| Field   | Value                                                                                                     |
|---------|-----------------------------------------------------------------------------------------------------------|
| `api`   | Admin-API version of the worldserver, `<major>.<minor>` (as `AdminApi::CurrentApiVersion`), e.g. `1.24`   |
| `proto` | protocol version the worldserver speaks, here `1`                                                         |
| `perms` | the Admin permissions (1100-1199) the session holds on this realm, ascending, comma separated, possibly empty |
| `panel` | base URL of the web panel (`Admin.Addon.PanelUrl`), only when it is set and valid (Admin-API 1.23)       |
| `realm` | id of this worldserver's realm in `auth.realmlist` (`RealmID`), always, also without `panel` (Admin-API 1.26) |

The addon shows only the functions whose permissions are in `perms`. The worldserver checks every request anyway.
`perms` is never stored in SavedVariables. A `HELLO` with `proto` lower than 1 or missing fields is answered with
`ERR code=bad_payload`.

`panel` comes from `Admin.Addon.PanelUrl` in `worldserver.conf` (default empty, reloaded with the config like
`Admin.Addon.Enable`). A value that starts with `http://` or `https://`, has at most 128 bytes and contains no control
byte, space or `|` is sent with trailing `/` removed; an empty value leaves the field out, an invalid one too and is
logged as an error once per load. `realm` follows in every `CAPS`, after `panel` when that is sent. The addon builds a
panel link as `<panel><path>` (`/inhalt/creatures|gameobjects|quests|spells/<realm>/<entry>`), with `realm` from
`CAPS`, the realm id the panel uses; without `panel` it offers the path alone, with the same `realm`.

### Toolbar operations (addon -> worldserver)

Each needs `ADMIN_ADDON_USE` (1101, checked for every frame) and `ADMIN_CHAR_MODIFY` (1108); without 1108 the answer is
`ERR code=permission_denied;perm=1108` and nothing runs. A request must carry exactly the fields listed, otherwise
`ERR code=invalid`. They act on the sending character and go through the rate limit and the stored answers like
every request. Every operation that ran is logged (`server.admin`) with account, character, operation and fields.

| `op`      | Fields                     | Effect                                                         | `OK` fields |
|-----------|----------------------------|----------------------------------------------------------------|-------------|
| `GM`      | `on` = `1` or `0`          | `.gm on` / `.gm off`                                           | `on`        |
| `INVIS`   | `on` = `1` or `0`          | `on=1`: `.gm visible off`; `on=0`: `.gm visible on`            | `on`        |
| `FLY`     | `on` = `1` or `0`          | `.gm fly on` / `.gm fly off`                                   | `on`        |
| `SPEED`   | `rate`: digits, optionally `.` and digits (`1`, `2.5`; not `.5` or `1.`), `0.1` to `50` | `.modify speed all <rate>` on oneself | `rate` as sent |
| `APPEAR`  | `name`                     | teleports oneself to that character, who must be in the world  | `name`      |
| `SUMMON`  | `name`                     | teleports that character, who must be in the world, to oneself | `name`      |
| `UNSTUCK` | `name`, or no field for oneself | sends the character to its home bind, online or offline, like the Admin-API `Unstuck` | `name` |

`name` in an `OK` is the character's name as stored. `APPEAR` and `SUMMON` with an offline character get
`ERR code=not_online`; an unknown name gets `ERR code=not_found`. `APPEAR`, `SUMMON` and `UNSTUCK` on a character whose
account has a higher security level on this realm than the sender's get `ERR code=higher_security` (Admin-API 1.26, before
`failed`), for `UNSTUCK` also when that character is offline.

### Target panel operations (addon -> worldserver)

Each needs `ADMIN_ADDON_USE` (1101) and the permission of the table; without it the answer is
`ERR code=permission_denied;perm=<permission>` and nothing runs. A request must carry exactly the fields listed,
otherwise `ERR code=invalid`. `name` is a character name (any case, normalized like the game does); a deleted or
unknown character gets `ERR code=not_found`.

| `op`       | Permission | Fields                                      | Effect                                                   | `OK` fields |
|------------|------------|---------------------------------------------|----------------------------------------------------------|-------------|
| `CHARINFO` | 1106       | `name`                                      | reads the character card, see below                      | see below   |
| `KICK`     | 1111       | `name`, `reason`                            | Admin-API `Kick`; the character must be in the world     | `name`      |
| `MUTE`     | 1111       | `name`, `minutes`, `reason`                 | Admin-API `Mute` of the account, `minutes` `1`..`525600` | `name`, `minutes`, `online` (`1` when the mute started now, `0` when it starts at the next login) |
| `BAN`      | 1111       | `name`, `target` (`account`, `character` or `ip`), `minutes`, `reason` | Admin-API `Ban`, `minutes` `1`..`71582788` and ending by unix second `4294967295` (2106-02-07), else `invalid`; never permanent | `name`, `target`, `until` (unix seconds), `kicked` (sessions kicked), `ip` (banned IP, only with 1107) |
| `TPGOTO`   | 1108       | `name`, `reason`                            | teleports oneself to that character (Admin-API `TeleportToPlayer`) | `name` |
| `TPSUMMON` | 1108       | `name`, `reason`                            | teleports that character to oneself (Admin-API `Summon`) | `name`      |

- `reason`: 1 to 255 bytes of UTF-8 after trimming spaces, no control bytes. It is mandatory for every action.
- `minutes`: digits only, no sign, no leading `+`.
- There is no permanent ban through the addon: `minutes=0` is `invalid`.
- An action on oneself (`TPGOTO`, `TPSUMMON`) gets `ERR code=failed`. Errors of the Admin service map to
  `not_online`, `already_banned`, `ip_not_known`, `permission_denied` (with `perm`), `not_found`, `invalid`,
  `higher_security`, `failed` and `unavailable`. `KICK`, `MUTE`, `BAN`, `TPGOTO` and `TPSUMMON` on a character whose
  account has a higher security level on this realm than the sender's get `ERR code=higher_security` and nothing runs
  (Admin-API 1.26, like `HasLowerSecurity` in the chat commands).
- Every action that reaches the permission check is audited: the Admin-API event `addon_action` (14) with account,
  character, operation, target, parameters as JSON, reason and result (`success` or the error code), and a
  `server.admin` log line on success. Requests answered with `invalid` are audited too, with the given `name`
  (and its guid when it resolves), the trimmed `reason` as sent and parameters `{}`. `TPGOTO` and `TPSUMMON`
  parameters carry `online` and `zoneId` of the moved character like the panel. When no audit stream is
  connected (no subscriber to the Admin-API events), the actions are not run and get `ERR code=unavailable`, which
  is only logged; the addon can try again later.
- `CHARINFO` publishes the event `addon_character_viewed` (15) and needs no audit stream.

### `OK` to `CHARINFO`

The answer is usually longer than one frame and is split into parts like any message. Fields in this order; text
fields that are empty are left out:

| Field         | Value                                                                                      |
|---------------|--------------------------------------------------------------------------------------------|
| `name`        | character name as stored                                                                   |
| `guid`        | character guid (low part, decimal)                                                         |
| `level`, `race`, `class` | numbers as in the game                                                          |
| `online`      | `1` when the character is in the world, otherwise `0`                                      |
| `acc`         | game account id                                                                            |
| `accname`     | game account name                                                                          |
| `btag`        | BattleTag of the Battle.net account                                                        |
| `played`, `lplayed` | played time in seconds, in total and on this level                                   |
| `gold`        | money in copper                                                                            |
| `guild`       | guild name                                                                                 |
| `zone`        | zone id, only when online                                                                  |
| `mute`        | `0` when not muted; the unix second the mute ends; or, with `mutepending=1`, the minutes of a mute that starts at the next login |
| `mutepending` | `1`, only for a mute that starts at the next login                                         |
| `mutereason`, `muteby` | reason and author of the current mute, only when muted                            |
| `bans`        | number of bans of the character and its account                                            |
| `ban1`..`ban5` | newest bans first: `kind,start,end,active,by,reason` with `kind` `a` (account) or `c` (character), unix seconds, `active` `1`/`0`, reason cut to 80 bytes |
| `mutes`       | number of mutes of the account                                                             |
| `mute1`..`mute3` | newest mutes first: `start,minutes,by,reason`, reason cut to 80 bytes                   |
| `email`       | only with 1107: e-mail of the account, else of the Battle.net account                      |
| `lastip`      | only with 1107: last IP of the account                                                     |
| `lastlogin`   | only with 1107: unix second of the last login                                              |
| `ipban`       | only with 1107: `1` when the last IP is banned, otherwise `0`                              |
| `ipbanreason` | only with 1107: reason of that IP ban                                                      |

Commas in `by` are replaced with spaces; the reason is the last item and may contain commas.

### Item grant operations (addon -> worldserver)

Both need `ADMIN_ADDON_USE` (1101) and `ADMIN_ITEM_GRANT` (1109); without 1109 the answer is
`ERR code=permission_denied;perm=1109` and nothing runs. A request must carry exactly the fields listed, otherwise
`ERR code=invalid`.

| `op`         | Permission | Fields                              | Effect                                                     | `OK` fields |
|--------------|------------|-------------------------------------|------------------------------------------------------------|-------------|
| `ITEMSEARCH` | 1109       | `q`                                 | searches the item templates, see below                     | see below   |
| `GIVEITEM`   | 1109       | `name`, `item`, `count`, `reason`   | Admin-API `GiveItem`: online into the bags and the rest by mail, offline by mail | `name` (as stored), `item`, `count`, `bags` (count put into the bags), `mailed` (count sent by mail), `saved=0` only when the save failed |

- `q`: 1 to 64 bytes after trimming spaces, no control bytes. Digits only: the item with that entry, `1`..`4294967295`
  (0 or 1 hit). Anything else needs at least 3 bytes and matches the item name in the session's locale (falling back
  to enUS) as a case-insensitive substring. Otherwise `invalid`.
- `ITEMSEARCH` is not audited and needs no audit stream.
- `ITEMSEARCH` is limited to 2 searches per second with bursts of 8, see "Rate limit and repeats"; over it the answer
  is `ERR code=rate_limited`.
- `GIVEITEM`: `name` and `reason` as for the target panel operations; `item` and `count` are digits only, no sign,
  `1`..`4294967295`. An unknown or deleted character gets `ERR code=not_found`, an unknown item
  `ERR code=item_not_found`, a grant that would need more mails than one request may send `ERR code=invalid`, an
  internal failure `ERR code=failed`.
- When the items were given but saving the character or the mails failed (Admin-API 1.26), the items exist until the
  character logs out or the server stops: online in the bags, or in the mailbox of a character in the world. Then the
  answer is `OK` with `saved=0` and the audit parameters end with `"saveFailed":true`. If nothing was given in memory,
  the answer stays `ERR code=failed`.
- `GIVEITEM` is audited like the target panel actions: the event `addon_action` (14) with the action `give_item`,
  the target character, the reason and the result (`success` or the error code). Its parameters on success are
  `{"itemId":N,"count":N,"delivery":"bags"|"mail"|"bagsAndMail","countInBags":N,"countMailed":N,"mailIds":[N,...]}`,
  the same as the panel's audit of a grant; a request refused after its fields were read carries
  `{"itemId":N,"count":N}`, and an `invalid` request `{}`. Without an audit stream it is not run and gets
  `ERR code=unavailable`, which is only logged.

### `OK` to `ITEMSEARCH`

| Field              | Content                                                                                    |
|--------------------|--------------------------------------------------------------------------------------------|
| `count`            | number of hits sent, `0` when nothing matched                                              |
| `more`             | `1`, only when more than 20 items matched                                                  |
| `i1`..`i<count>`   | hits by entry ascending, at most 20: `entry,quality,name` with the quality as a number `0`..`7`; the name is the last item and may contain commas |

### NPC spawner operations (addon -> worldserver)

Each needs `ADMIN_ADDON_USE` (1101) and `ADMIN_WORLD_SPAWN` (1110); without 1110 the answer is
`ERR code=permission_denied;perm=1110` and nothing runs. A spawn that is or would be persistent (`SPAWN` with
`persistent=1`, `MOVESPAWN` and `DELSPAWN` with `spawnid`) also needs `ADMIN_WORLD_SPAWN_PERSISTENT` (1121), checked
after 1110: without it `ERR code=permission_denied;perm=1121`. A request must carry exactly the fields listed,
otherwise `ERR code=invalid`. Only creatures; game objects stay in the web panel.

| `op`        | Fields | Effect | `OK` fields |
|-------------|--------|--------|-------------|
| `NPCSEARCH` | `q` | searches the creature templates like `ITEMSEARCH` the items, see below | see below |
| `SPAWN`     | `entry`, `persistent` (`0` or `1`), `reason`, and for the position either nothing, or `front` and `right`, or `map`, `x` and `y` | Admin-API `SpawnCreature`, see below | `entry`, `name`, `spawnid` (persistent) or `guid` (temporary), `map`, `x`, `y`, `z` |
| `NEARBY`    | `radius` | Admin-API `ListSpawnsNear` for creatures around the sender's position, nearest first | see below |
| `MOVESPAWN` | `spawnid` or `guid`, `reason` | Admin-API `MoveSpawn` to the sender's position and orientation (like `.npc move`) | `spawnid` or `guid`, `x`, `y`, `z` |
| `DELSPAWN`  | `spawnid` or `guid`, `reason` | Admin-API `DeleteSpawn` | `spawnid` or `guid`, `entry`, `removed` (objects removed from the world) |

- `NPCSEARCH`: `q` as for `ITEMSEARCH` (digits only: the creature with that entry, 0 or 1 hit; otherwise at least
  3 bytes, matched case-insensitively against the creature name in the session's locale, falling back to enUS),
  at most 20 hits by entry ascending. It shares the search limit of `ITEMSEARCH` (2 per second, bursts of 8,
  one bucket for `ITEMSEARCH`, `NPCSEARCH` and `NEARBY`), is not audited, needs no audit stream, and its answers
  are not stored for repeats.
- `SPAWN` position, always on the sender's map and phase unless clicked on the world map on another map:
  - no position field: the sender's position and orientation;
  - `front`, `right`: that many yards in front of and to the right of the sender (negative: behind, to the left),
    each an optional `-`, digits and optionally `.` and digits, `-100` to `100`, not both `0`; orientation the
    sender's; `z` is the map height at that point, searched down from the sender's height and from as high above
    it as the offset is long (a climb of up to 45 degrees, plus 2 yards), whichever ground lies nearer to the
    sender's height (uphill ground, but indoors the floor rather than the roof);
  - `map`, `x`, `y` (world map click, `C_Map.GetWorldPosFromMapPos`): `map` digits, `x` and `y` an optional `-`,
    digits and optionally `.` and digits; on the sender's map in the sender's instance and phase, otherwise the map
    must be a world map (no instance, battleground or arena) and the spawn goes into its base map in phase `0`; `z` is the highest ground
    at that point from the map height (terrain and buildings), orientation `0`.
  - No ground at the point (or outside the map): `ERR code=no_ground`. A temporary spawn into a grid that is not
    loaded: `ERR code=grid_not_loaded` (a persistent spawn there is written to the database and appears at grid
    load). A persistent spawn on a map that cannot hold one (instance, battleground, arena):
    `ERR code=map_not_persistent`. An unknown creature: `ERR code=creature_not_found`; one that cannot be spawned:
    `invalid`.
  - `persistent=0` spawns until the next restart, `persistent=1` also writes the `creature` row like `.npc add`.
- `spawnid`: digits, the database spawn id of a persistent spawn. `guid`: the object guid of a temporary creature
  as `NEARBY` and `SPAWN` send it; it must be on the sender's map and instance. Unknown: `ERR code=spawn_not_found`.
  `MOVESPAWN` and `DELSPAWN` of a `spawnid` need the sender on the spawn's map, otherwise `ERR code=failed`;
  `MOVESPAWN` of a `guid` needs the sender on the map in the guid, otherwise `failed`. A `guid` must name a
  creature the Admin-API spawned itself (`SPAWN` or the panel's `SpawnCreature`, until it is deleted or the
  worldserver restarts); any other creature (a script or encounter summon, a pet) is answered with `failed` without
  asking the Admin-API. `DELSPAWN` of such a `guid` from another map: `ERR code=spawn_not_found`.
- `NEARBY`: `radius` digits, `1` to `250` yards. Not audited, no audit stream, shares the search limit, answers not
  stored.
- `reason` as for the target panel operations: 1 to 255 bytes after trimming, mandatory.
- `SPAWN`, `MOVESPAWN` and `DELSPAWN` are audited like the target panel actions: the event `addon_action` (14) with
  the action `spawn`, `move_spawn` or `delete_spawn`, no target character (guid `0`, empty name), the reason and the
  result (`success` or the error code). Parameters, without the fields not known yet:
  - `spawn`: `{"kind":"creature","entry":N,"persistent":B,"position":"self"|"offset"|"map","front":F,"right":F,
    "mapId":N,"instanceId":N,"x":F,"y":F,"z":F,"orientation":F,"spawnId":N|"guid":S,"inWorld":B}` (`front` and
    `right` only for `offset`; `spawnId` or `guid` and `inWorld` on success);
  - `move_spawn`: `{"kind":"creature","spawnId":N|"guid":S,"mapId":N,"instanceId":N,"x":F,"y":F,"z":F,
    "orientation":F,"inWorld":B}` (`inWorld` on success);
  - `delete_spawn`: `{"kind":"creature","spawnId":N|"guid":S,"entry":N,"objectsRemoved":N}` (`entry` and
    `objectsRemoved` on success);
  - an `invalid` request `{}`.
  Without an audit stream they are not run and get `ERR code=unavailable`, which is only logged.

### `OK` to `NPCSEARCH`

| Field              | Content                                                                                    |
|--------------------|--------------------------------------------------------------------------------------------|
| `count`            | number of hits sent, `0` when nothing matched                                              |
| `more`             | `1`, only when more than 20 creatures matched                                              |
| `c1`..`c<count>`   | hits by entry ascending, at most 20: `entry,minlevel,maxlevel,name`; the name is the last item and may contain commas |

### `OK` to `NEARBY`

| Field              | Content                                                                                    |
|--------------------|--------------------------------------------------------------------------------------------|
| `count`            | number of spawns sent, `0` when none                                                       |
| `more`             | `1`, only when more than 20 creature spawns are in the radius                              |
| `s1`..`s<count>`   | nearest first, at most 20: `spawnid,guid,entry,dist,state,name`; `spawnid` `0` for a temporary spawn, `guid` empty when the creature is not in the world, `dist` in yards with one decimal, `state` `alive`, `dead`, `respawning`, `grid_not_loaded` or `not_spawned`; the name is the last item and may contain commas |

Positions in `OK` (`x`, `y`, `z`) have two decimals.

### Inspector operations (addon -> worldserver)

Each needs `ADMIN_ADDON_USE` (1101) and `ADMIN_CONTENT_VIEW` (1117); without 1117 the answer is
`ERR code=permission_denied;perm=1117` and nothing is read. A request must carry exactly the fields listed, otherwise
`ERR code=invalid`.

| `op`          | Fields | Effect | `OK` fields |
|---------------|--------|--------|-------------|
| `INSPECT`     | `kind` = `creature` or `gameobject`; or `kind` = `quest` or `spell` and `id` | reads the object, quest or spell, see below | see below |
| `QUESTSEARCH` | `q` | searches the quest templates like `ITEMSEARCH` the items (Admin-API 1.23) | see below |
| `SPELLSEARCH` | `q` | searches the spells like `ITEMSEARCH` the items (Admin-API 1.23) | see below |
| `INSPECTNEAR` | `radius` | Admin-API `ListSpawnsNear` for creatures and gameobjects around the sender's position, nearest first (Admin-API 1.23) | see below |

| `kind`       | Inspected object                                                                              |
|--------------|-----------------------------------------------------------------------------------------------|
| `creature`   | the sender's current selection; it must be a creature in the world on the sender's map, in the sender's phase and not owned by a player |
| `gameobject` | the nearest gameobject within 30 yards of the sender, also when it is open or used up, in the sender's phase and not owned by a player (Admin-API 1.26) |
| `quest`      | the quest template with that `id` and the sender's own progress (Admin-API 1.23)              |
| `spell`      | the spell with that `id` and the sender's own cooldowns (Admin-API 1.23)                      |

- All of them share the search limit of `ITEMSEARCH` (2 per second, bursts of 8, one bucket for every search); over
  it the answer is `ERR code=rate_limited`, nothing is read and no event is published. A request refused with
  `permission_denied` or `invalid` takes no token. They are not audited, need no audit stream, and their answers are
  not stored for repeats.
- `kind=creature` and `kind=gameobject` carry no other field. `kind=quest` and `kind=spell` carry exactly `kind` and
  `id`, digits only, no sign, `1`..`4294967295`.
- Without such an object the answer is `ERR code=no_target`; an unknown quest `ERR code=quest_not_found`, an unknown
  spell `ERR code=spell_not_found`.
- The values of a creature or gameobject are read the same way as the Admin-API operations `GetTemplate`,
  `GetLiveObject` and `GetAuras`; the quest objectives' progress the same way as `GetQuestHolders`; the spell's fields
  the same way as `GetSpellInfo` and its cooldowns as `GetCooldowns`.
- After an `OK` to `kind=creature`, `gameobject` or `quest`, `INSPECT` publishes the event `addon_entity_inspected` (16)
  with the accounts, the sender's guid, `kind` (`INSPECT_KIND_QUEST` and the quest id as `entry` for a quest) and
  `entry`; it needs no audit stream. The Admin service may answer with `INSPECTINFO`. A spell publishes no event.
- `QUESTSEARCH`, `SPELLSEARCH`: `q` as for `ITEMSEARCH` (digits only: the quest or spell with that id, 0 or 1 hit;
  otherwise at least 3 bytes, matched case-insensitively against the quest title or the spell name in the session's
  locale, falling back to enUS), at most 20 hits by id ascending. Spells without a name are never found by name.
- `INSPECTNEAR`: `radius` digits, `1` to `250` yards, like `NEARBY` but with 1117 instead of 1110 and for creatures
  and gameobjects.

### `OK` to `QUESTSEARCH`

| Field              | Content                                                                                    |
|--------------------|--------------------------------------------------------------------------------------------|
| `count`            | number of hits sent, `0` when nothing matched                                              |
| `more`             | `1`, only when more than 20 quests matched                                                 |
| `q1`..`q<count>`   | hits by id ascending, at most 20: `id,level,name` with `level` the quest level of the template (`-1` for a quest that scales with the player); the name is the last item and may contain commas |

### `OK` to `SPELLSEARCH`

| Field              | Content                                                                                    |
|--------------------|--------------------------------------------------------------------------------------------|
| `count`            | number of hits sent, `0` when nothing matched                                              |
| `more`             | `1`, only when more than 20 spells matched                                                 |
| `s1`..`s<count>`   | hits by id ascending, at most 20: `id,name`; the name is the last item and may contain commas |

### `OK` to `INSPECTNEAR`

| Field              | Content                                                                                    |
|--------------------|--------------------------------------------------------------------------------------------|
| `count`            | number of spawns sent, `0` when none                                                       |
| `more`             | `1`, only when more than 20 creature and gameobject spawns are in the radius               |
| `s1`..`s<count>`   | nearest first, at most 20: `kind,spawnid,guid,entry,dist,state,name` with `kind` `c` (creature) or `g` (gameobject) and the other items as in the `OK` to `NEARBY`; the name is the last item and may contain commas |

### `OK` to `INSPECT`

Fields in this order; text fields and lists that are empty are left out. When all auras do not fit into 32 parts,
`auras` still counts all of them and `a1`..`a<n>` carry only the first ones that fit. An answer that would need more
than 32 parts even without auras is `ERR code=too_large` and publishes no event.

| Field                | Value                                                                                  |
|----------------------|----------------------------------------------------------------------------------------|
| `kind`               | `creature` or `gameobject`                                                             |
| `entry`, `name`      | template entry and name                                                                |
| `guid`               | low part of the object guid, decimal                                                   |
| `spawnid`            | DB spawn id, `0` for a temporary spawn                                                 |
| `map`, `x`, `y`, `z` | live position                                                                          |
| `state`              | `alive`, `dead` or `respawning`                                                        |
| `hp`, `maxhp`        | creature only, live health                                                             |
| `level`              | creature only, template levels `min-max`, one number when both are equal               |
| `faction`, `npcflag` | creature only, template values                                                         |
| `type`, `display`    | gameobject only, template type and display id                                          |
| `dbpos`              | `map,x,y,z` of the DB spawn, only when `spawnid` is not `0`                            |
| `respawn`            | DB respawn time in seconds, only when `spawnid` is not `0`                             |
| `phase`              | live phase ids, comma separated                                                        |
| `gostate`, `lootstate` | gameobject only, live state and loot state as numbers                                |
| `ai`, `script`       | AI name and script name                                                                |
| `qstart`, `qend`     | ids of the quests the object starts and ends, ascending, comma separated               |
| `auras`              | number of auras on the creature; `0` for a gameobject                                  |
| `a1`..`a<n>`         | the auras by spell id ascending, all of them or the first ones that fit: `spell,stacks,remaining,max,flags,name`; durations in milliseconds, `-1` when permanent; `flags` `p` passive, `h` harmful, `ph` both, empty otherwise; the name is the last item and may contain commas |

### `OK` to `INSPECT kind=quest`

Fields in this order; fields that are empty are left out.

| Field                | Value                                                                                  |
|----------------------|----------------------------------------------------------------------------------------|
| `kind`               | `quest`                                                                                |
| `entry`, `name`      | quest id and title in the session's locale, falling back to enUS                       |
| `level`              | quest level of the template, `-1` for a quest that scales with the player             |
| `minlevel`           | minimum level of the template                                                          |
| `status`             | the sender's own status: `none` (not in the quest log and never rewarded), `incomplete`, `complete`, `failed` or `rewarded` |
| `timer`              | seconds left on the sender's quest timer, only while a timed quest is in the log       |
| `objectives`         | number of objectives of the quest                                                      |
| `o1`..`o<n>`         | the objectives in storage order: `done,required,description`; `done` is the sender's progress counted like `GetQuestHolders`, `0` unless `status` is `incomplete`, `complete` or `failed`; the description is the last item and may contain commas |

When the answer does not fit into 32 parts, trailing `o` fields are left out until it fits; `objectives` still
names all objectives of the quest. A quest that does not fit even without objectives is `ERR code=too_large`.

### `OK` to `INSPECT kind=spell`

Fields in this order; fields that are empty are left out. When the answer does not fit into 32 parts, trailing `f`
fields are left out until it fits; it is never `too_large`.

| Field                | Value                                                                                  |
|----------------------|----------------------------------------------------------------------------------------|
| `kind`               | `spell`                                                                                |
| `entry`, `name`      | spell id and name                                                                      |
| `provenance`         | `1` when the worldserver recorded where each value comes from (`Admin.Enable = 1`), else `0` |
| `f1`..`f<n>`         | core values of `GetSpellInfo` under its field names, each only when `GetSpellInfo` lists it, in this order: `castTimeMs`, `durationMs`, `recoveryTime`, `categoryRecoveryTime`, `categoryId`, `chargeCategoryId`, `rangeMin`, `rangeMax`, `schoolMask`, `powerCosts[0].powerType`, `powerCosts[0].manaCost`, `manaCost`, `manaCostPct`, then for the effects 0..2 that exist `effects[<i>].effect`, `effects[<i>].applyAuraName`, `effects[<i>].basePoints` and `effects[<i>].triggerSpell`. Each `name,layer,source,value`: `layer` `db2`, `hotfix`, `serverside`, `correction`, `classic`, or empty without provenance; `source` as in `GetSpellInfo` (e.g. `spell_misc`), possibly empty; the value is the last item and may contain commas |
| `cooldown`           | the sender's remaining cooldown on the spell in milliseconds, `-1` while it is on hold; left out without one |
| `catcooldown`        | the sender's remaining category cooldown in milliseconds; left out without one         |
| `charges`            | `consumed,max,nextms` of the spell's charge category for the sender; left out when the spell has none or no charge is consumed |

### Ticket operations (addon -> worldserver, Admin-API 1.25)

Each needs `ADMIN_ADDON_USE` (1101) and `ADMIN_TICKETS` (1113); without 1113 the answer is
`ERR code=permission_denied;perm=1113` and nothing happens. A request must carry exactly the fields listed, otherwise
`ERR code=invalid`. The tickets are those of the support site (`support_tickets` in the auth database) and only
those of this realm. They belong to the admin-server (assignments, audit), so the worldserver does not read them:
after the checks above it publishes the Admin-API event `addon_ticket_requested` (17) with the Battle.net and game
account, the sender's guid, the action (`ADDON_TICKET_ACTION_LIST`, `_TAKE`, `_GOTO`, `_CLOSE`), the ticket id (`0`
for `TICKETS`) and the message id, and sends no answer itself. The admin-server answers with the Admin-API operation
`AddonTicketAnswer`, which the worldserver sends to the sender as `OK` or `ERR` with the id of the request. When the
sender has lost 1113 while the request waited, the worldserver sends `ERR code=permission_denied;perm=1113` instead of
the admin-server's answer.

| `op`          | Fields | Effect | `OK` fields |
|---------------|--------|--------|-------------|
| `TICKETS`     | none   | lists the tickets of this realm that are not closed | see below |
| `TICKETTAKE`  | `id`   | assigns the ticket to the sender's Battle.net account, like "Zuweisen" in the panel | `id`, `status`, `assignee` |
| `TICKETGOTO`  | `id`   | teleports the sender to the position stored in the ticket (Admin-API `Teleport` as the sender, so it also needs 1108) | `id`, `map`, `x`, `y`, `z` |
| `TICKETCLOSE` | `id`   | closes the ticket, like "Schließen" in the panel | `id`, `status` |

- `id`: digits only, no sign, `1`..`4294967295`.
- `status` is `open`, `answered` or `closed`; `assignee` is the name the panel shows for the assigned staff account.
- Errors from the admin-server: `ticket_not_found` (unknown id or a ticket of another realm), `ticket_closed`
  (`TICKETTAKE` or `TICKETCLOSE` on a closed ticket; `TICKETGOTO` works on closed tickets too), `no_position`
  (`TICKETGOTO` on a ticket whose map and position are all `0`), the errors of `Teleport` as for `TPGOTO`
  (`permission_denied` with `perm`, `failed`, `not_online`), and `unavailable` when the admin-server has no ticket
  database or cannot read or write it.
- Without an audit stream (no subscriber to the Admin-API events) the worldserver answers `ERR code=unavailable`
  at once and publishes nothing. Each ticket request takes a token from the search bucket (see Rate limits); over it the
  answer is `ERR code=rate_limited` and nothing is published. When no `AddonTicketAnswer` arrives within **10 seconds**, the worldserver answers
  `ERR code=unavailable` itself; a later `AddonTicketAnswer` for that id is rejected (`CONFLICT`
  `ADDON_REQUEST_NOT_PENDING`).
- An exact repeat of a ticket request whose answer is still pending is dropped without an answer, like `CHARINFO`.
  Any other ticket request with the id of a ticket request whose answer is still pending is answered
  `ERR code=invalid` and publishes nothing, because the admin-server's answer names only the id.
  Answers to `TICKETTAKE`, `TICKETGOTO` and `TICKETCLOSE` are stored for repeats like other actions; answers to
  `TICKETS` are not stored, like searches, so a repeated `TICKETS` lists again.
- `TICKETS` is not audited. `TICKETTAKE`, `TICKETGOTO` and `TICKETCLOSE` are audited by the admin-server
  (`ticket.assigned`, `ticket.teleported`, `ticket.closed`, target `ticket:<id>`, with `source` `addon` and the
  message id), also when they fail.

### `OK` to `TICKETS`

| Field            | Content                                                                                    |
|------------------|--------------------------------------------------------------------------------------------|
| `count`          | number of tickets sent, `0` when none is open                                              |
| `more`           | `1`, only when more than 20 tickets are not closed                                         |
| `t1`..`t<count>` | at most 20, `open` before `answered`, oldest first within each: `id,status,category,created,assignee,character,subject` with `created` in unix seconds, `assignee` and `character` possibly empty, commas in them replaced with spaces; the subject is the last item, cut to 60 bytes, and may contain commas |

### `OK` (worldserver -> addon, answer to a toolbar, target panel, item grant, NPC spawner, inspector or ticket operation)

Carries the id of the request and the fields of the tables above.

### `NOTES` (worldserver -> addon, id `0`)

Sent by the Admin-API operation `AddonNotes` (1106) to the character that viewed a character card, with the staff
notes the web panel keeps about that character.

| Field          | Value                                                                       |
|----------------|-----------------------------------------------------------------------------|
| `guid`         | guid of the character the notes are about                                   |
| `total`        | number of notes about that character                                        |
| `n1`..`n3`     | newest notes first: `unix,author,body`; commas in the author become spaces, the body may contain commas |

### `INSPECTINFO` (worldserver -> addon, id `0`)

Sent by the Admin-API operation `AddonInspect` (1117) to the character that inspected an object, with what the web
panel knows about that entry.

| Field          | Value                                                                       |
|----------------|-----------------------------------------------------------------------------|
| `kind`, `entry` | as in the `OK` to `INSPECT`: `creature`, `gameobject` or `quest` (quest id as `entry`) |
| `rows`         | matrix rows of the entry in the newest matrix run, `0` when it is not in the matrix |
| `matrix`       | `status:cells` comma list in the order of the request, left out when empty |
| `findings`, `open` | number of all and of open findings, left out when they are not known    |

### `PUSH` (worldserver -> addon, id `0`)

Sent by the Admin-API operation `AddonPush` to one character.

| Field  | Value                                               |
|--------|-----------------------------------------------------|
| `kind` | `message` or `task`                                 |
| `text` | 1 to 500 bytes of UTF-8, trimmed, no control bytes  |
| `from` | sender name, 1 to 64 bytes                          |

### `RESTART` (worldserver -> addon, id `0`)

Sent whenever a shutdown or restart is scheduled, and when it is cancelled.

| Field     | Value                                                             |
|-----------|-------------------------------------------------------------------|
| `in`      | seconds until the shutdown, `0` when cancelled                    |
| `restart` | `1` for a restart, `0` for a shutdown (and when cancelled)        |
| `reason`  | the reason, possibly empty                                        |
| `cancel`  | `1`, present only when the shutdown was cancelled                 |

Cancelled: `v1|0|1/1|RESTART|in=0;restart=0;reason=;cancel=1`.

### `TICKETNEW` (worldserver -> addon, id `0`)

Sent by the worldserver itself (Admin-API 1.25) for every new support ticket of this realm, to every session that
may receive server messages (below) and also holds `ADMIN_TICKETS` (1113). While the Admin service runs
(`Admin.Enable = 1`), the worldserver looks into `support_tickets` of the auth database every **10 seconds** for
tickets of its realm with a higher id than the highest it has seen (at start: the highest id there is, so old
tickets never notify), at most 10 per look, oldest first. Each new ticket is published as the Admin-API event
`ticket_created` (18: ticket id, category, subject, character guid and name, and `notified`, the number of
sessions that got `TICKETNEW`) and sent as `TICKETNEW`. When the table cannot be read (no support site), the
worldserver logs that once and tries again at the next look.

| Field       | Value                                                        |
|-------------|--------------------------------------------------------------|
| `id`        | ticket id                                                    |
| `category`  | `bug`, `stuck`, `account`, `player` or `other`               |
| `character` | name of the character that opened it, left out when empty    |
| `subject`   | subject, cut to 60 bytes                                     |

### Who gets server messages

`PUSH`, `NOTES`, `INSPECTINFO`, `TICKETNEW` and `RESTART` go only to sessions whose addon completed `HELLO` (got `CAPS`) since the character logged in and
that still hold `ADMIN_ADDON_USE`. A `HELLO` answered while a shutdown is pending gets, right after `CAPS`, one
`RESTART` with the seconds still remaining.
