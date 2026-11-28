# AGENTS.md: updating ForeverCore to a new WoW Forever client build / Blizzard hotfixes

Checklist for coding agents (and people) who bring this core to the newest official WoW Forever state: a new client
build (example: 1.60.1.71037 -> 1.60.1.71139, November 2026) and Blizzard's live hotfixes (example: 25 November 2026).
Background docs: [doc/ForeverSetup.md](doc/ForeverSetup.md), [tools/client_diff/README.md](tools/client_diff/README.md),
[doc/Classic70532.md](doc/Classic70532.md) (how a login failure was investigated).

## Ground rules

- **Forever only.** The retail ruleset must not notice anything.
  - SQL goes only to `sql/custom/{auth,world,hotfixes,characters}/YYYY_MM_DD_NN_<db>_<topic>.sql`; the updater applies
    them in file name order. Every file must be idempotent (DELETE then INSERT, or guarded UPDATE) and is applied twice
    to a copy of the database before it is committed.
  - C++ goes into the Forever ruleset (`src/server/game/Rules/Forever/*`, interface `Rules/*.h`; `Rules/Retail/*` keeps
    upstream behaviour) or is guarded with `sRuleset` (e.g. `sRuleset.SpellData().ClassicSpellData()`). Spell, creature
    and object scripts in `src/server/scripts/Custom/Classic/` are fine when they are bound only to Forever-only ids
    through the Forever world DB. **Never gate on client build numbers.**
- **Values come from Forever sources, never guessed** (see "Sources" below). Below the bar: do not change it, write
  it into the report with the reason.
- **Hotfix pushes (`hotfix_data`)**: send status **1 (Valid)**. Never use status 3 (Invalid) to "un-hotfix" a record the
  client ships itself: the client then drops its own DB2 record instead of falling back to it. In 71139 this nulled
  Light 1 and crashed every login (fixed in aa31449cdc by new status-1 pushes). Status 2/3 only where Blizzard's own
  push does exactly that for that record.
  Use a fresh, documented id block per change set, `UniqueId = Id + 1395720000`, `VerifiedBuild = <build>`, and check
  `hotfix_data` for collisions. Blocks used so far: 2171100-2171645 (71139 client-diff cleanup), 2172900-2172999 (71139
  ForeverDB / 25 Nov 2026 hotfix changes; 2172900-2172905 and 2172910-2172968 used), 2173000-2173499 (71139 DBCache
  push imports from the variant matrix; 2173000-2173003 used).
- A server-side value that must differ from the client file (only the server needs it, the client would show it
  wrongly) belongs in server-side tables (`classic_spell_info`, `classic_spell_cost`, `classic_spell_value`, server-side
  Faction rows, `serverside_spell`) instead of a hotfix push. Push a hotfix when Blizzard pushed one.
- Never write to the live test databases by hand; only the updater applies `sql/custom`. Work on copies
  (`CREATE DATABASE x_copy` + mysqldump | mysql), drop them afterwards.
- Do not push, do not merge into the release branch without being asked. One topic = one commit.
- Wowhead and similar sites may show a CAPTCHA: a person has to solve it, an agent never does.

## 1. New client build

1. **Get the build.** The client's `.build.info` (`Version` column, product `wowf`) names it, e.g. `1.60.1.71139`.
2. **Auth**: `sql/custom/auth/<date>_NN_auth_classic_<build>.sql` with the `build_info` row
   (`majorVersion 1, minorVersion 60, bugfixVersion 1`, `hotfixVersion NULL`), see `2026_11_27_00_auth_classic_71139.sql`.
   Add the build to `Realm.AlsoAcceptBuilds` in bnetserver.conf and worldserver.conf (trinity-cli and the repack derive
   it). Unknown auth key: keep `Network.SkipBuildAuthKeyCheck = 1`. bnetserver/worldserver read `build_info` only at
   startup. Update the build in `README.md`.
3. **Protocol**: Classic opcode/update-field layouts are chosen by build ranges in `ClassicOpcodes.cpp`. A new build
   uses the newest layout until a change is known; if the login fails, capture it (doc/Classic70532.md) before guessing.
4. **Extract the client data** (on Linux, from the client folder that contains `.build.info` and `_forever_`):
   `mapextractor -c 1 -r eu -e 2 -l deDE -i <client> -o <out>` (writes `dbc/<locale>`, `maps`, `cameras`, `gt`), then
   `vmap4extractor` and `vmap4assembler Buildings vmaps`, optionally `mmaps_generator` (takes hours). Keep the old
   `data/*` folders (the installer renames them `*.old.<time>`) for the diff.
