# Merge-Bericht: TrinityCore master → forever (Classic 1.60.1)

Branch `merge/upstream-master`, abgezweigt von `forever` (d02645dd21, = `karrz/forever`). `forever` ist unverändert, nichts
wurde gepusht.

| Commit | Inhalt |
|---|---|
| 4c6ea66e64 | Test `tests/game/ClassicOpcodeDump.cpp` (Opcode-Dump, Vergleich über den Namen) |
| cc16b17ca7 | Referenz `tests/game/data/ClassicOpcodeReference.txt`, erzeugt **vor** dem Merge |
| 0817eb7d76 | **Stufe 1**: Merge von 34fd0ebd83^ (49 Upstream-Commits vor „Core: Update to 12.1.5“) |
| 4cb64e2ade | **Stufe 2**: Merge von upstream/master 5d07da58b9 (12.1.5 und 114 weitere Commits) |
| d460115ef4 | DB-Updater: `DELIMITER` in Update-Dateien (bei der DB-Prüfung gefunden, s. u.) |

## Ergebnis der Prüfpunkte

1. `git merge-base --is-ancestor upstream/master HEAD` → wahr; `karrz/forever` (= forever) ist enthalten.
2. Keine Konfliktmarker. Release-Build (GCC, Ninja, `TOOLS=ON`, `BUILD_TESTING=ON`, `SCRIPTS=static`) von worldserver,
   bnetserver, mapextractor, vmap4extractor/-assembler, mmaps_generator und den Forever-Tools ohne Fehler.
   ctest: vor dem Merge 410/410, nach Stufe 1 410/410, nach Stufe 2 411/411, final 414/414 (neu: 3 Splitter-Tests).
3. Opcode-Dump vor/nach dem Merge für alle 27 Classic-Builds mit `build_info`-Zeile (70009 … 70959) für **alle** vorher
   vorhandenen Namen identisch (die Housing-Gruppen sind ausgenommen, s. u.). Der Test läuft in ctest mit
   (`Classic opcode dump matches the reference, …`, je ein Prozess für ohne und mit Gruppenverschiebung). Unterschied
   der Dumps (140 298 Zeilen):
   - entfallen: `SMSG_HEALTH_UPDATE` (war gesperrt, existiert upstream nicht mehr), Housing
     `SMSG_HOUSING_DECOR_DRAW_SERVER_LIGHTING_DEBUG_SPHERES_RESPONSE`;
   - umbenannt: Classic 0x330003 → `CMSG_HOUSING_DECOR_SET_PET` heißt jetzt `CMSG_HOUSING_DECOR_SET_BATTLE_PET` (Housing);
   - neu und **gesperrt**: `SMSG_SPEC_CHANGED_FOR_ROLE_QUEUE`, `SMSG_PETITION_DECLINED`,
     `SMSG_LOREWALKING_COMPLETED_QUESTS_UPDATE`, `SMSG_HOUSING_DECOR_SET_BATTLE_PET_RESPONSE`;
   - keine Classic-Client-Nummer landet auf einem anderen Handler, keine neue Nummer erreicht einen Handler.
