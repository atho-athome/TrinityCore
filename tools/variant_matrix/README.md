# Variant matrix

One HTML page that shows, for every variant (retail / forever / classic), what the core does differently, the values
and config each realm runs with, where each value comes from, and how far it is verified.

## Run

    python3 -I tools/variant_matrix/variant_matrix.py --repo . --out ~/variant-matrix

Open `~/variant-matrix/index.html` in a browser; it needs no server and no network. `matrix.json` holds the same data.
A full run takes about 10 seconds (5 without the quest sweep); the first run after a change of a DBCache.bin, the
client DB2 files, the hotfixes DB or `sql/custom/hotfixes` also classifies the hotfix waves (about 45 s, then cached in
`~/.cache/variant_matrix`, `--classify-cache` to move it). `--no-db` skips the databases, `--no-dbcache` the DBCache.bin
files, `--no-classify` the classification (waves are then only counted against `hotfix_data`) and `--no-quests` the
quest sweep (areas Quests, Quests (Zonen), Inhalt). `--no-forever-data` skips the area Forever-Daten,
`--forever-data-dir DIR` reads the saved checks from another cache folder (default `$FOREVER_DATA_CACHE`, else
`~/.cache/forever_data`), `--forever-data-max-age DAYS` sets the age warning (default 7) and `--forever-data-top N` the
length of the list of actionable findings carried per kind (default 1000: all of them while a kind has at most 1000).

Run it after every client build, hotfix wave or content batch. The page shows the branch and commit it was made from.

## History: trend and "Seit dem letzten Lauf"