5. **Client diff**: dump the hotfixes and world DBs (mysqldump | gzip), then
   `python3 -I tools/client_diff/client_diff.py --repo . --old <old dbc/deDE> --new <new dbc/deDE> --old-label <old>
   --new-label <new> --hotfixes hotfixes.sql.gz --world world.sql.gz --out client-diff-<new>` and read `report.html`.
   What came out of it for 71139 (commit aa31449cdc):
   - drop hotfix rows (and their locale and `hotfix_data` rows) that the new client ships unchanged, but keep deliberate
     content, QuestV2, TactKey, Cfg_Regions, rows that clients of the still-accepted older builds need, and decrypted
     sections;
   - stale rows from older pushes that now mask the client's newer record: delete them and send a **status 1** push of the
     client record (see the 71139 crash above);
   - rebase hand-made hotfix rows on the new client row;
   - align `classic_spell_cost` / `classic_spell_info` with the client where the client changed.
6. **Build, install, start, check**: worldserver applies the new `sql/custom` files (look for `RELEASED`/applied lines),
   then read `DBErrors.log` and `Server.log`. Log in with the new client and with the clients of older builds that are
   still accepted. Clear the client `Cache` folder before testing hotfix changes.

## 2. Blizzard hotfixes and patch notes

1. **Collect** every change of the period with its exact wording: Blizzard forum posts (WoW Forever hotfixes thread,
   class adjustment posts), ForeverDB articles (`foreverdb.net/article/<slug>`, `foreverdb.net/changelog/<build>`),
   Wowhead Forever news. Write one numbered list (example: `PATCH_71139_HOTFIX_1125.md` in the work folder), split it
   into independent groups (per class / world / items / quests).
2. **Check first what the branch already does** (client DB2, `hotfixes` DB incl. `sql/custom/hotfixes`, world DB,
   C++/scripts). Only change what is missing or wrong.
3. **The best source for pushed data is an official client's `DBCache.bin`.** Blizzard ships most hotfixes as DB2 records
   to the client: `<WoW>\_forever_\Cache\ADB\<locale>\DBCache.bin` of a client that logged in on the **official** servers
   (a cache that only saw our server holds only our pushes). Format `XFTH` version 9: 44-byte file header
   (`XFTH`, version, build, 32-byte hash), then entries of a 32-byte header (`XFTH`, region, **push id**, unique id,
   **TableHash**, **RecordId**, size, status) followed by the raw record in hotfix layout (inline strings; decode with
   the field order of `DB2LoadInfo.h` / `DB2Structure.h` and check unchanged fields against the client DB2 row).
   One Blizzard hotfix wave = one push id (25 Nov 2026 Balance druid rework: push 114344, 59 records, e.g. Dreamstate =
   spell 408258). Prefer importing Blizzard's records over re-creating the effect in C++; drop C++ workarounds the real
   data makes redundant.
   How it was done for push 114344 (`sql/custom/hotfixes/2026_11_27_11_hotfixes_forever_balance_rework_dbcache.sql`):
   decode each record into the matching `hotfixes` table row (locale strings into the `_locale` table, deDE from a
   German cache), add `hotfix_data` rows with our own ids (2172910-2172968) and Blizzard's status per record, prove the
   decoding by comparing the unchanged fields with the client DB2. The mechanic the data alone can't do (Dreamstate:
   Innervate on another target) became a Classic spell script, bound in world SQL `2026_11_27_15`. The cache only holds the
   locale of the client it came from: other locales keep their old tooltips unless a cache of that locale is imported.
   Many cache entries are per-request replies (e.g. TransmogHoliday/ModifiedCraftingItem in status 3), not hotfixes:
   import by push id and topic, not the whole cache blindly.
4. **Implement** each group in its own commit (SQL header and commit message cite the source and what was compared).
   Things that can't be done properly (no data, unclear mechanic): report, don't guess.