4. Datenbank: Es gab keine vorhandene DB. Ich habe MySQL 8.4 lokal installiert und das Forever-DB-Release
   `forever-tdb-2026-10-14` (World + Hotfixes) verwendet, Auth/Characters aus `sql/base`. Ohne Client-Daten (dbc/maps)
   endet jeder Start erwartungsgemäß bei „Map file … does not exist“; bis dahin laufen alle DB-Updates und
   Prepared Statements.
   - Stufe 1, frische DB: sauber (DBErrors.log nur „Unknown database“ beim automatischen Anlegen).
   - Stufe 2, frische DB: sauber, gleiche Meldungen wie Stufe 1, keine neuen Fehler. Danach stehen **alle** Custom-Dateien
     regulär als angewendet in `updates` (Auth 46/46, Characters 15/15, World 844/844 inkl. Baselines, Hotfixes 88/88),
     auch die sieben, die im Härtetest unten beim *erneuten* Einspielen scheitern.
   - **Upgrade** (Stufe-1-DB mit dem Stufe-2-Server): zuerst Abbruch bei upstream `characters/2026_10_05_00`
     (`DELIMITER ;;`, Fehler 1064). Behoben in d460115ef4, danach sauber.
   - **Regulärer Start nach dem Upgrade:** „Auth/Character/World/Hotfixes database is up-to-date“, `DBErrors.log` leer.
     Alle Fehlerzeilen des Startlogs mit denen des Starts vor 12.1.5 (Stufe 1) verglichen: **keine neue Zeile**. Die
     einzige Fehlermeldung (`Map file '…/0000_43_31.map' does not exist`, „Unable to load map and vmap data“) steht in
     beiden Läufen identisch und kommt von den fehlenden Client-Daten auf dieser Maschine.
   - Was davon nicht belegt ist: alles nach dem Laden der Karten (DB2-Stores, Hotfix-Tabellen laden, Scripts, Realm
     öffnen). Auf dieser Maschine gibt es weder Client noch extrahierte Daten (gesucht: keine `.db2`/`.map`/vmap/mmap-
     Dateien); der Classic-Client ist nicht frei beziehbar. Gefälschte Kartendateien hätten nichts belegt. Das ist der
     erste Schritt der manuellen Checkliste: worldserver mit den echten `dbc`/`maps`/`vmaps`/`mmaps` starten und das
     Startlog bis „World initialized“ auf neue Zeilen gegenüber einem forever-Build prüfen.
   - Zusätzlicher Härtetest, **kein regulärer Start**: alle `sql/custom`-Einträge aus `updates` gelöscht und mit dem
     Stufe-2-Server neu eingespielt (simuliert das Kaskaden-Reapply des Updaters). Auth, Characters, Hotfixes und World
     ohne Spaltenfehler; sieben Dateien sind von sich aus nicht wiederholbar (Tabelle unter „Nicht belegt / offene
     Punkte“). Das hat mit dem Merge nichts zu tun und erscheint beim normalen Update nicht.

## Konfliktdateien und Entscheidungen

### Stufe 1 (8 Dateien, 31 Stellen)

| Datei | Entscheidung |
|---|---|
| `Entities/Player/Player.h` | `SendBuyError(…, uint32 vendorslot)` (Forever: Muid = Slot + 1) mit Upstreams `Creature const*` bei `SendSellError`. |
| `Entities/Player/Player.cpp` (22) | Alle `SendBuyError`-Aufrufe in Forever-Form (Slot), Upstream hatte auf Item-ID umgestellt. Upstream setzt in Stufe 2 selbst wieder `Muid = vendorslot + 1` (7720c7f0c0). |
| `Handlers/ItemHandler.cpp`, `Handlers/PetitionsHandler.cpp` (1+2) | Forever (`…, 0)`), aus demselben Grund. |
| `Handlers/MiscHandler.cpp` | Forever-Who-Logzeile (63 Zonen / 7 Wörter) behalten. |
| `Spells/SpellInfo.cpp` | Haste-Umbau: Aura 319 (`MOD_MELEE_HASTE_NO_REGEN`, früher `_3`, Classic Thunder Clap) wie bei Upstream in der Gruppe „Ziel + bp“; Aura 217 (`MOD_MELEE_SLOW_NO_STACK`, früher `MOD_MELEE_HASTE_2`) aus Upstreams Gruppe „nur bp“ in die Gruppe „Ziel + bp“ verschoben, wie Forever sie hatte. |
| `Spells/SpellMgr.cpp` | Upstreams Änderung an der Proc-Aura-Tabelle verworfen, weil Forever die Tabelle nach `GenerateDefaultSpellProcEntry` verschoben hat; die Umbenennungen (65 `MOD_CASTING_SPEED`, 319 `MOD_MELEE_HASTE_NO_REGEN`) dort nachgezogen. |
| `Entities/Unit/Unit.cpp` (2) | Auto Shot: Forevers Classic-Behandlung bleibt, `Id != 75` → `!IsAutoShot()`. `SetCreateStat`: Forever-Kommentar; Upstream setzt jetzt ebenfalls (statt zu addieren). |

### Stufe 2 (22 Dateien, 43 Stellen)

