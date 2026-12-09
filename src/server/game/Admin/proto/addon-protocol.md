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
- The worldserver keeps the answers to the last 16 complete requests of a session. An exact repeat of one of them
  (same id, op and payload) within **30 seconds** of the original request is not run again; the stored answer is sent
  once more. Addon retries therefore reuse the id, op and payload of the request. Any other request is run, even when
  its id is among the stored ones (a different op or payload, or later than 30 seconds).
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
| `api`   | Admin-API version of the worldserver, `<major>.<minor>` (as `AdminApi::CurrentApiVersion`), e.g. `1.17`   |
| `proto` | protocol version the worldserver speaks, here `1`                                                         |
| `perms` | the Admin permissions (1100-1199) the session holds on this realm, ascending, comma separated, possibly empty |

The addon shows only the functions whose permissions are in `perms`. The worldserver checks every request anyway.
`perms` is never stored in SavedVariables. A `HELLO` with `proto` lower than 1 or missing fields is answered with
`ERR code=bad_payload`.
