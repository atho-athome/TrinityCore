# forever_data

`forever_data` reads the Forever community data and prints machine-readable answers. Agents use it to find and check
quest, NPC and loot gaps (see AGENTS.md section 3). There are two sources:

- the ForeverDB.net addon data (group `fdb`);
- the Wowhead Forever crawl (group `wh`).

Two more groups are **lookup only** (confirm / compare, never copied into SQL, never change a verdict): QuestieDB
Forever (`qdb`) and WarcraftDB Forever (`wcdb`), see [qdb and wcdb](#qdb-and-wcdb-lookup-only-sources).

The `check` group compares the sources with the core.

    python3 -I tools/forever_data/forever_data.py <group> <command> [options]
    python3 -I tools/forever_data/forever_data.py schema list        # every command, its options and its output

Python 3 standard library only. Always run it with `python3 -I`: the data folders hold untrusted downloads.

## Output

Every command prints one JSON envelope:

    {"tool": "forever_data", "schema": 1, "command": "fdb quest", "generated": "<UTC time>",
     "sources": {"foreverdb": {"version", "build", "addon_version", "credit", ...}}, "data": ..., "warnings": [...]}

- On an error the envelope has `"error": {"code", "message"}` instead of `data`, and the exit code is not 0.
- `--jsonl` prints list results one object per line.
- `--text` prints a short form for people to read.

## Paths

| Option | Environment variable | Default |
|---|---|---|
| `--fdb-dir` | `FDB_DIR` | `$FOREVER_DATA_DIR/foreverdb`, else `~/forever-data/foreverdb` |
| `--wh-raw` | `WH_RAW` | `~/forever-data/wowhead/raw` |
| `--cache` | `FOREVER_DATA_CACHE` | `$XDG_CACHE_HOME/forever_data`, else `~/.cache/forever_data` |

## Licences and evidence

- ForeverDB data is GPL-3.0. Every `fdb` output names the data version and build and carries the credit
  `Data from ForeverDB.net, build <build>`. Keep that credit in every SQL header or commit that uses the data.
- The Lua files are **data, never code**. `lualite.py` parses table literals only and never executes anything.
- ForeverDB mixes Forever data with Classic (CMaNGOS) data. Only values tagged `forever_evidence: true` count as
  Forever evidence in the sense of AGENTS.md.

## fdb

The ForeverDB addon data is a `manifest.json` plus `data/*.lua` files, all Lua table literals. `fdb` turns them into
records. Each value in a record carries its source and an evidence flag.

### Data layouts

`fdb` accepts three layouts of `--fdb-dir`:

- **flat**: `<dir>/manifest.json` and `<dir>/data/*.lua`. This is how the addon zip unpacks; the current local copy
  is flat.
- **versioned**: `<dir>/current` is a text file that names a version, and `<dir>/versions/<version>/` holds that
  version's `manifest.json` and `data/`. Only `fdb update` writes this layout.
- **version**: a single `versions/<version>` folder, given directly. Use it to compare two versions with `fdb diff`.

Files in `data/` whose names are not `*.lua` are listed as `ignored_files` and never read. The local copy has one such
file, named `'data',`.

The version, build, build time, level cap and addon version come from the `data/Meta.lua` table `ns.meta`. The
manifest itself has no build field.

### Update

`fdb update` does this, in order:

1. Fetches the manifest with urllib and the generic User-Agent `ForeverCore-forever_data/1`. No personal data is
   sent.
2. Compares the manifest with the installed version, or with the `--seed` install when the folder is new.
3. Writes `versions/<new>.partial/`:
   - files whose sha256 is unchanged are copied from the old version;
   - every other file is downloaded, and every sha256 is verified against the manifest;
   - a manifest URL that leaves the base URL is refused.
4. Renames the folder to `versions/<new>/` and switches `current` atomically.

Old versions are kept. If anything fails (`sha_mismatch`, `fetch_failed`), `current` stays as it was.

- `--dry-run` only prints the plan: added, changed, removed, unchanged and bytes to download.
- A flat folder is refused with `layout_flat`. Update into a new folder and pass `--seed <flat dir>` to reuse the
  files that are already local.
- A reply that is not JSON (an HTML page or a Cloudflare challenge) gives `manifest_not_json`.

> **Manifest location:** `https://foreverdb.net/downloads/addon-manifest.json`, the URL the ForeverDB Uploader
> (Linux 2.9.x) fetches. The old `https://foreverdb.net/manifest.json` answers HTTP 404 with an HTML page since
> 28 Nov 2026. `--manifest-url <url>` overrides it; relative file URLs in the manifest resolve against `--base-url`.
> The manifest is stored as `manifest.json` in each version folder.

### Parse cache

Parsed files are cached as gzip JSON in `<cache>/fdb/<version>/<file>.<sha16>.p<parser version>.json.gz`.

- The cache key is the file's sha256 plus `PARSER_VERSION`. A changed file or a new parser never reads a stale
  entry.
- Tables whose keys are not strings are stored as `{"\u0000m": [[key, value], ...]}`, so integer keys come back as
  integers.
- `--no-cache` turns the cache off.
- Timings on the real data (61 files):

  | | seconds per command |
  |---|---|
  | warm cache | 0.15-0.2 |
  | first run | 0.45-1.4 |
  | without a cache | 0.3-0.9 |

  The cache is 4.9 MB.

### Commands

| Command | What it prints |
|---|---|
| `fdb status` | version, build, age in days, layout, and per file ok/mismatch/missing/extra |
| `fdb update [--dry-run] [--base-url U] [--manifest-url U] [--seed DIR]` | the plan or the result (see above) |
| `fdb files` | every data file with size, sha, table names and entry counts |
| `fdb get FILE [PATH...] [--limit N]` | a raw parsed table or a value inside it; list indexes are 1-based |
| `fdb quest ID...` / `fdb npc ID...` / `fdb item ID...` / `fdb object ID...` | records (below); an unknown id gives `null` |
| `fdb loot ID [--by npc\|item\|object]` | loot rows of an NPC or object, or of an item (`--by item`) |
| `fdb rates QUEST` | the quest's item objectives with every measured drop rate |
| `fdb rares [--zone UIMAP\|NAME]` | rare rows, all of them or one zone's |
| `fdb vendor NPC [--with-record]` | vendor rows of an NPC |
| `fdb ids KIND [--forever-only]` | every id of quest, npc, item or object; `--forever-only` keeps ids with Forever evidence |
| `fdb search QUERY [--kind K] [--limit N]` | name or title search |
| `fdb diff DIR_A DIR_B [--kind K] [--limit N]` | records added, removed or changed between two installs or versions |

Every command takes `--no-cache` and the common options.

Example (`--text`):

    $ fdb rates 60 --text
    quest 60 Kobold Candles
      item 772 Large Candle x8
        475       43.98% of  1046 forever      QuestRates.lua
        40        41.73% of   508 forever      QuestRates.lua

### Sources and evidence

Each value is tagged with a source key.

| Key | Origin | `forever_evidence` |
|---|---|---|
| `forever` | WoW Forever itself: the client, the game cache and players' Companion recordings | true |
| `questie` | QuestieDB's Forever data | true, except when only its legacy layer has the quest (layer without `n`/`c`/`t`/`a`) |
| `att` | AllTheThings' Forever database | true |
| `foreverdb` | ForeverDB without a stated origin, or mixed Forever/Classic | false, unless a "seen in Forever" flag of the same row says so (NPCs `seen`, Supplies `[7]`, Pets `fv`, Loot vendors `fv`) |
| `droptables` | Drop Tables contributors' counts (LootCommunity.lua) | false (kept apart by ForeverDB as a fallback) |
| `cmangos` | Classic data (CMaNGOS classic-db) | **false** |

How `value` is chosen: values with evidence first, then by source rank
`forever > questie > att > foreverdb > droptables > cmangos`. This is ForeverDB's own rule: "QuestieDB wins over
Classic data, never over Forever's data or players' records".

### Record shape

    {"id": 88807, "kind": "quest", "known_in": ["QuestForever.lua", ...],
     "forever_evidence": true,            # some value of the record has evidence
     "new_in_forever": true | false | null,
     "fields": {"level": {"value": 48, "source": "forever", "forever_evidence": true, "conflict": false,
                          "all": [{"value": 48, "source": "forever", "forever_evidence": true, "file": "QuestForever.lua"},
                                  {"value": 48, "source": "cmangos", "forever_evidence": false, "file": "QuestClassic.lua"}]}}}

- `all` is present only when more than one source has the field.
- `conflict` is true when the sources disagree.
- A map position (`spot`) is `{map: uiMap, x, y}`, with x and y in percent. ForeverDB packs it as base36
  `map*1e6 + x*10*1000 + y*10`.
- References (`starts`, `ends`) are strings: `n<npc>`, `o<object>`, `i<item>`.

### Fields per kind

**quest**

- QuestForever.lua (source `forever`):
  - `title`, `level`, `min_level` (0 = unknown), `objective_text`, `starts`, `ends`;
  - `players_seen`: the number of players who recorded the quest;
  - `new_in_forever`, `prev_quest_confirmed`, `lowest_level_completed`, `lowest_offer_level`;
  - `side`: `a`, `h` or empty;
  - `classes_mask`;
  - `client_poi`: the client's quest POIs, `{start, end, objectives: {n: [spot]}}`;
  - `seen_spots`: where players were offered, handed in or completed objectives;
  - `unavailable` (qfRemoved), `twins` (qfTwin).
- QuestQuestie.lua (`questie`) and QuestAtt.lua (`att`):
  - `title`, `level`, `min_level`, `races_mask`, `starts`, `ends`, `classes_mask`, `side`;
  - `objectives`: `[{type: n|o|i|..., id, count}]`;
  - `questie_layer` / `att_layer` and `*_overrides`: raw flags. `n` in the questie layer means new in Forever.
- QuestClassic.lua (`cmangos`):
  - `title`, `level`, `min_level`, `side`, `classes_mask`, `races_mask`, `starts`, `ends`, `objectives`;
  - `needs_all`, `needs_one_of`, `exclusive_group`, `skill`, `flags`, `reputation`, `breadcrumb_for`;
  - `only_while_in_log_of`.
  - `likely_not_in_forever` (qcGone) is tagged `forever`: it is ForeverDB's conclusion from players' recordings.
- Quests.lua (`forever`): `zone`, `giver_name`, `giver_spot` of new quests players found.
- QuestXP.lua:
  - `xp`: base XP;
  - `objective_kinds`.
- QuestGuide.lua (source per column from its source flags: `f` = forever, `c` = cmangos, else foreverdb):
  - `zone`, `text`, `objectives_text`, `money`;
  - `xp_seen`: `{xp, level}`;
  - `reward_items`, `reward_choice`, `reputation_reward`;
  - `quests_before`, `quests_after`: `[{id, forever_link}]`;
  - `tips`, `item_given`, `group_size`;
  - `class_rewards_seen`: per class, `{get, choose}`.

**npc**

- `name` comes from QuestForever, Questie, ATT, CMaNGOS, NPCs, Supplies, Rares, Pets and Loot.
- `spots`: Questie, ATT and CMaNGOS spawn points. `seen_spots`: Forever sightings.
- NPCs.lua:
  - `title`, `place`, `side`;
  - `seen_in_forever`: the row's flag. It also sets the evidence of the row's other values.
- `sells`: `{items, recipes}`.
- `trainer`: `class:<c>` or `profession:<p>`.
- `level`:
  - QuestXP packed levels (foreverdb);
  - Rares, with the source the row states;
  - Pets.
- Rares.lua: `rank`, `creature_type`, `respawn_seconds` `[min, max]`, `spawns` (cmangos), `seen_spots` (forever),
  `rare`.
- Pets.lua: `pet_family`, `attack_speed`, `pet_places`.
- `boss_of` (Loot.lua).
- `starts_quests`, `ends_quests`: per source.

**item**

- `name` (all name tables), `quality` (Dungeons = forever, QuestGuide = foreverdb).
- Items.lua facts:
  - `new_in_forever` and `changed_in_forever`: forever;
  - `reputation_required`: forever;
  - `made_by`, `used_in`: foreverdb;
  - `vendors_summary`: `{vendors, first_vendor, zone, seen_in_forever}`;
  - `drop_summary`: `{best_source, chance_x10, classic, sources, chance_x100}`. Tagged cmangos when `classic`, else
    forever;
  - `quest_summary`: same rule;
  - `drops_seen`: `{drops, players}`;
  - unknown fact letters stay raw as `fact_<letter>`.
- `sold_by` and `vendor_count`.
- `drops_from`: loot rows grouped by source and file.
- `starts_quests`.

**object**

- `name` and `spots` (Questie, CMaNGOS).
- `starts_quests`, `ends_quests`.

**loot row** (`fdb loot`, `drops_from`, `rates`)

    {item, npc | object | npc_candidates, npc_name?, instance?, source, forever_evidence, file,
     chance_pct?, share_pct?, samples?, samples_of?, drops_seen?, hidden?, col2?}

Where the rows come from:

| File | Source | Content |
|---|---|---|
| QuestRates.lua | forever | `chance_pct` with `samples` = looted corpses. This is the drop-rate measurement for AGENTS.md's rule "at least 50 samples, 99 % interval". |
| QuestForever.lua qfItemSrc | forever | `share_pct`: the share of the item's recorded loot that came from this creature. This is **not** a drop chance. |
| Loot.lua | per row (`f` forever, `c` cmangos) | dungeon bosses and trash, with `samples` = looted kills, `drops_seen`, and `hidden` (hidden by Blizzard / revealed by players) |
| Rares.lua | per row (`s` forever, `c` cmangos) | `chance_pct` and an undocumented `col2` |
| QuestXP.lua qdrop | foreverdb | quest-item chance |
| LootCommunity.lua | droptables | matched by NPC name: `npc`, or `npc_candidates` when the name is ambiguous |
| QuestClassic.lua qcItem, dgClassic | cmangos | chance |
| QuestQuestie.lua qqItem | questie | the drop source only, no chance |

Rows are sorted: evidence first, then source rank, then samples.

**vendor row**

    {npc, item, price_copper?, stack?, limited?, standing?, faction?, kind?, hidden?, source, forever_evidence, file}

| File | Content | Evidence |
|---|---|---|
| NPCs.lua `sold` | groups of 4: npc, price, stack, limited | the NPC's seen flag |
| Supplies.lua | item lists | the row's seen flag |
| Loot.lua `vend` | `standing`: a reputation rank, or `pvp rank N` | the row's `fv` flag |

**rare** (`fdb rares`)

    {npc, name, level: [min, max], level_source, rank, rank_source, type, respawn_seconds: [min, max], display,
     pool_limit, flags, spawns: [spot], seen_spots: [spot], seen_info, loot: [{item, col2, chance_pct, source, name}],
     instance}

`flags`, `seen_info` and loot `col2` are undocumented by ForeverDB and are passed on raw.

### Not interpreted, excluded

- **QuestCompletist.lua** is not GPL-3.0: its header forbids reuse outside the addon. It is never used for records,
  `ids`, `search` or `diff`, and `fdb get` on it warns.
- Other files (Coach, Assist, Gear, Atlas, Collections, ...) are not normalised. `fdb get` returns them raw.

### Python API

    import sys; sys.path.insert(0, 'tools/forever_data')
    import fdb_source
    db = fdb_source.load(fdb_dir=None, cache_dir=None, use_cache=True)   # None = the command line defaults
    db.meta()                         # {version, build, built, addon_version, level_cap, site, layout, root, dir, credit}
    db.source_info()                  # {'foreverdb': {...}} for common.emit(sources=...)
    db.quest(id) / db.npc(id) / db.item(id) / db.object(id)   # record or None
    db.loot(id, by='npc')             # [loot row], by = npc | item | object
    db.rates(quest_id)                # {quest, title, objective_kinds, items: [{item, name, count, objective_from, measured, other}]}
    db.vendor(npc_id)                 # {npc, name, record, items: [vendor row]} or None
    db.rares(zone=None)               # [rare]; zone = uiMap id or zone name
    db.ids(kind, forever_only=False)  # sorted ids
    db.search(text, kind=None, limit=50)
    db.table(file, name=None)         # raw parsed table(s) of one data file

Errors are raised as `common.ToolError(code, message)`. The codes are:

- data folder: `fdb_not_found`, `file_not_found`, `layout_bad`, `lua_parse_error`;
- arguments: `bad_argument`, `path_not_found`, `zone_unknown`;
- update: `layout_flat`, `manifest_bad`, `manifest_not_json`, `fetch_failed`, `sha_mismatch`, `url_outside_base`,
  `version_exists`.

### Tests

    python3 -I tools/forever_data/smoke_test.py

The test uses only small self-made Lua fixtures in a temporary folder; no ForeverDB file is read or shipped. It covers:

- the parser: long strings, escapes, comments, nested tables, negative and hex numbers, trailing separators, and
  refusal of non-literals;
- records and evidence, the cache, the CLI and `diff`;
- `update` against a local HTTP server: dry run, seed, up to date, an HTML reply, a flat folder refused, and a sha
  mismatch that leaves `current` unchanged.
## wh

The Wowhead Forever crawl store. **This tool never contacts wowhead.com.** Pages are fetched by a person's browser
with [`wowhead_crawler.js`](wowhead_crawler.js); `wh import` moves the crawler's downloads into the store, and the
other commands parse the stored pages. The embedded page JavaScript is read as data by `jslit.py` (a literal
reader); nothing from a page is ever evaluated.

Store: `--wh-raw` / `--raw` (env `WH_RAW`, default `~/forever-data/wowhead/raw`), layout
`<kind>/<id>.json.gz` = `{"status": <http status>, "html": "<page>"}`. Kinds: `quest`, `npc`, `object`, `item`, and
the same with a language suffix for other Wowhead languages (`quest_de`, `npc_de`, ...). The state of every page is
cached in `--cache` (`wh_index_<hash>.json`, keyed by file size and time).

Page states: `ok`, `not_found` (Wowhead 404), `captcha` (HTTP 405, or a "Human Verification" page), `rate_limited`
(HTTP 403 / 429 / 202), `http_<n>`, `no_data` (200 but no `g_<kind>[id]` record), `unreadable`, `missing`.

### Commands

| Command | What |
|---|---|
| `wh status [--parse]` | pages per kind, states, not-200 / CAPTCHA / no-data counts, oldest and newest page time; `--parse` parses every valid page and counts parser warnings |
| `wh quest <id...> [--de]` | normalised quest records (below); the `de` block is added when a `quest_de` page exists (`--de`: always, `null` plus a warning without one) |
| `wh npc <id...>` | name, subname, level range, classification, type, reaction (alliance/horde), faction, zones and spawn coordinates, loot (drops, pickpocketing, skinning ... with count / outof / rate %), quests started / ended / objective of, vendor items with cost and stock, abilities, teaches |
| `wh object <id...>` | name, type, zones, coordinates, opening spell, quests, contents with rates |
| `wh item <id...>` | name, quality, item level, required level, class / subclass, icon, tooltip text, dropped by (count / outof / rate), contained in, sold by, quest relations |
| `wh ids <kind> [--state s1,s2]` | ids of the valid pages of a kind (or of the pages in the given states) |
| `wh import [<downloads>] [--dry-run] [--changes]` | imports crawler downloads (below) |
| `wh todo --kind <k[,k]> (--ids <ids\|file\|-> \| --missing-from <json\|->) [--stale-days N] [--retry-not-found] [--format crawler]` | ids that still need a crawl: `missing`, `captcha`, `rate_limited`, `http_<n>`, `no_data`, `unreadable`, or `stale` (older than N days); 404 pages count as done unless `--retry-not-found` |

Ids: numbers, comma lists, a file with numbers or a JSON list, or `-` for stdin. `--missing-from` takes a JSON list
of ids, of `[kind, id]` pairs, of `{id, kind}` records, or a whole forever_data envelope, so another command's output
can be piped in.

Every record has `found`, `page_state`, `page_time` (UTC time of the stored page), `confidence` (`high`: no warnings;
`medium`: something is missing on the page, e.g. Wowhead has no quest ender; `low`: the core `g_*` record is
missing) and `warnings`. An id without a valid page comes back as `{id, found: false, page_state}`. Every record also
has `forever`: `listed` (the page exists on wowhead.com/forever with game data), `added_in_patch` and
`added_in_label` (e.g. `1.13.2.30406` / `Classic`), `env_change` (Wowhead's diff against Classic: `status` new /
updated / unchanged, `labels`, `lines`) and `new_in_forever` (`env_change.status` is `new` or the infobox says "New in
Forever"; a 1.60.1 patch date alone is not enough, Wowhead re-dated some unchanged Classic records).

Quest record fields: `name`, `name_en` (German pages name the English title), `level`, `req_level`, `side`
(`alliance` / `horde` / `both` / `none`) and `side_id`, `race_mask`, `class_mask`, `races` and `classes` (ids from
the infobox), `category` / `category2` (zone id or negative quest sort) and `zone_id`, `type`, `sharable`,
`repeatable`, `daily`, `difficulty_levels`, `start` and `end` (`[{kind: npc|object|item, id}]`), `series`
(`[{step, ids, current}]`), `prev`, `next`, `objectives` (`[{type: kill|kill_group|collect|object|spell|...,
kind, id, name, count, provided, text, members}]`; `kill_group` = Wowhead's "any of these npcs" row with its
`members`), `provided_items`, `texts` (`objective`, `description`, `progress`, `completion`; `<br>` becomes a newline,
Wowhead's placeholders stay as written: `<name>`, `<class>`, `<race>`, German `<Name>`, `<Klasse>`, `<Volk>`,
gender `<a/b>`), `rewards` (`xp`, `money` in copper, `items` and `choice_items` `[{id, count}]`, `currencies`,
`spells`, `reputation` `[{faction_id, value}]`, `scaling`), `map_points` (start / end / objective points with
coordinates), `infobox` (the Quick Facts lines as text), and `de` (`name`, `texts`, `objectives`, `page_time`,
`warnings` of the German page). Reward items, choice items and reputation are read from the `g_quests` record and
cross-checked against the reward html; a mismatch is a warning.

Drop rates: `rate = count / outof * 100`, `outof` from the row, its mode 0 or the list's `_totalCount`; `rate` is
`null` where Wowhead has no count (`count: -1`). AGENTS.md section 3 says when such a rate may be used (at least 50
samples, two independent Forever sources).

Example:

```
$ python3 -I tools/forever_data/forever_data.py wh quest 88807 --de --text
88807 Slay the Spitelash  level=48  req_level=45  side=alliance  confidence=high
$ python3 -I tools/forever_data/forever_data.py wh npc 5840 | jq -c '.data[0].loot.drops[2]'
{"count": 76, "item_id": 1645, "kind": "item", "name": "Moonberry Juice", "outof": 3045, "quality": 1, "rate": 2.496, "stack": [1, 1]}
```

### Python API

```python
import wowhead_source
wh = wowhead_source.load(raw_dir=None, cache_dir=None)  # default: ~/forever-data/wowhead/raw, no index cache
wh.quest(id, de=False)  # -> dict | None
wh.npc(id); wh.object(id); wh.item(id)                  # -> dict | None (falls back to a page in another language)
wh.ids(kind, states=('ok',))                            # -> [int]
wh.state(kind, id)                                      # -> 'ok' | 'not_found' | 'captcha' | ... | 'missing'
wh.page(kind, id)                                       # -> {'status', 'html', 'mtime'} | None
wh.status(parse=False)                                  # -> what `wh status` prints
wh.sources()                                            # -> {'wowhead': {raw, pages{kind: n}, newest_page}}
```

The parsers alone (html string in, dict out): `wowhead_pages.parse(kind, id, html)`, `parse_quest`, `parse_npc`,
`parse_object`, `parse_item`, and `wowhead_pages.classify(kind, id, status, html)`.

### Crawling (a person does this)

1. Build the todo: `forever_data.py wh todo --kind quest,quest_de --ids <file> --format crawler > todo.json`
   (or `--missing-from` with the output of a check, `--stale-days 30` to refresh old pages).
2. In a normal browser, open `https://www.wowhead.com/forever`, open the developer console and paste
   `wowhead_crawler.js`. Then `WHF.load(<contents of todo.json>)` and `WHF.start()`. `WHF.status()` shows progress,
   `WHF.stop()` stops after the current page. Pasting the file again does not reset the todo; it lives in the tab's
   `localStorage` (`whf3_todo`) and survives reloads. `WHF.load(pairs, {replace: true})` replaces it.
3. The crawler fetches one page every 7-10 s with the tab's cookies, and saves a download (`whf3_<time>.jsonl.gz`)
   every 10 pages. After 100 good pages in a row it gets 10 % faster, never below 7 s.
4. **CAPTCHA**: when Wowhead asks for "Human Verification", the crawler saves its batch, tries to open the page in a
   second window (`whcap`) and shows a red banner with the full, clickable CAPTCHA URL (the same URL is logged in the
   console and returned by `WHF.status().captcha` = `{since, url}`). The popup may open as a hidden tab, so: **open
   this URL in any tab of the same browser and solve it there; cookies are shared, the crawler resumes within 30 s.**
   Agents and scripts never solve or bypass a CAPTCHA (AGENTS.md).
5. **Rate limit** (HTTP 403 / 429 / 202): the crawler saves, shows an orange banner, pauses 10 minutes and continues
   1.5 times slower (at most 25 s between pages).
6. Import: `forever_data.py wh import` (default downloads folder: env `WH_DOWNLOADS`, else
   `~/.t3/userdata/server-browser/downloads`, searched recursively; gzip or plain JSONL). First try `--dry-run`.
   Import takes the newest good copy of each page, writes atomically (temp file + rename) with the download's time,
   never stores CAPTCHA or rate-limit pages, never replaces a good page by a 404 or by an older copy, and is
   idempotent. It reports `new`, `updated`, `unchanged` and `skipped` (with reasons).

Wowhead data is user-recorded (comments, drop counts, coordinates). Use it under AGENTS.md section 3: two independent
Forever sources must agree, and Classic-labelled values are not Forever evidence.

Tests: `python3 -I tools/forever_data/test_wowhead.py` (hand-made fixtures, no network).

## qdb and wcdb: lookup-only sources

QuestieDB Forever (`qdb`) and WarcraftDB Forever (`wcdb`) are **lookup and comparison sources only**: they help to look
an entity up and to confirm or question a value. Their values are **never copied into SQL** and never change a
`check` verdict or the `actionable` flag. Every record and every `sources` entry carries `"use": "lookup"`.

| | QuestieDB Forever (`qdb`) | WarcraftDB Forever (`wcdb`) |
|---|---|---|
| Where | github.com/Questie/QuestieDB, files of one pinned commit (raw.githubusercontent.com) | forever.warcraftdb.com JSON API |
| Licence | mixed: the Questie team accepts copies under GPL-3.0, not every contributor agreed (GitHub: NOASSERTION) | none stated |
| Use | lookup / cross-check | lookup / cross-check, small fetches only, never bulk |
| Network | `qdb update` only | `wcdb fetch` only: 1 request / 3 s, generic User-Agent, at most 25 ids per run, the run stops on a reply that is not JSON (bot check, CAPTCHA: never bypassed) |
| Store | `--qdb-dir` (env `QDB_DIR`, default `~/forever-data/questiedb/<commit>/`), parsed once into `<cache>/qdb/` | `--wcdb-raw` (env `WCDB_RAW`, default `~/forever-data/warcraftdb/raw/<kind>/<id>[.<tab>].json`) |

### qdb

The QuestieDB files are Lua modules. They are parsed as data (lualite plus field keys like `[questKeys.name]` and enum
symbols like `raceIDs.HUMAN + raceIDs.GNOME`, resolved from the parsed enum files). Nothing is executed. Every value
keeps its layer:

| Layer | Files | `source` | Forever evidence |
|---|---|---|---|
| `trace` | `src/corrections/Forever/traces/forever{Quest,Npc,Object}Traces.lua` (aggregated player traces in Forever) | `questie_trace` | yes |
| `relations` | `traces/foreverQuestRelationTraces.lua` (code lines only) | `questie_trace` | yes |
| `generated` | `src/corrections/Forever/generated/foreverBase*.lua` (generated from Wowhead Forever) | `questie_generated` | no, `derived_from: wowhead` |
| `de` | `l10n/Forever/traces/lookup*/deDE.lua` (German names / objective texts seen in traces) | `questie_trace` | yes |
| legacy | the converted Classic baseline | not downloaded, ignored | no |

`_add` trace values (`startedBy_add`, ...) add to the base and are partial lists (`op: add`).

| Command | Output (`data`) |
|---|---|
| `qdb update [--latest] [--force]` | downloads the pinned commit (or the newest master with `--latest`) |
| `qdb status` | commit, files, record counts per layer, German counts, licence |
| `qdb quest\|npc\|object <ids>` | records: fields per layer with provenance, `de` names / objectives |
| `qdb ids <kind> [--layer any\|trace\|relations\|generated\|de]` | ids of one kind |

### wcdb

`wcdb fetch <kind> <ids>` stores the node reply and, for NPCs / objects, the starts / ends / objective-of quest tabs
(`--no-tabs` skips them, `--force` fetches again). `wcdb quest|npc|object <ids> [--raw]` and `wcdb status` read the
store only and never go online. A normalised record has `name, subname, level, min_level, side, friendly_to,
objectives, xp, money, reward_items, starts_quests, ends_quests` where the site has them (quest nodes have no
starts / ends).

### Independence and how `check` uses them

AGENTS.md wants two independent Forever sources. The groups are:

- `foreverdb`: ForeverDB values that are not tagged questie / att;
- `questie`: ForeverDB values tagged questie / att (ForeverDB imports Questie) **plus** the qdb trace and relations
  layers: one source;
- `wowhead`: Wowhead **plus** the qdb generated layer (generated from Wowhead): one source;
- `warcraftdb`: wcdb;
- `client`: the client DB2.

`check` adds the lookups to every finding (`--no-lookup` switches them off; `--qdb-dir`, `--wcdb-raw` as above):

| Key | Meaning |
|---|---|
| `questiedb`, `questiedb_layer` | the qdb value of that field and its layer (`trace` or `generated`) |
| `warcraftdb` | the wcdb value |
| `confirmed_value` | `sources` (the value the primary sources have, for ours_differs / missing_in_ours / de_*) or `ours` (otherwise) |
| `confirmed_by` | independence groups whose value equals that target (primary sources and lookups) |
| `lookup_confirmed` | number of groups that only the lookups add to `confirmed_by` |
| `lookup_differs` | lookups with another value than the target |
| `lookup_match_ours` | lookups whose value equals ours |

Partial fields (starts, ends, objectives, NPC quests, vendor items, zones) match when one list contains the other;
xp / money use the check tolerance; German texts the German normalisation. `summary.<kind>.lookup` =
`{missing_entities, missing_lookup_confirmed, findings_lookup_confirmed, change_findings_lookup_confirmed,
findings_lookup_differs}`: e.g. how many quests ours lacks that qdb / wcdb confirm in addition. `check gaps` adds
`questiedb_trace_ids`, `questiedb_only_missing` (ids only qdb traces know and ours lacks, a lead, max. 200 listed)
and `warcraftdb_records` to its `counts` entity. Not compared: qdb zones (AreaTable ids vs. uiMaps), qdb items.

### check sources: one entity from all sources

`check sources quest|npc|object <id> [--records]` prints one entity side by side: ours, ForeverDB, Wowhead, client
(also split into `client_db2` and `client_hotfix`), QuestieDB (with layer), WarcraftDB, `confirmed_by` and the verdict per field, plus lookup-only rows for fields that
only qdb / wcdb have (e.g. `de:name`). `--records` adds the raw source records. This is the first command to run when
an agent needs to know what is known about one id.

    ./trinity-cli data check sources quest 97185 --text

Tests: `python3 -I tools/forever_data/test_questiedb.py` (parser, store, wcdb normalising; fixtures, no network).

## check

`check` compares the two sources with the core: the world and hotfixes databases named by a `worldserver.conf`
and the client DB2 files of its `DataDir`. **It only reads**: the databases through `ReadOnlyMySQL` of
[`tools/variant_matrix/collectors.py`](../variant_matrix/collectors.py) (SELECT / SHOW in a `READ ONLY`
session), the client with `tools/client_diff/wdc5.py`. It never writes to a database and never contacts a website.

Config: `--conf` (env `WORLDSERVER_CONF`, else `$INSTALL_DIR/etc/worldserver.conf`, else
`~/forever-test/etc/worldserver.conf`). `--no-db` / `--no-client` skip a part; what cannot be compared then gets the
verdict `no_data`.

### Commands

| Command | What is compared |
|---|---|
| `check quest <ids> \| --all` | exists, title, level, min_level, side, classes, starts, ends, objectives, objective_counts, reward_items, reward_choice, xp, money, prev, next |
| `check npc <ids> \| --all` | exists, name, subname, level, classification, faction, zones, spawn_coords, vendor_items, starts_quests, ends_quests |
| `check loot <ids> [--by npc\|item] \| --all` | per (NPC, item): our drop chance against measured rates (`field` = `item:<id>`) |
| `check texts-de <ids> \| --all` | German quest texts (`de:title`, `de:objective`, `de:description`, `de:progress`, `de:completion`) and per-objective texts (`de:objectives:<StorageIndex>`, `quest_objectives_locale`) |
| `check gaps [--kind quest,npc,object,item]` | ids ForeverDB (Forever evidence) or Wowhead know and ours lacks, plus a `counts` entity per kind |
| `check show <kind> [ids]` | prints a result saved with `--save`; warns when it is older than `--max-age` hours (default 24) |

`--all`: quest / npc = every id ForeverDB has Forever evidence for plus every crawled Wowhead page; loot = every NPC
(or item) with Forever-measured ForeverDB loot or a Wowhead page; texts-de = every crawled `quest_de` page plus
every quest without one that lacks a German objective text (active in `quest_template_classic_level`, not disabled (`disables` sourceType 1), with a creature or gameobject
quest starter; only its `de:objectives:*` fields are checked; option `objective_gap_quests_without_page`).
Filters (all commands): `--only-verdict v1,v2`, `--field <prefix>` (e.g. `de:`, `item:`, `xp`), `--actionable`.
`--save` writes the complete, unfiltered result to `<cache>/check/<kind>.json` (atomic) in addition to the output.

    ./trinity-cli data check quest 97185 --text
    ./trinity-cli data check quest --all --save --only-verdict missing_in_ours,ours_differs --actionable --jsonl
    ./trinity-cli data check loot 18956 --by item --text
    ./trinity-cli data check show npc --field vendor_items --actionable --text

### Output

`data` = `{summary, entities, options, timing}` (`check show` adds `saved`, `saved_generated`, `age_hours`; a filtered
run adds `summary_shown`):

- `summary` = `{<kind>: {entities: {<verdict>: n}, findings: {<verdict>: n}, lookup: {...}}}`, always over the
  unfiltered result;
- `entities` = `[{kind, id, name, verdict, status_suggestion, findings: [...]}]`; the entity verdict is its most
  important finding verdict (change verdicts first, then sources_disagree, only_in_ours, low_samples, single_source,
  agree, no_data);
- a finding = `{kind, id, name, field, verdict, ours, foreverdb, wowhead, client, client_db2, client_hotfix, evidence,
  status_suggestion, actionable, note}` plus the lookup keys `questiedb, questiedb_layer, warcraftdb, confirmed_by, confirmed_value,
  lookup_confirmed, lookup_differs, lookup_match_ours` (see [qdb and wcdb](#qdb-and-wcdb-lookup-only-sources)). `ours` / `foreverdb` / `wowhead` / `client` are the compared values (`null` = that side has
  none); `client` is the client after the hotfixes, `client_db2` the client DB2 alone and `client_hotfix` the
  hotfixes database alone, so a reader can show both layers apart (`null` = that layer has no value or was not read),
  `evidence` the source labels that had a value, `note` says how a value was mapped and why the verdict is
  what it is. Loot findings add `item` and `suggested_chance` (pooled rate of the measurements, percent);
- `--jsonl` prints one finding per line; `--text` a short form (no_data findings are counted, not printed).

The saved file is a complete envelope `{tool, schema, command, generated, sources{foreverdb, wowhead, core{conf,
world_db, hotfixes_db, data_dir, commit, branch}}, data{summary, entities, options, timing}, warnings}`; later tools
(e.g. the variant matrix) can read it instead of running the checks again.

### Verdicts

| Verdict | Meaning | `status_suggestion` |
|---|---|---|
| `agree` | ours equals two sources, or the client | confirmed |
| `single_source` | ours equals the only source that has a value | determined |
| `ours_differs` | the sources agree, ours has another value | missing |
| `missing_in_ours` | the sources have a value, ours none | missing |
| `sources_disagree` | the sources contradict each other (the note says which one ours matches) | unknown |
| `only_in_ours` | ours has it, no source knows it | unknown |
| `no_data` | nothing to compare, or not mappable (the note says why) | na |
| `ours_outside_interval` | loot: our chance lies outside the 99 % interval of a measurement with n >= 50 | missing |
| `low_samples` | loot: no measurement with n >= 50, never judged | na |
| `de_missing_in_ours` / `de_differs` | German text missing in ours / different from de.wowhead | missing |
| `de_no_source` | ours has a German text, there is no German source | na |
| `de_objective_missing_in_ours` / `de_objective_differs` | German quest objective text missing in ours / different from de.wowhead | missing |
| `de_objective_no_source` | ours lacks the German objective text and there is no usable source (no page, or not mappable; the note says why); never actionable | missing |

`actionable` is the AGENTS.md evidence bar: a change verdict backed by two independent sources (ForeverDB and
Wowhead) or by the client. German texts: de.wowhead or the client is enough (AGENTS.md section 3). Loot: both sources
have n >= 50, their intervals overlap, and ours lies outside both. Everything else is a lead for a person, not a
reason to change the core.

### Mappings (how a value is turned into a comparable one)

- **Sources**: ForeverDB values only when tagged `forever_evidence` (Classic / CMaNGOS values are ignored); Wowhead
  only for pages listed on wowhead.com/forever. ForeverDB quest level `0` = unknown. The Wowhead English title is
  used only from an English page (German fallback pages carry the German title).
- **Quest exists**: ours = a `quest_template_classic_level` row (the quests Forever uses). The client `QuestV2`
  and the hotfixes `quest_v2` (rows with `VerifiedBuild > 0`) only add a note (the client ships unused quests too;
  80 records are encrypted); `client_db2` / `client_hotfix` say which of them has the record, `client` either.
- **Side**: race masks keep the 8 Classic races and the side bits: alliance = races 1, 3, 4, 7 (mask 77) or bit 32,
  horde = races 2, 5, 6, 8 (mask 178) or bit 33; 0 / -1 / both sides = `both`; a mask without these bits is
  unmappable (`no_data`). Ours without a race restriction (`both`) against a one-side source gets a note.
- **Classes**: the Classic class bits (mask 1503); 0, -1 and all Classic classes = `all`.
- **Starts / ends / objectives**: `n<npc>`, `o<object>`, `i<item>` (item starters from client ItemSparse
  `StartQuestID`, overridden by `hotfixes.item_sparse`); objectives are quest_objectives types 0 (monster), 1 (item),
  2 (gameobject). ForeverDB lists are what players saw: a ForeverDB list that is a subset matches.
- **XP**: ours = `ceil(QuestXP[level].Difficulty[RewardXPDifficulty + 1] * RewardXPMultiplier)` of the client; level
  from `quest_template_classic_level`. Tolerance 2 % or 10 xp. ForeverDB xp is the xp players saw: when it is
  `floor(ours * 1.03)` (+-1, ~450 quests) it counts as ours (note).
- **Money**: ours = `max(quest_classic_money.RewardMoney, 0)` as in `Quest::MoneyValue` (a negative value is a cost,
  named in the note; `RewardMoneyMaxLevel` is named in the note, not compared). No row: the core pays
  `QuestMoneyReward[level].Difficulty[RewardMoneyDifficulty]`, which is not computed here: `no_data` with a note.
  A source value 0 = no value. Tolerance 1 % or 1 copper.
- **PTR marking**: a quest title / NPC name of ours ending in ` (PTR)` (AGENTS.md: PTR-only content is marked) that
  matches the sources without that suffix is `agree`/`single_source` with the note "PTR marking in ours".
- **Prev / next**: `quest_template_addon` PrevQuestID / NextQuestID plus the reverse links and `RewardNextQuest`.
- **NPC classification**: ours `creature_template.Classification` (0 normal, 1 elite, 2 rare elite, 3 boss, 4 rare),
  Wowhead `classification_id`, ForeverDB `rank` (same numbers). Level: the `creature_classic_level` range.
- **Faction**: ours FactionTemplate -> Faction (client `FactionTemplate.db2`), compared with Wowhead `faction.id`.
- **Zones**: each spawn -> its zone / dungeon uiMap (client `UiMapAssignment` + `UiMap`, Type 3 / 4, System 0), like
  `DB2Manager::GetUiMapPosition`: the assignment of the spawn's area or parent zone (area from the extracted
  `maps/*.map` files of `DataDir`) first, else the smallest region that holds it; compared with Wowhead `locations[].ui_map_id` and ForeverDB spot
  maps. Zone lists match when one contains the other (assignment rectangles overlap at zone borders).
- **Spawn coords**: share of Wowhead points with one of our spawns within 3 map-% on the same uiMap; >= 0.6 matches.
  Wowhead points are sightings, so their number is not compared with our spawn count.
- **Vendor items**: `npc_vendor` (type 1 = items) against ForeverDB vendor items (a subset matches) and Wowhead
  `sells`.
- **NPC quests**: `creature_queststarter` / `creature_questender`, only quests active in ours.
- **Loot chance model** (ours, percent per kill): `creature_template_difficulty` DifficultyID 0 `LootID` ->
  `creature_loot_template`; a plain row = its Chance; rows of a group (GroupId > 0) with Chance 0 share the rest of
  their group equally; a reference row (ItemType 1) multiplies the chances inside `reference_loot_template` by its
  Chance, `MaxCount` rolls give `1 - (1 - p)^MaxCount`; several rows of the same item combine as independent rolls.
  `QuestRequired` items get a note (the sources count only looters that had the quest). Pickpocketing and skinning
  loot is not part of the model; an item missing in our creature loot that ours has as pickpocketing / skinning loot
  gets a note (Wowhead's drop counts can include it) and is not actionable.
- **Loot measurements**: ForeverDB loot rows with source `forever` and a sample count (`k = rate * n`), Wowhead
  `count` of `outof` (rows with `count -1` have no measurement); per source the largest measurement counts. Only
  pairs a source measured are listed; a missing Wowhead row is not a 0-drop measurement. The 99 % interval is the
  Wilson score interval (z = 2.5758). Items Wowhead lists without counts on other NPCs that ours has them on (e.g.
  Miniaturization Residue 18956: ours on the Zapped giants 14603-14640, Wowhead counts it on the normal giants) get a
  "transformed NPC?" note and are not actionable. Chances through reference tables get a note: a change there moves
  every NPC that uses the reference.
- **German texts**: ours `quest_template_locale` (LogTitle, LogDescription, QuestDescription),
  `quest_request_items_locale.CompletionText`, `quest_offer_reward_locale.RewardText` (locale deDE); de.wowhead
  `de.name` (on a German fallback page the page title) and `de.texts`. Both sides are normalised: `$N` / `<Name>`,
  `$C` / `<Klasse>`, `$R` / `<Volk>`, `$B` / line breaks, `$gm:f;` / `<m/f>` become the same tokens, white space is
  collapsed; a difference only in white space is no difference (note). Case and punctuation count. Wowhead's "Diese
  Quest ist nicht mehr im Spiel verfügbar" and texts equal to the English page are no German source. Quests not active
  in ours are `no_data`; placeholder titles (`<NYI>`, `<TXT>`, `UNUSED`, `REUSE`, ...) are not actionable.
- **German objective texts** (`de:objectives:<StorageIndex>`): ours `quest_objectives_locale.Description` (deDE) of
  every `quest_objectives` row with a non-empty English Description, in StorageIndex order; de.wowhead the objective
  rows of the German page. Conservative mapping: the page must list exactly as many rows as ours has such objectives
  (de.wowhead adds rows of its own, e.g. quest 97951 "Suche nach dem Jägerlager"), otherwise the whole page is
  unmappable; a row that links an NPC / item / object must link our ObjectID of the matching type. The trailing
  ` (N)` count and `(Bereitgestellt)` are dropped. A row that is only the link and shows the linked thing's German name
  (quest 90702 "Object recovered" -> "Ring des gefallenen Soldaten") is used only when our English Description is
  that thing's English name. A row equal to the English text (also `[English]`) is no German source. Findings carry
  `objective_id`, `storage_index` and `en`. Derived suggestion: when ours lacks the German text and the same English
  text has exactly one distinct German text elsewhere in ours, the finding gets `suggested_de` and a note that this is a
  derived source (ours, not de.wowhead); it never makes a finding actionable. With several German texts the note says
  "no suggestion".
- **Gaps**: ours = `quest_template_classic_level`, `creature_template`, `gameobject_template`, client ItemSparse plus
  `hotfixes.item_sparse` (63 ItemSparse records are encrypted: absence is not proof). Wowhead ids are the crawled
  pages only.

### Known limits (false positives to expect)

- Wowhead points, drop counts and quest givers mix in data from older Forever builds; the page time is in the record.
- ForeverDB lists are what players recorded: missing entries are no evidence (handled as subsets).
- World drops from reference tables are mostly lower in ours than in Wowhead's counts; one source only, never
  actionable, the note marks them.
- `check loot` per NPC reads Wowhead's NPC drop list; item pages can list more NPCs (`--by item`).

Tests: `python3 -I tools/forever_data/test_check.py` (pure functions and a `--no-db --no-client` CLI run, no data).

### Verification stub

`--verification-stub` (on a check run and on `check show <kind>`) prints suggested entries for
`doc/matrix/verification.yaml`, one per entity with actionable findings (after the filters; non-actionable findings
are left out). It only prints; it never writes the file.

    ./trinity-cli data check show quest 78143 --actionable --verification-stub --text

Default output is the envelope with `data = {yaml, entries, findings, target, kind, checked}` (`yaml` is the text);
`--text` prints the YAML only, `--jsonl` one `{id, kind, entity, findings}` per entity. An entry looks like this:

    fdata.quest.78143:
      title: "Quest 78143 Secrets of the Dreamers"
      area: Forever-Daten
      forever:
        status: unknown   # after the in-game test: confirmed | missing
        source: "ForeverDB.net (Data from ForeverDB.net, build 1.60.1.71139) + Wowhead Forever (check quest, 2026-11-28): exists missing_in_ours"
        evidence:
          - "./trinity-cli data check quest 78143 --text"
          - "https://www.wowhead.com/forever/quest=78143"
        note: "exists (missing_in_ours): ours false; foreverdb true; wowhead true; client true"
        # ingame: {date: 2026-11-28, by: , result: ok}

- Ids: `fdata.<kind>.<id>` (loot: the NPC id, texts-de: the quest id), gaps `fdata.gaps.<entity kind>.<id>`. The
  variant matrix uses the same ids, so a pasted entry marks the finding as verified there.
- The header comments name what was compared (check time, core commit and world DB, ForeverDB version and build, newest
  Wowhead page); `source` cites the sources with the ForeverDB credit.
- Paste an entry only after the in-game test (clear the client cache first). Then set `status` (`confirmed` when ours
  matches the sources, `missing` when it still differs) and fill `ingame`. While the status is `unknown`, the matrix
  shows the row as "ungeprüft".
- `verification.yaml` ends with `{}` while it has no entries: replace that line with the first entry.

### Variant matrix

`tools/variant_matrix` shows the saved files (`<cache>/check/<kind>.json`, written by `--save`) in its area
"Forever-Daten": per kind the entity verdicts, actionable findings, file age and a top list of actionable findings
with the `check <kind> <id>` command. It only reads the files (no check run, no network) and warns when one is older
than 7 days or missing. To refresh: `./trinity-cli data check <kind> --all --save` (gaps without `--all`), then rerun
the matrix. Options and details: [tools/variant_matrix/README.md](../variant_matrix/README.md).

## trinity-cli

`./trinity-cli data <group> <command> ...` runs `python3 -I tools/forever_data/forever_data.py` with the same
arguments. When `WORLDSERVER_CONF` is not set and `$INSTALL_DIR/etc/worldserver.conf` exists, `check` uses it.
`data` is read only and, unlike the other commands, does not store environment settings in `.trinity-cli.conf`.

    ./trinity-cli data schema list --text
    INSTALL_DIR=/home/claude/forever-test ./trinity-cli data check quest 97185 --text
    ./trinity-cli data fdb quest 97185 --text
    ./trinity-cli data wh status
    ./trinity-cli data qdb status --text
    ./trinity-cli data qdb quest 97185 --text
    ./trinity-cli data wcdb fetch npc 217300 217305      # online: 1 request / 3 s, at most 25 ids
    ./trinity-cli data wcdb npc 217300 --text            # the stored record, never goes online
    ./trinity-cli data check sources quest 97185 --text

## For agents

- `schema list` (or `schema list --text`) names every command, its options and the shape of its `data`. Read it
  instead of guessing; the envelope fields `sources` and `warnings` say what was read and what is missing.
- Parse the JSON envelope; use `--jsonl` for long lists (one finding or record per line, e.g. piped into a filter).
  `--text` is for people.
- Only `actionable` findings meet the AGENTS.md evidence bar. Everything else is a lead: report it, don't change the
  core for it.
- Typical flows:
  - status of the sources first: `fdb status`, `wh status`;
  - one id: `check sources <kind> <id> --text` (every source side by side), `check quest <id> --text`, then the raw
    source records `fdb quest <id>` / `wh quest <id>` / `qdb quest <id>` / `wcdb quest <id>`;
  - qdb / wcdb are lookup only: `confirmed_by` and `lookup_confirmed` make a lead stronger or weaker, they never make
    a finding actionable and their values never go into SQL;
  - a sweep: `check quest --all --save` once (takes minutes), then filter the saved result repeatedly with
    `check show quest --actionable --jsonl` or `--only-verdict missing_in_ours --field starts`;
  - what ours lacks: `check gaps --save`, then `check show gaps --actionable`;
  - after a fix and the in-game test: `check <kind> <id>` again, then `--verification-stub --text` and paste the
    entry into `doc/matrix/verification.yaml` with the status the test gave.
- Read only: never write a database from these results; changes go through `sql/custom` as AGENTS.md says.