| Datei | Entscheidung |
|---|---|
| `database/Updater/DBUpdater.cpp` | Forever-Version (direkte MySQL-Verbindung) behalten. Upstreams Unix-Socket-Fix (9358e2437b) steckt im Kern in `MySQLConnection::Open` (Host „.“ wird nicht mehr in der geteilten ConnectionInfo zu „localhost“ umgeschrieben); der ist automatisch gemergt. Forevers `ApplyFile` behandelt „.“ bereits als Socket und bekommt jetzt wieder „.“, also ist sinngemäß nichts weiter nötig. Zusätzlich (d460115ef4): `DELIMITER`-Unterstützung. |
| `Battlegrounds/BattlegroundMgr.cpp` (3), `.h`, `BattlegroundQueue.cpp` | Forever hatte die Suche über die volle Queue-ID (e5c9acdf34) bereits selbst gebaut (`GetBattleground(id, queueId)`, `GetBGFreeSlotQueueStore(queueId)`, `RemoveFromBGFreeSlotQueue(bg)`). Forever-Seite behalten: „All Arenas“/Zufalls-BG-Sonderfälle, Startpunkt-Prüfung, Map-Template nur für echte Einzel-Map-BGs, Bot-Sortierung, `GetBGFreeSlotQueues()` für PlayerbotV2. Upstreams neuer Map-Template-Schlüssel `{mapId, Flags}` ist übernommen. Upstreams Free-Slot-Schleife war ein Duplikat der Forever-Schleife. |
| `DataStores/DB2Structure.h` (6), `DB2LoadInfo.h` (5), `HotfixDatabase.cpp` (5) | Upstream-Namen (`Unknown1215`, `ItemSquishEraID`, `PlayerConditionID`, `Minimum/ReducedSpellVisualDensityFilter*`), Forever-Typen im Struct (`uint32` bei `SpellItemEnchantment`), LoadInfo/SELECT nach Upstream (Signedness war bei Forever schon identisch). Layout unverändert. Spaltenmigration s. SQL. |
| `Entities/Player/Player.cpp` (4) | Muid-Kommentar (gleicher Code); beim Laden beide: Forever-Stallplätze + Upstreams Battle-Pet-Resummon; Forever-Kommentare an den Aura-Löschstatements. |
| `Entities/Unit/Unit.cpp` (4) | `SMSG_HEALTH_UPDATE`-Versand entfernt (Upstream hat das Paket entfernt; für Classic war es gesperrt, also kein Unterschied auf der Leitung). `UpdateSpeed` komplett nach Upstream (Bewegungstempo-Umbau) + Forever-Ghost-Perk 1225500 (auf den jetzt additiven Bonus umgerechnet: `(100 + bonus) * (1 + perk%) - 100`) + Forevers Pet-Catch-up-Drossel. Forevers `MOD_DECREASE_SPEED`-Switch ist identisch mit Upstreams f502844eb4. |
| `Guilds/Guild.cpp` | Forever (Standard-Rangname bei leerem Namen) + Upstream; neue Nicht-Offiziers-Ränge bekommen für Classic die alten Rechte ohne `GR_RIGHT_LEAVE` (0x40, das Bit hieß vorher `GR_RIGHT_ROSTER`), auch in `_CreateDefaultGuildRanks`. |
| `Handlers/CharacterHandler.cpp` | Forever `DelayPetResummon(4000)` + Upstream `ResummonBattlePetTemporaryUnSummonedIfAny()`. |
| `Handlers/ItemHandler.cpp` | Upstream hat `CanUseBank` nach `BankHandler.cpp` verschoben; Forevers Legacy-Perk „Personal Banking“ (1225493, Innkeeper) dorthin mitgenommen. |
| `Maps/Map.cpp` | Forever-Bot-Ausnahme + Upstream; für Classic bleibt „kein Betreten während Encounter“ auf Raids beschränkt (Upstream 4d6cf62d84 dehnt es auf Dungeons aus). |
| `Miscellaneous/SharedDefines.h`, `Spells/SpellEffects.cpp`, `Spells/SpellInfo.cpp` | Effekt 360 bleibt Forevers `SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY_2` (Gifte/Schamanen-Waffen). |
| `Server/Packets/MiscPackets.cpp`, `PartyPackets.cpp` | PhaseFlags: Forever schrieb bereits `uint8` (mit Sniff-Belegen) = Upstream; Forever-Kommentare behalten. |
| `Server/Protocol/Opcodes.h` | Upstream-Nummern; `CMSG_SET_AMMO` (0x3E0105) bleibt; `CMSG_BUY_STABLE_SLOT` 0x3D0310 → **0x3D0311** (0x3D0310 ist jetzt retail `SET_ALLOW_RECENT_ALLIES_SEE_LOCATION`). |
| `Server/WorldSocket.cpp` | Forevers Übersetzung der Client-Nummer beim großen Hotfix-Request + Upstreams `IsValidLargeSize()` (Grenze jetzt `< 0x100000` statt `<= 0x100000`). |
| `scripts/Spells/spell_dh.cpp` | Upstream hat Soulmonger alphabetisch verschoben → eine Kopie an Upstreams Position mit Forevers Null-Checks. |
| `scripts/Spells/spell_rogue.cpp` | Forevers `spell_rog_classic_garrote_positional` behalten; Upstream hat `spell_rog_acrobatic_strikes` (Retail-Talent) samt SQL-Bindung gelöscht → Registrierung entfernt. |