Every run writes a compact snapshot to `<out>/history/<UTC time>-<short sha>.json`: run meta (branch, commit, local
changes, time, mode), the status counts per variant and area, the status of every row per variant
(`rows: {area: {id: {variant: status}}}`) and a short value per cell (`vals`, the cell value or its per-instance
state, e.g. a SQL file's "TS1: angewendet …"). The page then shows

- per variant card a trend line of the progress KPI (bestätigt + upstream / bewertbar) over the snapshots, with the
  date, commit and value on hover;
- the section "Seit dem letzten Lauf": every status change (old -> new), new row, removed row and value change against
  the newest earlier snapshot, grouped by area; an entry opens the row's detail view, which repeats the change.

Only snapshots of the same mode are compared (`full`, `no-db`, `no-dbcache`, `no-db+no-dbcache`, and the same
with `no-forever-data`, e.g. `no-db+no-forever-data`): a `--no-db` run lacks
the config, table and hotfix-block rows, so it gets its own trend. The first run of a mode says that the trend starts
now.

| Option | Effect |
|---|---|
| `--history DIR` | snapshot folder (default `<out>/history`) |
| `--no-history` | neither read nor write snapshots (no trend, no diff) |
| `--history-keep N` | keep the newest N snapshots of all modes (default 200, `0` = all); a full snapshot is about 0.5 MB |
| `--publish DIR` | after writing, copy `index.html` and `matrix.json` (not the history) to DIR, e.g. a folder Apache serves; plain file copy, no root actions |

`matrix.json` carries the trend and the change list under `history`. The snapshot head also keeps the Forever-Daten counts
(`fd: {kind: [actionable findings, entities]}`); each trend point repeats them, and each Forever-Daten kind card
draws a small trend line of the actionable count from them. Delete the history folder to start the trend anew
(e.g. after a collector change that renames row ids, which shows up as many removed + new rows).

## What it reads (read only)

| Area | Source | Status detected from |
|---|---|---|
| Regeln | every method of `src/server/game/Rules/*Rules.h`, the Forever and the Retail implementation | comments of the Forever implementation; "upstream" when its code equals Retail's |
| Code-Weichen | files outside `Rules/` that use `sRuleset`, `IsClassicClient()`, `ClassicSpellData()` | inventory only (`info`) |
| Skripte | `src/server/scripts/Custom/Classic/**` | file comments |
| SQL | every `sql/custom/<db>/*.sql`: header comment, git (added / last change), SHA1 | header comment + commit subject; per instance applied / pending / changed since applied, from the `updates` table and its hash |
| Hotfix-Pushes | Blizzard's hotfix waves (push id 100000-999999) in the official `DBCache.bin` files of `variants.yaml`, the client DB2 (`<DataDir>/dbc/<locale of the cache>` of the instance) and the instance's hotfixes DB (read-only `mysqldump` into a temp dir, removed afterwards) | every record of the wave classified by `tools/client_diff/dbcache.py` (`classify_record`, newest entry of the record wins): imported (Blizzard's status in `hotfix_data` and our row equal, or a `hotfix_blob` of the cache's locale for a client-only table) or the client ships the identical record = done; reply to a client query (Invalid/Removed for a record nobody has, NotPublic) = not counted; missing or different = open; not decodable / no layout / Invalid for a record the client ships = to check. Wave: all done `confirmed`, none done `missing`, mixed `partial`, only to-check `unknown`, only replies `na`; the cell shows done/counted, the detail view every record with its class |
| Config | `worldserver.conf` / `bnetserver.conf` of each instance and their `.conf.dist` | values only; keys that differ from the dist or are listed in `config_keys`; passwords are redacted |
| Hotfix-Blöcke | `hotfix_data` grouped by id block of 1000 | values only: rows, status, VerifiedBuild, wrong UniqueId |
| Tabellen | row counts of the tables listed in `variants.yaml` (`classic_*`, server-side, account-wide) | values only |
| Quests | `tools/quest_health` sweep (`quest_health.sweep`, imported) on the world DB of each Forever instance and the client DB2 folder `<DataDir>/dbc/enUS` (or deDE): one row per quest with a finding (`quest.<id>`) | "offen" for a hard gap (ender, kill, item, object, area trigger, "go there" quest without completion), "teilweise" when only the map area (`quest_poi`) is missing; flag `C++?` when the id is named in the C++ scripts, `Skript:` names the quest/giver/ender script: check those in game |
| Quests (Zonen) | the same sweep per zone / quest sort (`questzone.<QuestSortID>`, names from AreaTable/QuestSort.db2): quests checked, quests with a finding | "offen" if a quest of the zone has a hard gap, "teilweise" if only markers are missing, else "ungeprüft": no data gap found is not "bestätigt" |
| Inhalt | world DB counts per instance: quests, Classic levels, quest_poi, spawns, loot tables, vendors, SmartAI, quests checked / with finding | values only |
| Forever-Daten | the saved results of `./trinity-cli data check <kind> --all --save` (`tools/forever_data`): `<cache>/check/{quest,npc,loot,texts-de,gaps}.json`; never runs a check, no network | values only (`info`, not in the progress KPI): per kind the entity verdicts, the actionable findings (AGENTS.md evidence bar), what was compared (ForeverDB version/build, Wowhead pages, core commit and DBs) and the file age. A file older than `--forever-data-max-age` or missing gives a warning, never a failure |

The databases are read with the `mysql` client, the credentials of the instance's `worldserver.conf` (written to a 0600
temp file that is removed afterwards), and a `READ ONLY` session; the collector refuses anything but `SELECT`/`SHOW`.

Source detection follows the source rules of AGENTS.md (`sources.py`):

| Status | Meaning | Detected when the text names |
|---|---|---|
| bestätigt (`confirmed`) | matches the original | official DBCache, client DB2, Blizzard push/post, sniffs of the official server, or two independent Forever sources (ForeverDB, Wowhead, QuestieDB, wowforevertalents, wowsims) |
| ermittelt (`determined`) | one Forever source | one of the community sources, or only a player report (Discord/GitHub) |
| Vanilla-Referenz (`reference`) | vanilla data, not Forever evidence | VMaNGOS, CMaNGOS, 1.12, 3.3.5 |
| selbst gesetzt (`assumed`) | set by hand | self-written, guessed, estimated, placeholder |
| upstream | TrinityCore behaviour | Retail rules, upstream/TDB |
| teilweise (`partial`) | part done | hotfix wave partly imported |
| offen (`missing`) | missing | no Forever implementation, wave not imported |
| ungeprüft (`unknown`) | nothing said | no source in the text |