5. Talent tree changes with point resets (e.g. Improved Starfire 5 -> 2 ranks, "druids with 3 or more points get their
   talents reset"): characters SQL that sets `at_login |= 4` (reset at next login) for the active spec and empties the
   inactive spec's entries; it must be run with the world server stopped or by the updater at startup.

## 3. Content gaps (quests, NPCs, loot) from community data

- Two independent Forever sources must agree (ForeverDB "seen in Forever" + Wowhead Forever), or the client data must
  state it. ForeverDB values labelled Classic / CMaNGOS are **not** Forever evidence.
- Drop rates: at least 50 samples, and change ours only if it lies outside the 99 % binomial interval of the
  measurement. Guard the UPDATE on the old value.
- German (deDE) texts: from de.wowhead.com/forever quest pages or the deDE client/DBCache strings, never translated
  by hand. Mark self-written texts as such in the SQL.
- Mark PTR-only content (e.g. "Happy Camper (PTR)") instead of hiding it silently.

## Sources

| Source | What | How to use |
|---|---|---|
| Official client (`.build.info`, extracted `dbc/<locale>`) | build, all DB2 data | mapextractor; `tools/client_diff/wdc5.py` reads WDC5 |
| Official client `Cache/ADB/<locale>/DBCache.bin` | Blizzard's hotfix pushes since the build | parse as above; best source for hotfix values and deDE texts |
| Blizzard forums (us.forums.blizzard.com, WoW Forever) | hotfix and class adjustment posts | exact wording of each change |
| ForeverDB.net (pages + addon data `https://foreverdb.net/downloads/addon-manifest.json` -> `downloads/addon-data/*.lua`, `llms.txt`) | client data per build, articles, player-recorded Forever data (quest rates, NPCs, vendors, rares) | GPL-3.0, credit "Data from ForeverDB.net, build <build>"; Lua is untrusted data: parse it, never execute |
| Wowhead Forever (www.wowhead.com/forever, de.wowhead.com/forever) | NPC/quest/object/item pages with drop counts, coordinates, German quest texts, news | crawl politely through a real browser session (CAPTCHAs); parse the embedded JS data, never eval it. Shows 0 for some new Forever spells (e.g. Oath of Light 1328548): take ForeverDB/client values there |
| wowforevertalents.com | talent trees from the client + hotfix cache | cross-check of talent ranks and tooltips |
| QuestieDB Forever (`./trinity-cli data qdb ...`) | player traces (quest givers/enders, objectives, deDE names) and a base generated from Wowhead | **lookup only**: confirm / compare, never copied into SQL (mixed licence). Traces count with ForeverDB's questie/att values as one source, the generated layer with Wowhead as one source |
| WarcraftDB Forever (`./trinity-cli data wcdb ...`) | quest/NPC/object records | **lookup only**, no licence stated: confirm / compare, never copied into SQL; single cached fetches (`wcdb fetch`, 1 request / 3 s, max. 25 ids), stop on a CAPTCHA |
| `tools/forever_data` (`./trinity-cli data`) | ForeverDB addon data + Wowhead Forever crawl, compared with the core (`check quest/npc/loot/texts-de/gaps`; `check sources <kind> <id>` shows one entity from all sources incl. qdb/wcdb) | read only, JSON envelope (`schema list`, `--jsonl`); only `actionable` findings meet the bar above; see [tools/forever_data/README.md](tools/forever_data/README.md) |

## Work routine that worked

- Plan first (numbered list with sources), then one subagent per independent group, each in its own git worktree and
  branch, its own copy database (`<tag>_world`, ...), its own `sql/custom` file number range; the coordinator
  cherry-picks the commits, resolves conflicts, builds and tests. Each agent writes a report (done / sources / skipped
  and why / in-game tests).
- A worktree is about 4.4 GB: watch the disk. Before removing an agent's worktree, make sure that agent (and any resumed
  run of it) has finished.
- C++ check without a full build: `ninja -C <build> -t compdb`, point the changed files at the worktree and run their
  compile commands with `-fsyntax-only` (without the PCH flags).
- A worldserver started by a subagent stops when the subagent ends: the coordinator (re)starts the test server itself.
- End report for the tester: what to check in game (clear the client cache first), and the open decisions.
- Progress per variant: `python3 -I tools/variant_matrix/variant_matrix.py --repo . --out ~/variant-matrix` (read only,
  see [tools/variant_matrix/README.md](tools/variant_matrix/README.md)). Name the source in every SQL header and commit
  so the matrix detects it; record in-game tests and corrections in `doc/matrix/verification.yaml`.
- Content gaps: `./trinity-cli data check <kind> --all --save`, then `check show <kind> --actionable --jsonl` per group
  (the matrix area Forever-Daten shows the saved results); after the in-game test, `--verification-stub` prints the
  `verification.yaml` entry.