Nicht gemeldete, aber nötige Anpassungen in automatisch gemergten Dateien sind unten unter „Build-Weichen“ und
„Weitere stille Änderungen“ aufgeführt.

## Änderungen an der Classic-Schicht

- **Nummernschema 12.1.0.** Alle Classic-Tabellen (`ClassicClientOpcodes.inc`, Gruppenarithmetik in `ClassicOpcodes.cpp`,
  70755/70790-Regeln, `Classic.Build70790.BlockedServerMessages`) bleiben im Retail-Schema **vor** 12.1.5. Neu:
  `ClassicRetail1210Opcodes.inc` (`{ 12.1.0-Nummer, Enum-Name }`, 1030 Client- und 1408 Server-Einträge), erzeugt einmalig
  mit `tools/classic_opcodes/gen_retail_1210_opcodes.py` aus dem `Opcodes.h` von forever und dem neuen. Nur
  `Retail1210ClientToCore` und `CoreToServerRetail1210` kennen die aktuellen Core-Nummern. Damit verschiebt die Regel
  „0x45 Index 0x17E..0x1C0 → −1“ nicht doppelt, und die Client-Gruppe 0x3D (+1 ab 0xE1, z. B. `CMSG_CAST_SPELL`) stimmt
  ohne Eingriff in die 736 Tabelleneinträge. Bei der nächsten Upstream-Umnummerierung ist nichts zu tun; Umbenennungen
  sind Compile-Fehler in der `.inc`.
- `TranslateClientOpcode70245`: Ergebnis (12.1.0) → Core per Name; eine 12.1.0-Nummer ohne Opcode wird `UNKNOWN_OPCODE`,
  damit nie ein 12.1.5-Neuzugang erreicht wird.
- `TranslateServerOpcode70245`: zuerst die Namens-Tabelle `ServerOpcodes`, dann Core → 12.1.0, dann die Arithmetik wie bisher.
- `IsServerOpcodeBlocked`: zusätzlich jede Server-Nachricht ohne 12.1.0-Nummer; die Config-Liste wird mit der 12.1.0-Nummer
  verglichen (Doku in `worldserver.conf.dist` angepasst).
- `SMSG_HEALTH_UPDATE` aus der Sperrliste entfernt (existiert nicht mehr).
- `Opcodes.h`: `CMSG_BUY_STABLE_SLOT` auf 0x3D0311 (Classic 0x3E0011 → 12.1.0 0x3D0310 → per Name → 0x3D0311).
  `CMSG_SET_AMMO` 0x3E0105, `CMSG_CLASSIC_SOCIAL_WINDOW_OPEN` 0x43017C, `SMSG_RECENT_ALLY_LIST` 0x450364,
  `SMSG_CLASSIC_SOCIAL_WINDOW_OPEN_RESPONSE` 0x450359 sind im neuen Schema frei und bleiben.
- Test `ClassicOpcodeDump` mit Referenz; Housing-Gruppen 0x32/0x55/0x59 (und Namen mit „HOUSING“) werden nicht verglichen.
- Doku: `doc/NewClientBuild.md`, Abschnitt „Retail renumbering (upstream merges)“.

## Eingebaute Build-Weichen