This is a text heuristic: it reads what the header or comment says, not whether it is true. A wrong or missing
detection is corrected in `doc/matrix/verification.yaml`, which always wins and also records in-game tests. The detail
view of each row has a ready-to-copy entry for that file.

The quest areas only see data gaps: a quest without a finding is counted in its zone row, not listed, and nothing there is
ever "bestätigt" automatically. A quest that was played through in game, or checked against two Forever sources, goes into
`doc/matrix/verification.yaml` under its id (`quest.<id>`, or `questzone.<sort>` for a whole zone). Quest rows count
towards the Forever progress bar, so it drops when the sweep finds gaps. Retail cells are "n/a": the sweep only checks
quests with a Classic level.

A hotfix wave marked "offen" or "teilweise" has records that are missing or differ in ours; the detail view lists them
first, with the class of `tools/client_diff/dbcache.py classify` and the differing fields. "im Client" means the
client build already ships Blizzard's record unchanged. The comparison covers the locales of the caches only (deDE,
enUS), `hotfix_blob` bytes are not compared, and a row equal to Blizzard's record without a `hotfix_data` push counts as
open (the client never gets it). With `--no-classify` (or without a hotfixes DB / client DB2) a wave without any
`hotfix_data` row shows "offen" even when it is in the client or only replies: check with `dbcache.py classify`.
The classification cache is keyed by the cache files (mtime, size), the client DB2 files, the decoder and layout
sources, `sql/custom/hotfixes`, and the hotfixes DB state (`updates`, `hotfix_data`, table update times); delete
`~/.cache/variant_matrix` to force a new classification.

## Forever-Daten

The section "Forever-Daten" (below "Seit dem letzten Lauf") starts with a short reading guide (Entität, Befund,
umsetzbar, each with ⓘ) and then has:

