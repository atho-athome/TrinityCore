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
- `ITEMSEARCH` searches the item templates on the game thread, so it has its own, stricter limit on top of that:
  at most **2 searches per second** on average with bursts of up to **8** per session (token bucket, 8 tokens,
  2 per second). A search over it is answered with `ERR code=rate_limited` (id of that request) every time and searches
  nothing; a request refused with `permission_denied` or `invalid` takes no search token.
- The worldserver keeps the answers to the last 16 complete requests of a session. An exact repeat of one of them
  (same id, op and payload) within **30 seconds** of the original request is not run again; the stored answer is sent
  once more. Addon retries therefore reuse the id, op and payload of the request. Any other request is run, even when
  its id is among the stored ones (a different op or payload, or later than 30 seconds).
- Answers to `ITEMSEARCH` are not stored and do not count towards the 16, so searching cannot push the answer to a
  `GIVEITEM` or another action out before its retry; a repeated `ITEMSEARCH` is searched again.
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
| `failed`       | the operation could not run now (e.g. in flight, combat, instance or battleground rules, higher security, oneself as target) |
| `already_banned` | `BAN`: the account, character or IP is already banned                         |
| `ip_not_known` | `BAN target=ip`: the account has no last IP to ban                              |
| `item_not_found` | `GIVEITEM`: no item has that entry                                            |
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
| `api`   | Admin-API version of the worldserver, `<major>.<minor>` (as `AdminApi::CurrentApiVersion`), e.g. `1.20`   |
| `proto` | protocol version the worldserver speaks, here `1`                                                         |
| `perms` | the Admin permissions (1100-1199) the session holds on this realm, ascending, comma separated, possibly empty |

The addon shows only the functions whose permissions are in `perms`. The worldserver checks every request anyway.
`perms` is never stored in SavedVariables. A `HELLO` with `proto` lower than 1 or missing fields is answered with
`ERR code=bad_payload`.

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
account has a higher security level on this realm than the sender's get `ERR code=failed`, for `UNSTUCK` also when that
character is offline.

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
  `failed` and `unavailable`.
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
| `GIVEITEM`   | 1109       | `name`, `item`, `count`, `reason`   | Admin-API `GiveItem`: online into the bags and the rest by mail, offline by mail | `name` (as stored), `item`, `count`, `bags` (count put into the bags), `mailed` (count sent by mail) |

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

### `OK` (worldserver -> addon, answer to a toolbar, target panel or item grant operation)

Carries the id of the request and the fields of the tables above.

### `NOTES` (worldserver -> addon, id `0`)

Sent by the Admin-API operation `AddonNotes` (1106) to the character that viewed a character card, with the staff
notes the web panel keeps about that character.

| Field          | Value                                                                       |
|----------------|-----------------------------------------------------------------------------|
| `guid`         | guid of the character the notes are about                                   |
| `total`        | number of notes about that character                                        |
| `n1`..`n3`     | newest notes first: `unix,author,body`; commas in the author become spaces, the body may contain commas |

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

### Who gets server messages

`PUSH`, `NOTES` and `RESTART` go only to sessions whose addon completed `HELLO` (got `CAPS`) since the character logged in and
that still hold `ADMIN_ADDON_USE`. A `HELLO` answered while a shutdown is pending gets, right after `CAPS`, one
`RESTART` with the seconds still remaining.