Alle über `ClassicOpcodes::IsClassicClient()` (`constexpr true`: jeder Client, den dieser Server annimmt, ist ein
Classic-1.60.1-Build). Der Upstream-Pfad steht jeweils daneben.

| Stelle | Classic behält | Upstream |
|---|---|---|
| `LFGPackets.cpp` `LFGProposalUpdate::Write` | Flag-Bits vor den Spielern | Spieler vor den Bits (69e5a228a8) |
| `SystemPackets.cpp` `FeatureSystemStatus::Write` | kein `AgeVerificationRestrictionState` (Classic liest direkt `SocialRestriction`) | neues int32 nach Squelch |
| `CombatLogPackets.cpp` `SpellLogMissEntry` | Debug-Block vor `FlushBits` | danach |
| `UpdateFields.cpp` `PlayerInitiativeComponentData::WriteUpdate` | kein „owner changes mask skipped“-Bit | neues Bit |
| `SpellInfo.cpp` `CalcCastTime` | +500 ms für Fernkampf-Slot-Zauber mit Zauberzeit | entfernt (8b54039f30) |
| `Player.cpp` `ResurrectPlayer` | feste Regeln (Wut 0, Energie/Fokus anteilig, Lunar 0) | PowerType.db2-Flags (8f89a34954) |
| `StatSystem.cpp` `UpdatePowerRegen` | Regeneration nicht durch Haste beschleunigt | `RegenAffectedByHaste` (e3916b2adc) |
| `Map.cpp` `InstanceMap::CannotEnter` | „Encounter läuft“ sperrt nur Raids | auch Dungeons |
| `Guild.cpp` neue Ränge | Rechte ohne `GR_RIGHT_LEAVE` | mit |

Ohne Weiche, weil unbedingt Classic-Format:
- `WowCSEntityDefinitions.h`: EntityFragment-IDs bleiben vor-12.1.5 (Upstream: alle +1).
- `DB2Metadata.h`: `CreatureImmunitiesMeta`, `ExteriorComponentGroupMeta`, `SpellDispelTypeMeta`,
  `UIScenarioDisplayInfoMeta` in Forevers (alter) Form. Upstream hat sie auf 12.1.5 gestellt, Forever hatte sie nicht. Alle
  anderen 12.1.5-Layouts hatte Forever bereits, sie sind gleich geblieben. Neue Upstream-Metas `SpellAuraNames`,
  `SpellEffectNames` werden nicht geladen.
- `WhoPackets.h`: `Words` = `Array<…, 7>` (Classic 3-Bit-Zähler; Upstream 4).
- `MailPackets.h`: Betreff/Text `String<256>`/`String<2000>` ohne `NoHyperlinks` (Upstream lehnt Links ab).
- `SpellInfo::IsAutoShot()`: trifft zusätzlich Spell 75 (Upstream nur Familienflag Jäger 0x1).
- PhaseFlags (Phasing-/Party-Pakete): Forever hatte schon `uint8`, gleich wie Upstream.
- `PartyPackets` `RolesDesired`, `SpellPackets` `SpellVisualLoadScreen` (`IsTransfer`), `PlayerData` (Umbenennung
  `IsPartyMemberChangesMaskSkipped`, Wert `false` → gleiche Bytes): nur Umbenennungen, Layout gleich.

## SQL

- `sql/custom/auth/2026_11_21_00_auth_classic_70575_after_upstream_12_1_5.sql`: Upstream 2026_10_23_00 macht Build 70575
  zu Retail 12.1.5 und legt 7 Retail-Auth-Keys an. 70575 ist aber auch der Forever-Client 1.60.1.70575: Auf bestehenden DBs
  würde die Zeile überschrieben, und mit Key wird der Digest geprüft und der Classic-Client abgewiesen. Die Datei setzt
  1.60.1 wieder und löscht die Keys für 70575. Realms sind nicht betroffen (geprüft: kein Forever-Realm steht auf einem
  der Retail-Builds aus den Upstream-`UPDATE realmlist`).
- `sql/custom/hotfixes/2026_11_21_00_hotfixes_upstream_12_1_5_column_names.sql`: kopiert die `Field_12_1_5_69594_*`-Spalten
  in die Upstream-Spalten (von upstream `hotfixes/2026_10_14_00` angelegt). Die alten Spalten bleiben, weil
  `2026_11_07_40`/`2026_11_10_80` sie namentlich beschreiben und der Updater bei Kaskaden-Reapply auch diese Datei
  wiederholt (geprüft: 70840 + 70888 + diese Datei erneut eingespielt, Werte gleich).