- **one card per check kind** (quest, npc, loot, texts-de, gaps): the counts Entitäten / Befunde (sum of the finding
  verdicts) / umsetzbar (with the number of entities), a stacked bar of the entity verdicts with a legend (German
  verdict name, count, ⓘ `v.<verdict>`; colour = suggested matrix status), the trend of the actionable count (from the
  history), the file age (⚠ veraltet when stale), the refresh command, and the buttons *Befunde ansehen* (selects the
  kind's tab below) and *Matrix-Zeile öffnen* (the row `fdata.<kind>`). The gaps card notes the overlap with `exists`.
  A kind whose file is missing or broken shows the error and the refresh command.
- **one tab per kind** (`tabsHtml` id `fdkind`, count = actionable findings) with the cards
  *Welche Quelle bestätigt was* (`source_support`: ForeverDB, Wowhead, Client, then QuestieDB / WarcraftDB marked
  "nur Nachschlagen"; columns bestätigt / widerspricht / keine Daten; a toggle between the actionable findings and all
  findings = `source_support_all`; ours is not a source), *Belegt durch* (`evidence_combos` as "ForeverDB + Wowhead:
  289"), *Alle Befunde nach Verdict* (`finding_verdicts`), for gaps *Lücken und „existiert“* (how many quest / NPC gaps
  of the list are also quest / NPC `exists` findings, objects and items only here, and the gaps counts per entity kind),
  and *Umsetzbare Befunde nach Feld*: "zeigt X von Y umsetzbaren Befunden (die übrigen: `./trinity-cli data check show
  <kind> --actionable`)", then one collapsible group per field (order of `actionable_by_field_detail`, `item:<id>` =
  `item`, `de:objectives:<StorageIndex>` = `de:objectives`, gaps by entity kind) with ⓘ `f.<field>`, the actionable
  count and example ids. A group's rows are drawn when
  it is opened, 25 at a time. Each row (a button) shows kind + id + name, field, verdict, "bei uns → erwartet" and one
  badge per source: ✓ bestätigt, ✗ widerspricht, – keine Daten, ≈ / ≠ lookup source passt / passt nicht, plus "kein
  Beleg" (`evidence: false`) and "= unser Wert" (`matches_ours`); the state is also in the text (title, screen reader),
  not only in the colour. A status chip with ✋ means a manual entry `fdata.<kind>.<id>` (gaps:
  `fdata.gaps.<entity kind>.<id>`) exists in `doc/matrix/verification.yaml`.
- **finding drawer** (click or Enter on a row; `openDrawer` id `fdfinding`, tab remembered): *Übersicht* (kind, entity,
  field, verdict, evidence combination, ours, expected value, source badges, check.py note, and *Was tun*: what to change
  where, per verdict / field, the `matches_ours` warning and the verification step), *Quellen* (one card per source:
  value, state, counts as evidence, equal to ours, fits the expected value, QuestieDB layer) and *Befehl* (copyable:
  `./trinity-cli data check sources <quest|npc|object> <id> --text` where that kind exists (loot → npc, texts-de →
  quest, not for gap items), the finding's own `cmd`, `check show <kind> <id> --text` and `check show <kind> <id>
  --actionable --verification-stub --text`, which prints the `verification.yaml` entry (status `unknown`) to paste
  after the in-game test, see tools/forever_data/README.md).

Every key the section reads is optional, so an older `matrix.json` without the per-source data still renders (the
source cards are rebuilt from `ours` / `foreverdb` / `wowhead` / `client` / `evidence`). Each kind is also a matrix row
`fdata.<kind>` (Forever cell: actionable / entities, flags `veraltet` and `N umsetzbar`). Refresh the files with the
forever_data tool, then rerun the matrix: the matrix itself stays offline. Glossary keys of the section: `fd.*`
(including `fd.support`, `fd.combos`, `fd.lookup`, `fd.badges`, `fd.expected`, `fd.matches_ours`, `fd.ev_flag`,
`fd.layer`, `fd.gaps_overlap`), `v.<verdict>`, `f.<field group>`, `src.<source>`.

Which source confirmed what (`matrix.json` → `forever_data.kinds.<kind>`):

- every carried finding (`top`, all actionable findings up to `--forever-data-top`) has `sources`: a list of
  `{src, value, state}` for `foreverdb`, `wowhead`, `client` (only where it has a value), `ours`, `questiedb` and
  `warcraftdb` (only when the check had that lookup source loaded). `state` is `confirms` / `contradicts` (the source
  backs / does not back the finding's expected value), `no_data`, `ours`, or `lookup` for QuestieDB / WarcraftDB
  (lookup only, never evidence; `agrees: true|false` from check.py's `lookup_differs`, `layer` for QuestieDB).
  Expected value: the sources' value for `ours_differs`, `missing_in_ours`, `de_*`; ours for `agree` /
  `single_source` and for `sources_disagree` (confirms = matches ours, like check.py's `confirmed_by`); loot
  `ours_outside_interval`: confirms = the measurement's 99 % interval excludes ours, a measurement below the sample bar
  is `no_data`. `evidence: false` marks a value check.py does not count as evidence (the client's QuestV2 record for
  `exists`); `matches_ours: true` a source of a change finding whose value equals ours (state `contradicts`: e.g. a
  partial ForeverDB giver list equal to ours while Wowhead lists more, which check.py still counts as evidence).
  The old keys (`ours`, `foreverdb`, `wowhead`, `client`, `evidence`) stay.
- per kind: `source_support` = `{src: {confirms, contradicts, no_data}}` over all actionable findings (lookups counted
  by `agrees`), `source_support_all` the same over all findings, `evidence_combos` = `{"foreverdb+wowhead": n, ...}`
  (check.py's `evidence` of the actionable findings), `actionable_by_field_detail` = `{field group: {n, ids}}` (up to 3
  example ids), `lookups_loaded`. The row detail shows `source_support` and `evidence_combos` as text and the first 100
  findings.
- per kind: `nosource` / `nosource_top` = the count and the compact findings (up to `--forever-data-top`) of the
  non-actionable gaps without a usable source (`NO_SOURCE_GAPS`: `de_objective_no_source`, e.g. quest 96607 whose
  objectives have no German text and no de.wowhead page), with `en` and a derived `suggested_de` where check.py found
  one. The kind tab shows them in a collapsed table *deutsches Questziel fehlt, keine Quelle* below the actionable
  findings, the row detail as "Ohne Quelle, nicht umsetzbar"; a derived suggestion is labelled as no source.

## Reading the page: explanations, legend, detail view

- **ⓘ explanations**: KPI tiles, area rows, table headers, filters, status legend, variant columns and the detail view
  carry a small ⓘ button. Its text comes from `glossary.py` (`GLOSSARY = {key: {'t': title, 'd': 1-3 German
  sentences}}`, passed to the page as `D.glossary`). It opens on hover, keyboard focus and click/tap (a click pins it,
  a second click or Escape closes it). Key families: `st.<status>`, `var.<variant>`, `area.<area>`, `col.*`, `ui.*`
  (page parts), `tier.<signal tier>`, `src.<source>`, and for the Forever-Daten section `fd.*`, `v.<verdict>`,
  `f.<field>`. Add a key there when you add a status, area, variant, verdict or field; an unknown key simply shows no ⓘ.
- **"So liest du die Matrix"** (collapsible, top of the page; open state remembered): what a row, column and cell is,
  all statuses with colour, the variants, the cell marks 🎮 ✋ ⚑ and how to open the detail view.
- **Detail view** (click, or Tab + Enter, on a row or on an entry of "Seit dem letzten Lauf"): tabs *Übersicht* (one
  card per variant: status, automatic/manual, Begründung, Wert, Hinweise), *Quellen* (per variant: Quelle, the
  signals grouped by tier with their effect on the status, Belege, Datei, Instanzen, in-game test), *Details* (the
  collector details, long values as preformatted blocks), *Verlauf* (the row's changes since the last run, only when
  there are some) and *Eintrag* (the `verification.yaml` stub with a copy button). Empty tabs are hidden; arrow keys,
  Home and End switch tabs, the last tab is remembered (`localStorage` `vm.tab.row`); Escape closes.

Shared JS contract in `render.py` (all page scripts are classic scripts and share these globals):

| Function | Use |
|---|---|
| `info(key)` | HTML of an ⓘ button for a glossary key, `''` for an unknown key; static HTML can use `<span data-info="key"></span>` |
| `card(title, bodyHtml, {info, cls, sub, head})` | a detail card; `title` / `sub` are text, `head` is HTML placed after the title (e.g. a status chip) |
| `tabsHtml(id, [{key, label, html, count?}], ariaLabel?)`, `bindTabs(rootEl)` | ARIA tabs; tabs with empty `html` are left out; the tab is kept in `localStorage` `vm.tab.<id>` |
| `openDrawer({id, title, ident, meta, sub, tabs, afterRender})` | opens the side drawer with tabs; `title` / `ident` text, `meta` / `sub` HTML; `afterRender(drawerEl)` binds extra handlers |
| `openRow(r)` | the detail view of a matrix row (uses `openDrawer` with id `row`) |
| `ROW_TABS[key] = {label, html: r => html, count?: r => n}` | an extra tab for matrix rows between Details and Eintrag (HIST_JS adds `verlauf`) |
| `copyText(btn, text)` | clipboard copy, falls back to selecting the `<pre>` next to the button |
| `hoverTip(el, text)`, `hideTip()`, `tipMode` | the shared `#tip` for plain hover texts (bars, trend) |

## Files

- `variants.yaml`: the variants (columns), their instances (config paths, realm) and DBCache files, extra config keys,
  table patterns. Add a realm here when it starts (e.g. a retail worldserver with `Game.Ruleset = retail`); a planned
  variant gets `planned: true`.
- `doc/matrix/verification.yaml`: manual status, source, evidence, in-game tests; ids that no collector knows become
  rows of their own (area "Manuell"), e.g. a quest chain or a dungeon.
- `variant_matrix.py` (main), `collectors.py`, `quests.py` (quest sweep and content counts), `sources.py`,
  `history.py` (snapshots, trend, diff), `forever_checks.py` (reads the saved forever_data checks; test:
  `python3 -I tools/variant_matrix/test_forever_checks.py`), `glossary.py` (the ⓘ texts), `render.py`. The
  Hotfix-Pushes classification lives in `tools/client_diff/dbcache.py`; test of the parts the matrix relies on:
  `python3 -I tools/variant_matrix/test_dbcache_classify.py`.
