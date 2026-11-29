# Client build diff

Reruns the "what did the new client change, and what does our server miss or hold differently" check whenever a client
build lands or a hotfix/world import changes our data.

## Inputs

- `--old`, `--new`: folders of `.db2` files. On the PC that is `server\data\dbc\enUS` after `mapextractor` (copy the old
  folder away before extracting the new build). The old folder may hold only some tables; the rest are listed as
  "not compared".
- `--hotfixes`, `--world`: mysqldump files of our databases (`backups\<commit>\hotfixes.sql.gz` and `world.sql.gz`).
- `--pending-sql` (optional): SQL files or patches queued for the next build, so the classic_spell_info durations they
  already clear are not reported again.

Field names and layouts come from `src/server/game/DataStores/DB2Metadata.h` and `DB2LoadInfo.h`, so a table reads
the way the worldserver reads it. A layout hash that does not match the source shows up in the report's table list.

## Run

    python3 -I tools/client_diff/client_diff.py --repo . \
        --old dbc-70450 --new dbc-70532 --old-label 70450 --new-label 70532 \
        --hotfixes hotfixes.sql.gz --world world.sql.gz \
        --pending-sql path/to/queued/sql --out client-diff-70532

Writes `report.html` (one page, grouped into missing / different / new and unused / changed in the client),
`report.json` and one TSV per list. A full run takes about a minute.

## What it checks

- Client build to build: ItemSparse (item level, required level, stats as the server computes them), item sets, spell
  rows (name, misc, effects, aura options, categories, class options, and cooldowns/levels/power when both builds have
  them), talent definitions, encrypted (hidden) record counts.
- Hotfix rows against the new client record: same, different, hotfix-only, and rows not listed in `hotfix_data`.
- `classic_spell_info` (cast, cooldown, duration, range) and `classic_spell_cost` against the client, and
  `classic_spell_value` rows sitting on effects the new build changed.
- Loot, vendor and quest reward rows that point at items the server cannot build (no ItemSparse record, no hotfix).
- Client quests with no spawned giver, trainer spells the game lacks or offers at another level, class spells the
  client marks as trainer-learned that nothing teaches, spawned NPCs with no client model, new spells and items nothing
  hands out.

## DBCache.bin (Blizzard's hotfix pushes)

`dbcache.py` reads the `_forever_/Cache/ADB/<locale>/DBCache.bin` of a client that logged in on the official servers
(format XFTH 9, see the module docstring), decodes every record with our own DB2 metadata and compares it with the
client DB2 file of the same locale and with a dump of our hotfixes database. It only parses the file: run it with
`python3 -I`.

    python3 -I tools/client_diff/dbcache.py summary  --repo . --cache DBCache.bin
    python3 -I tools/client_diff/dbcache.py show     --repo . --cache DBCache.bin --table SpellName --rid 408258 \
        --db2 <client>/dbc/deDE --hotfixes hotfixes.sql.gz
    python3 -I tools/client_diff/dbcache.py classify --repo . --cache DBCache.bin --db2 <client>/dbc/deDE \
        --hotfixes hotfixes.sql.gz --out dbcache-out --skip-push 114344

`classify` writes `records.jsonl` (one line per record, newest entry: decoded fields, client row diff, our row, our
`hotfix_data`/`hotfix_blob` entries, the `sql/custom/hotfixes` files that write the record, split into Blizzard imports
and deliberate Forever rows) and `summary.json` (counts per table and class, entry ordering check). Classes:

- `skip_same_as_client`, `skip_removed_absent` (status 2 for a record the client lacks), `skip_notfound_reply`
  (status 3 for a record the client lacks: a "not found" reply), `skip_notpublic` (status 4);
- `cand_new` (client lacks the record), `cand_changed` (differs from the client), `cand_remove` / `cand_remove_s1`
  (status 2 for a record the client or our DB has), `cand_restore_client` (Blizzard sends the client record, our row
  differs), each with `conflict` = `identical` / `custom` (a deliberate Forever row) / `older`;
- `st3_client_ships`: status 3 for a record the client ships. Never send status 3 for these without a proven reason
  (see AGENTS.md); `st3_s1_has`: status 3 for a record only our DB has;
- `decode_error` (our meta does not match the client file, e.g. LightData, Locale, UiModelSceneActor in 71139: every
  table whose layout hash differs from the source), `no_meta`, `unknown_table`: the raw record is kept as `data_hex`
  (client-only tables can take it as a `hotfix_blob`). Whether the client has such a record, and whether it is the
  same (`raw_client`), comes from the client file's own layout (`wdc5.read_raw`, string fields included), not from
  our meta.

Strings in the cache are in the cache's locale only, and Blizzard sometimes pushes untranslated English text into a
deDE cache. A `hotfix_blob` is per locale: a deDE blob reaches only deDE clients.