- Spaltenlisten: Kein Custom-Insert in die von Upstream geänderten Tabellen ohne Spaltenliste; die beiden Live-Push-Dateien
  benutzen Spaltenlisten, die weiter existieren. Upstream `character_aura`/`pet_aura` (`dstLocation*`), `characters`
  (`lastSummonedBattlePet`), `item_loot_items` (Primärschlüssel) kollidieren mit keiner Custom-Datei.

## Weitere stille Änderungen (geprüft)

- **Mirror-Timer** (270f1397ac, 34cd48e6f9, 7fd1b81054): Forever hat ihn nie angefasst → Upstream übernommen;
  `StartMirrorTimer::Write` schreibt dieselbe Feldfolge. Neu: `MirrorTimer.cpp` (CMake-Neulauf nötig).
- **Cast-Zeit-Berechnung** (8b54039f30): per Weiche zurück (s. o.).
- **ProducerConsumerQueue/LockedQueue/MapUpdater** (fc15326fa2, eb6abc37cc, 19f2f4af7d, 9477da4331): Forevers
  `MapUpdater.cpp` (SEH-/Exception-Schutz, Tick-Statistik) ist sauber mit Upstreams atomic-wait-Version gemergt;
  `update_finished()` wird weiter in jedem Pfad aufgerufen. Kein weiterer Forever-Code benutzt die entfernten
  Queue-Methoden (Build sauber).
- **MAKE_PAIR → std::pair** (3a89e8c80c): Forever benutzt `MAKE_PAIR16/64` nur in eigenen Containern
  (`_creatureClassicClassLevelStatsStore`, Battle.net-Methodentypen); keine Berührung mit den umgestellten Upstream-Maps.
- **Aura-Umbenennungen** (e3916b2adc): `SPELL_AURA_MOD_CASTING_SPEED` bezeichnet jetzt 65 (früher 355). Forever-Code
  benutzte den alten Namen nirgends. Angepasst: Warchief's Blessing (193 → `MOD_MELEE_RANGED_CASTING_HASTE`), AQ-Käfer
  (65), Köcher-Haste 557 → `HandleModRangedHasteNoRegen` (identischer Körper zum alten `HandleAuraModRangedHaste`).
- `GameObject::CreateGameObject` hat einen neuen Parameter `InitialPhaseShift` (39609ed894): 5 Forever-Aufrufe (AB-Buffs,
  WSG-Flagge, AQ20 Kristall/Tür, Kultivierung) mit `InitialPhaseShift()` = altes Verhalten.
- `PacketUtilities.h` (Inplace-Arrays reservieren die volle Kapazität), `CombatPackets` (Umordnung), `PetitionPackets`
  (neues, gesperrtes Paket): keine Änderung auf der Leitung.
- `AuraDataInfo.DstLocation` wird jetzt gefüllt (c8c3514884): Das Feld wurde schon immer geschrieben, nur die Werte sind
  jetzt gesetzt.

## Nicht belegt / offene Punkte

- **Tests des Forks:** `doc/classic-70291-protocol.md` nennt `tests/game/ClassicOpcodeTable.cpp`,
  `ClassicPartyUpdateLayout.cpp` und `ClassicFeatureStatusLayout.cpp`. Die gibt es in diesem Repository nicht und gab es
  in keinem Commit. Ersatz für den Opcode-Teil ist `ClassicOpcodeDump`. Party-Update- und Feature-Status-Layout sind
  nur per Code-Review abgesichert (Party: nur Umbenennung `RolesDesired`, PhaseFlags unverändert `uint8`;
  FeatureSystemStatus: Weiche s. o.).
- **Haste-Umbau (übernommen):** Zauber-Haste und Zaubergeschwindigkeit sind jetzt getrennt (`ModSpellHaste` ändert sich nicht
  mehr durch Aura 65 usw.), Nahkampf-/Fernkampf-Haste schreiben `ModHasteRegen`. Die Server-Regeneration ist per Weiche
  wie vorher; die UpdateField-Werte `ModSpellHaste`/`ModHasteRegen`/`ModCastingSpeedNeg`, die der Classic-Client bekommt,
  können aber von vorher abweichen. Ob der Classic-Client sie für GCD oder Energievorhersage nutzt, ist nicht belegt.
- **Bewegungstempo-Umbau (übernommen):** `MOVE_WALK` wird nicht mehr durch Auren verändert, Stapelboni sind additiv,
  `SPEED_LIMIT_*`/`SET_SPEED` neu. Für Classic-Mounts, Sprint, Aspekte, Verlangsamungen und den Geist-Perk ist das nicht
  im Spiel geprüft.
- **Battle-Pet-Persistenz** über Relog (2ae8e29d6c) ist neues Verhalten auch für Classic-Haustiere.
- `PowerTypeFlags`, Familienflag von Auto Shot (75), Bedeutung von Gildenrecht 0x40 und ob der Classic-Client Links im
  Post-Text schickt: Die Classic-Daten bzw. der Client wurden nicht geprüft; deshalb jeweils das alte Verhalten per
  Weiche behalten.
- **World-Custom-SQL nicht wiederholbar (bestehendes Problem, nicht durch den Merge):** Beim erneuten Einspielen aller
  World-Custom-Dateien scheitern einige an doppelten Schlüsseln, weil sie Zeilen verschieben, die eine frühere Datei bei
  ihrem erneuten Lauf wieder anlegt (z. B. `2026_10_27_07_world_jorel_windsinger_gossip.sql`, `conditions`;
  `2026_10_27_72_world_azeroth_objects_node_pools.sql`, `pool_members`). Spaltenfehler (`Unknown column`,
  `Column count`) traten nicht auf. Nicht geändert, weil jede Änderung an einer angewendeten Custom-Datei auf allen
  bestehenden DBs ein Kaskaden-Reapply auslöst. Vollständige Liste (Upgrade-DB, alle Custom-Einträge aus `updates`
  gelöscht, mit dem Stufe-2-Server neu eingespielt; jede scheiternde Datei als angewendet markiert und weiter):

  | Datei | Fehler | Ursache |
  |---|---|---|
  | `world/2026_10_27_07_world_jorel_windsinger_gossip.sql` | 1062 `conditions` | verschiebt Conditions auf SourceEntry 0, die `2026_10_05_01` beim Wiederholen neu anlegt |
  | `world/2026_10_27_72_world_azeroth_objects_node_pools.sql` | 1062 `pool_members` | nicht wiederholbar |
  | `world/2026_11_09_48_world_forever_commerce_authority_alliance_favor.sql` | 1062 `npc_vendor` | nicht wiederholbar |
  | `world/2026_11_12_07_world_forever_junior_gathering_trainers_menu.sql` | 1062 `creature_trainer` | nicht wiederholbar |
  | `world/2026_11_16_67_world_local_respawn_open_world.sql` | 1062 `spawn_group_template` | nicht wiederholbar |
  | `world/2026_11_16_70_world_local_whispering_forest_longtooth_horror.sql` | 3819 `wf035_unexpected_world_data` | eigene Wache gegen unerwartete World-Daten (gewollt) |
  | `hotfixes/2026_10_31_00_hotfixes_spell_duration_per_level.sql` | 1060 `DurationPerLevel` | `ADD COLUMN` ohne Prüfung, laut Kopf „Applied once“ |

  Alle übrigen Custom-Dateien (Auth 46, Characters 15, World 836, Hotfixes 87) liefen fehlerfrei erneut durch.
- Upstream-World-Updates (Retail-Inhalte wie Stockade-Loot und Orgrimmar-NPCs) werden wie bisher auch auf die Classic-World
  angewendet; die Inhalte wurden nicht einzeln geprüft.
- Kein Test mit einem echten Forever-Client und ohne Client-Daten kein vollständiger Serverstart: Die Prüfung endet
  nach den DB-Updates beim Laden der Maps.
- `tests/headless` (`HEADLESS_TESTS`) ist nicht gebaut (Standard aus, braucht einen laufenden Test-Realm).

## Checkliste für den manuellen Test mit dem Forever-Client

Vorher: worldserver einmal mit dem neuen Build starten (Upstream-SQL + 2 neue Custom-Dateien), bnetserver neu starten.
Wenn möglich einen 70707- und einen 70959-Client (beide Server-Nummernregeln) und einen 70575-Client (Auth-Fix) nehmen.

- [ ] **Login**: 70575-Client kommt an der Realm-Auswahl vorbei (kein `ERROR_BAD_VERSION`; Log ohne „Missing client build
      auth key … digest“ mit Fehler), 70707/70959 normal.
- [ ] **Charakterliste**: Liste erscheint, Erstellen/Löschen/Umbenennen, Feature-Status (kein „Verify your age“, Chat frei).
- [ ] **Welt betreten / Bewegung**: Laufen, Rückwärts, Schwimmen, Springen; Reittier (60 %/100 %), Sprint, Aspekt des
      Geparden/Rudels, Verlangsamung (Frostbolt, Hamstring), Gehen (`/walk`); Geist nach dem Tod (Tempo mit/ohne Perk
      „The Quick and the Dead“); Begleiter/Pet folgt ohne Ruckeln.
- [ ] **Zauber**: Zauber mit Zauberzeit, Unterbrechung, Auto Shot (Wind-up 0,5 s, Bewegung pausiert), Aimed Shot / Werfen
      (Zauberzeit wie vorher inkl. +0,5 s), Köcher-Haste, Thunder Clap (als Debuff), Warchief's Blessing, Spell-Miss im
      Kampflog, GCD unter Haste-Buffs.
- [ ] **Lebens-/Manaanzeige**: Leben/Mana/Wut/Energie aktualisieren sich; Energie-Tick unter Haste (Klingenwirbel) wie
      vorher; Wiederbeleben (Geistheiler, Seelenstein, Zauber): Mana/Energie/Wut danach wie vorher.
- [ ] **Atem-Timer**: Atemleiste unter Wasser, Ablauf, Pause/Fortsetzen, Ertrinken; Erschöpfung am Kartenrand.
- [ ] **Gruppe**: Einladen, Party-Frames, Rollen, Bereitschaftscheck, Phasen-Info der Mitglieder, Plündern.
- [ ] **Gilde**: Gründen (Petition kaufen/unterschreiben/ablehnen: Ablehnung erzeugt keine Nachricht), Rang hinzufügen
      (Rechte wie vorher, Mitglied kann austreten), Gildenfenster ohne „Guild Challenge“-Meldung, Gildenchat.
- [ ] **Chat**: Sagen, Flüstern, Kanäle, `/who` mit mehreren Wörtern (bis 7) und Zonen.
- [ ] **Händler**: Kaufen (zu wenig Geld → Fehlermeldung am richtigen Slot), Verkaufen, Rückkauf, Reparieren.
- [ ] **Bank**: Bankier, Innkeeper-Bank mit Perk „Personal Banking“, Taschenplätze.
- [ ] **Post**: Senden mit Betreff/Text (auch mit Item-Link im Text), Nachnahme, Anhänge, Empfang.
- [ ] **Auktionshaus**: Suchen, Bieten, Einstellen, Abbrechen, Post bei Ablauf.
- [ ] **BG-Warteschlange**: WSG/AB/AV anmelden (auch mit Bots), Einladung annehmen/ablehnen, Eintritt, Buffs in AB,
      Flagge fallen lassen in WSG, „All Arenas“.
- [ ] **Instanz**: Dungeon betreten während eines Bosskampfs (muss gehen), Raid während Encounter (gesperrt), Dungeon-Finder-
      Vorschlag (Rollen-Popup), Instanz-Reset, AQ20-Kristalle/Tür.
- [ ] **Hardcore**: Tod ohne Wiederbelebung, Anzeige.
- [ ] **Camping**: Ausloggen im Gasthaus/Zelt, Erholungsbonus.
- [ ] **Stall**: Stallmeister, Stallplatz kaufen (`CMSG_BUY_STABLE_SLOT`, jetzt Core 0x3D0311), Pet einlagern/holen,
      Pet nach Relog (4 s verzögert) wieder da.
- [ ] **Munition**: Munition setzen (`CMSG_SET_AMMO`), Verbrauch, Auto Shot ohne Munition stoppt mit Meldung.
- [ ] **Log**: `DBErrors.log` leer, keine „wrong opcode“-Häufung, keine Client-Fehlerdatei (Jam*-Asserts).
