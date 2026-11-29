"""Explanations for the ⓘ buttons of the variant matrix page (German UI text).

GLOSSARY = {key: {'t': title, 'd': explanation}}; the page gets it as D.glossary and info(key) shows it in the shared
tooltip. Key families: st.<status> (render.STATUS_META), var.<variant>, area.<area>, col.*, ui.* (page controls),
tier.<signal tier> (sources.SIGNALS), fd.* (Forever-Daten terms), v.<verdict> and f.<field> (tools/forever_data/check.py),
src.<source>. Keep the meanings in sync with sources.py, check.py and the README files when those change.
"""

GLOSSARY = {
    # ---------------------------------------------------------------------------------------------- statuses
    'st.confirmed': {'t': 'bestätigt', 'd': 'Der Wert stimmt mit dem Original überein. Belegt durch die Client-DB2, '
                     'den offiziellen DBCache.bin, einen Blizzard-Push oder -Post, einen Sniff des offiziellen Servers '
                     'oder zwei unabhängige Forever-Quellen.'},
    'st.determined': {'t': 'ermittelt', 'd': 'Nur eine Forever-Community-Quelle (z. B. ForeverDB oder Wowhead Forever) '
                      'oder nur ein Spielerbericht stützt den Wert. Für „bestätigt“ fehlt eine zweite unabhängige '
                      'Quelle oder der Client.'},
    'st.partial': {'t': 'teilweise', 'd': 'Ein Teil ist umgesetzt, ein Teil fehlt: z. B. eine Hotfix-Welle, von der '
                   'nur einige Records importiert sind, oder eine Quest-Zone, der nur Kartenmarkierungen fehlen.'},
    'st.reference': {'t': 'Vanilla-Referenz', 'd': 'Der Wert stammt aus Vanilla-Daten (VMaNGOS, CMaNGOS, 1.12, 3.3.5). '
                     'Das ist keine Forever-Evidenz: Forever kann davon abweichen.'},
    'st.assumed': {'t': 'selbst gesetzt', 'd': 'Der Wert wurde von Hand gesetzt, geschätzt oder ist ein Platzhalter. '
                   'Er braucht noch eine Forever-Quelle.'},
    'st.upstream': {'t': 'upstream', 'd': 'Unverändertes TrinityCore-Verhalten (Retail-Regeln, upstream/TDB), z. B. '
                    'eine Forever-Regel, deren Code dem Retail-Code gleicht. Zählt im Fortschritt wie bestätigt.'},
    'st.missing': {'t': 'offen / fehlt', 'd': 'Hier fehlt etwas: keine Forever-Implementierung, eine Hotfix-Welle '
                   'nicht importiert, eine Quest mit harter Datenlücke.'},
    'st.unknown': {'t': 'ungeprüft', 'd': 'Der Text nennt keine Quelle, oder es hat noch niemand geprüft. Kein Fehler, '
                   'aber auch kein Beleg.'},
    'st.na': {'t': 'n/a', 'd': 'Trifft auf diese Variante nicht zu (z. B. Retail bei Classic-Quests, oder eine geplante '
              'Variante). Zählt nicht im Fortschritt.'},
    'st.info': {'t': 'Wert', 'd': 'Die Zeile zeigt nur einen Wert (Config-Schlüssel, Tabellenzähler, Inventar) ohne '
                'Bewertung. Zählt nicht im Fortschritt.'},

    # ---------------------------------------------------------------------------------------------- variants
    'var.retail': {'t': 'Retail (upstream)', 'd': 'Der Kern mit Game.Ruleset = retail und dem Retail-Protokoll, also '
                   'TrinityCore-Verhalten. Noch kein eigener Realm; die Spalte zeigt, dass Forever-Änderungen Retail '
                   'nicht berühren.'},
    'var.forever': {'t': 'WoW Forever 1.60.1', 'd': 'Ruleset forever mit dem Classic-Protokoll für den '
                    'WoW-Forever-Client. Hier steckt der eigentliche Fortschritt: wie viel mit offiziellen '
                    'Forever-Daten belegt ist.'},
    'var.classic': {'t': 'Classic (geplant)', 'd': 'Platz für eine spätere Classic-Variante. Es gibt weder Ruleset '
                    'noch Protokoll, deshalb ist jede Zelle n/a.'},

    # ---------------------------------------------------------------------------------------------- areas
    'area.Regeln': {'t': 'Regeln', 'd': 'Jede Methode der Ruleset-Schnittstellen (src/server/game/Rules/*Rules.h) mit '
                    'ihrer Forever- und Retail-Implementierung. Der Status kommt aus den Kommentaren der '
                    'Forever-Implementierung; „upstream“, wenn ihr Code dem Retail-Code gleicht.'},
    'area.Code-Weichen': {'t': 'Code-Weichen', 'd': 'Dateien außerhalb von Rules/, die mit sRuleset, IsClassicClient() '
                          'oder ClassicSpellData() verzweigen. Nur ein Inventar (Wert), keine Bewertung.'},
    'area.Skripte': {'t': 'Skripte', 'd': 'Spell-, Kreatur- und Objektskripte unter src/server/scripts/Custom/Classic/. '
                     'Der Status kommt aus den Kommentaren der Datei.'},
    'area.SQL': {'t': 'SQL', 'd': 'Jede Datei in sql/custom/<db>/: Status aus Kopfkommentar und Commit-Betreff, pro '
                 'Instanz außerdem angewendet / ausstehend / seit dem Anwenden geändert (aus der updates-Tabelle).'},
    'area.Hotfix-Pushes': {'t': 'Hotfix-Pushes', 'd': 'Blizzards Hotfix-Wellen (Push-IDs) aus den offiziellen '
                           'DBCache.bin-Dateien. Jeder Record wird gegen Client-DB2 und unser Hotfixes-DB geprüft: '
                           'alle erledigt = bestätigt, teilweise = gemischt, keiner = offen.'},
    'area.Config': {'t': 'Config', 'd': 'Werte aus worldserver.conf / bnetserver.conf jeder Instanz, die vom .conf.dist '
                    'abweichen oder in variants.yaml gelistet sind. Nur Werte; Passwörter sind geschwärzt.'},
    'area.Hotfix-Blöcke': {'t': 'Hotfix-Blöcke', 'd': 'hotfix_data gruppiert in ID-Blöcke zu je 1000: Zeilen, Status, '
                           'VerifiedBuild und falsche UniqueIds. Hilft, Kollisionen neuer ID-Blöcke zu vermeiden.'},
    'area.Tabellen': {'t': 'Tabellen', 'd': 'Zeilenzahlen der server-seitigen Tabellen aus variants.yaml '
                      '(classic_*, serverside_*, account-weite Tabellen). Nur Werte.'},
    'area.Quests': {'t': 'Quests', 'd': 'Eine Zeile pro Quest mit einem Befund des Quest-Sweeps (fehlender Abgeber, '
                    'Ziel, Gegenstand, Kartenbereich …). Quests ohne Befund stehen nur in ihrer Zonenzeile; '
                    'automatisch wird hier nie etwas bestätigt.'},
    'area.Quests (Zonen)': {'t': 'Quests (Zonen)', 'd': 'Der Quest-Sweep pro Zone bzw. Questkategorie: geprüfte Quests '
                            'und Quests mit Befund. Ohne gefundene Lücke bleibt die Zone „ungeprüft“, nicht '
                            '„bestätigt“.'},
    'area.Inhalt': {'t': 'Inhalt', 'd': 'Zähler aus der Welt-DB jeder Instanz: Quests, Classic-Stufen, quest_poi, '
                    'Spawns, Loot-Tabellen, Händler, SmartAI. Nur Werte.'},
    'area.Forever-Daten': {'t': 'Forever-Daten', 'd': 'Die gespeicherten Ergebnisse von ./trinity-cli data check '
                           '(ForeverDB, Wowhead Forever und Client gegen unseren Kern). Nur Werte, zählt nicht im '
                           'Fortschritt; die Matrix prüft nie selbst und geht nicht ins Netz.'},
    'area.Manuell': {'t': 'Manuell', 'd': 'Einträge aus doc/matrix/verification.yaml, die kein Sammler kennt, z. B. '
                     'eine Questkette oder ein Dungeon, mit von Hand gesetztem Status.'},

    # ---------------------------------------------------------------------------------------------- columns / page
    'col.merkmal': {'t': 'Merkmal', 'd': 'Was die Zeile beschreibt: eine Regel-Methode, eine Datei, ein SQL-Update, '
                    'eine Hotfix-Welle, einen Config-Schlüssel, eine Quest … Darunter Kurzbeschreibung und '
                    'Themen-Tags; ein Klick öffnet die Details.'},
    'col.bereich': {'t': 'Bereich', 'd': 'Aus welchem Sammler die Zeile stammt (Regeln, SQL, Hotfix-Pushes, Quests …). '
                    'Jeder Bereich erkennt seinen Status auf eigene Weise, siehe die ⓘ der Bereiche.'},
    'ui.kpi': {'t': 'Fortschritt', 'd': 'Anteil der Zeilen mit „bestätigt“ oder „upstream“ an allen bewertbaren Zeilen '
               'dieser Variante. n/a und reine Werte zählen nicht mit.'},
    'ui.bar': {'t': 'Statusbalken', 'd': 'Verteilung der bewertbaren Zeilen auf die Status, in den Farben der Legende. '
               'Mit der Maus über einem Abschnitt stehen Anzahl und Anteil.'},
    'ui.areas': {'t': 'Bereiche', 'd': 'Fortschritt pro Bereich: bestätigt + upstream / bewertbar. Ein Klick auf den '
                 'Namen filtert die Tabelle auf diesen Bereich und diese Variante.'},
    'ui.legend': {'t': 'Legende', 'd': 'Die Status einer Zelle mit Farbe und Symbol. 🎮 heißt im Spiel getestet, ✋ '
                  'manuell gesetzt (verification.yaml), ⚑ es gibt einen Hinweis.'},
    'ui.row': {'t': 'Zeile', 'd': 'Eine Zeile ist ein Merkmal des Kerns (Regel, Datei, Welle, Quest …).'},
    'ui.cell': {'t': 'Zelle', 'd': 'Eine Zelle ist der Status dieses Merkmals in einer Variante, darunter der Wert '
                'oder der Zustand pro Instanz.'},
    'ui.f.area': {'t': 'Filter Bereich', 'd': 'Nur Zeilen dieses Bereichs zeigen.'},
    'ui.f.variant': {'t': 'Filter Variante', 'd': 'Status-, Quellen- und Hinweisfilter nur auf die Zellen dieser '
                     'Variante anwenden; Zeilen ohne Zelle in ihr fallen weg.'},
    'ui.f.status': {'t': 'Filter Status', 'd': 'Nur Zeilen, bei denen eine (gefilterte) Zelle diesen Status hat. '
                    '„nicht bestätigt“ = alles außer bestätigt, upstream, n/a und Wert.'},
    'ui.f.signal': {'t': 'Filter Quelle', 'd': 'Nur Zeilen, deren Text diese Quelle nennt (Quellen-Signal, z. B. '
                    'DBCache, ForeverDB, VMaNGOS). Ein Signal ist eine Texterkennung, kein Beweis.'},
    'ui.f.tag': {'t': 'Filter Thema', 'd': 'Nur Zeilen mit diesem Themen-Tag (z. B. Klasse, Tabelle, Datenbank). '
                 'Gelistet sind Tags, die mindestens zweimal vorkommen.'},
    'ui.f.q': {'t': 'Suche', 'd': 'Volltextsuche über ID, Titel, Beschreibung, Tags, Datei, Werte und Begründungen. '
               'Mehrere Wörter müssen alle vorkommen.'},
    'ui.f.manual': {'t': 'nur manuell', 'd': 'Nur Zeilen mit einem Eintrag in doc/matrix/verification.yaml (✋), der '
                    'den automatisch erkannten Status ersetzt.'},
    'ui.f.flags': {'t': 'nur mit Hinweis', 'd': 'Nur Zeilen mit einem Hinweis ⚑ (z. B. selbst gesetzte Teile, PTR, '
                   'Spielerbericht) oder den Tags „gemeinsam?“ / „DDL“.'},
    'ui.auto': {'t': 'Erkennung', 'd': '„automatisch“: der Status kommt aus einer Texterkennung (Kopfkommentar, '
                'Kommentar, Commit) oder einem Datenvergleich. „manuell“: ein Eintrag in verification.yaml ersetzt '
                'ihn; der automatische Status steht dann daneben.'},
    'ui.reason': {'t': 'Begründung', 'd': 'Warum die Zelle diesen Status hat, z. B. welche Quellen der Text nennt oder '
                  'wie viele Records einer Welle erledigt sind.'},
    'ui.signals': {'t': 'Quellen-Signale', 'd': 'Welche Quellen im Text der Zeile erkannt wurden, nach Stufe: '
                   'Client/Blizzard belegt allein, zwei Forever-Community-Quellen zusammen, Vanilla-Referenzen nie. '
                   'Es ist eine Texterkennung: sie liest, was dasteht, nicht ob es stimmt.'},
    'ui.evidence': {'t': 'Belege', 'd': 'Commits, Dateien, Push-IDs oder Links aus verification.yaml, die den Status '
                    'stützen.'},
    'ui.instances': {'t': 'Instanzen', 'd': 'Der Zustand pro laufender Instanz (z. B. TS1), etwa ob eine SQL-Datei '
                     'angewendet, ausstehend oder seit dem Anwenden geändert ist.'},
    'ui.ingame': {'t': 'im Spiel getestet', 'd': 'Ein Test im Spiel gegen den offiziellen Realm, eingetragen in '
                  'verification.yaml (Datum, Tester, Ergebnis).'},
    'ui.flags': {'t': 'Hinweise', 'd': 'Auffälligkeiten der Erkennung: selbst gesetzte Teile neben einer Quelle, PTR, '
                 'nur Spielerbericht, Test laut Text. Sie ändern den Status nicht, sind aber zu prüfen.'},
    'ui.details': {'t': 'Details', 'd': 'Was der Sammler zu dieser Zeile gefunden hat: Kopfkommentar, Code, Records '
                   'einer Welle, Werte pro Instanz.'},
    'ui.history': {'t': 'Verlauf', 'd': 'Was sich an dieser Zeile seit dem letzten Lauf im selben Modus geändert hat: '
                   'Status alt → neu, neue oder entfernte Zeile, geänderter Wert.'},
    'ui.yaml': {'t': 'Eintrag für verification.yaml', 'd': 'Eine Vorlage zum Kopieren: Status, Quelle und nach dem '
                'Test im Spiel ingame ausfüllen und in doc/matrix/verification.yaml einfügen. Der manuelle Eintrag '
                'gewinnt immer gegen die automatische Erkennung.'},
    'ui.changes': {'t': 'Seit dem letzten Lauf', 'd': 'Statuswechsel, neue, entfernte Zeilen und Wertänderungen '
                   'gegenüber dem neuesten früheren Snapshot desselben Modus, nach Bereich gruppiert.'},
    'ui.trend': {'t': 'Trend', 'd': 'Der Fortschritt (bestätigt + upstream / bewertbar) über die gespeicherten Läufe '
                 'desselben Modus; mit der Maus stehen Datum, Commit und Wert.'},

    # ---------------------------------------------------------------------------------------------- signal tiers
    'tier.client': {'t': 'Client / Blizzard', 'd': 'Client-DB2, offizieller DBCache.bin, Blizzard-Push oder -Post, '
                    'Sniff des offiziellen Servers: belegt allein „bestätigt“.'},
    'tier.community': {'t': 'Forever-Community', 'd': 'ForeverDB, Wowhead Forever, QuestieDB, wowforevertalents, '
                       'wowsims: eine Quelle ergibt „ermittelt“, zwei unabhängige „bestätigt“.'},
    'tier.report': {'t': 'Spielerbericht', 'd': 'Discord- oder GitHub-Bericht: das Verhalten wurde beobachtet, der '
                    'Wert ist damit nicht belegt („ermittelt“).'},
    'tier.reference': {'t': 'Vanilla-Referenz', 'd': 'VMaNGOS, CMaNGOS, 1.12, 3.3.5: keine Forever-Evidenz.'},
    'tier.upstream': {'t': 'upstream', 'd': 'TrinityCore upstream / TDB.'},
    'tier.assumed': {'t': 'selbst gesetzt', 'd': 'Der Text sagt selbst, dass der Wert geschätzt, von Hand geschrieben '
                     'oder ein Platzhalter ist.'},

    # ---------------------------------------------------------------------------------------------- Forever-Daten
    'fd.entity': {'t': 'Entität', 'd': 'Ein geprüftes Objekt: bei Quests eine Quest, bei NPCs ein NPC, bei Loot ein NPC '
                  '(mit einem Befund pro Gegenstand), bei deutschen Texten eine Quest, bei Lücken eine fehlende ID '
                  '(Quest, NPC, Objekt oder Gegenstand). Jede Entität hat einen Befund pro geprüftem Feld.'},
    'fd.finding': {'t': 'Befund', 'd': 'Der Vergleich eines Feldes (z. B. Stufe, Questgeber, Drop-Chance) zwischen '
                   'unserem Kern und ForeverDB, Wowhead Forever und dem Client, mit einem Verdict. QuestieDB und '
                   'WarcraftDB werden nur nachgeschlagen und ändern das Verdict nie.'},
    'fd.actionable': {'t': 'umsetzbar', 'd': 'Der Befund erreicht die Beleglatte aus AGENTS.md und unser Wert fehlt '
                      'oder weicht ab: zwei unabhängige Quellen (ForeverDB und Wowhead) belegen den Wert oder der '
                      'Client; bei deutschen Texten reicht de.wowhead oder der Client; bei Loot haben beide Quellen '
                      'mindestens 50 Stichproben, ihre 99-%-Intervalle überlappen und unsere Chance liegt außerhalb. '
                      'Ein Hinweis zum Prüfen, kein bestätigter Fehler.'},
    'fd.verdicts': {'t': 'Verdicts', 'd': 'Das Urteil pro Entität ist das erste Verdict ihrer Befunde in dieser '
                    'Reihenfolge: fehlt bei uns, außerhalb des Intervalls, weicht ab, deutscher Text fehlt / weicht '
                    'ab, Quellen uneins, nur bei uns, eine Quelle, zu wenig Stichproben, kein deutscher Quelltext, '
                    'stimmt überein, keine Daten. Darum ist „eine Quelle“ häufig: ein einziges Feld mit nur einer '
                    'Quelle reicht. Die Farbe ist der vorgeschlagene Matrix-Status.'},
    'fd.trend': {'t': 'Verlauf', 'd': 'Die Zahl der umsetzbaren Befunde dieser Art über die bisherigen Matrix-Läufe. '
                 'Sinkt sie, wurden Lücken geschlossen; ± zeigt die Änderung zum letzten Lauf.'},
    'fd.age': {'t': 'Alter', 'd': 'Wie alt die gespeicherte Prüfdatei ist. Ab der Grenze von --forever-data-max-age '
               '(Standard 7 Tage) erscheint ⚠: die Prüfung neu laufen lassen, dann die Matrix neu erzeugen.'},
    'fd.check': {'t': 'Prüfung', 'd': 'Der Befehl, der die gespeicherte Datei erneuert (./trinity-cli data check '
                 '<Art> --all --save). Die Matrix selbst prüft nie und geht nicht ins Netz.'},
    'fd.top': {'t': 'Liste der umsetzbaren Befunde', 'd': 'Die umsetzbaren Befunde einer Art, sortiert wie check '
               '(Verdict-Priorität, dann Feld, dann ID), bis --forever-data-top (Standard 1000) mitgenommen. Was '
               'darüber hinausgeht, zeigt ./trinity-cli data check show <Art> --actionable. Ein Status-Chip mit ✋: '
               'es gibt schon einen Eintrag fdata.<Art>.<ID> in verification.yaml.'},
    'fd.gaps_overlap': {'t': 'Lücken und „existiert“', 'd': 'check gaps listet IDs, die ForeverDB (mit Forever-Beleg) '
                        'oder eine gecrawlte Wowhead-Seite kennt und die uns fehlen (Quest ohne '
                        'quest_template_classic_level, NPC ohne creature_template, Objekt ohne gameobject_template, '
                        'Gegenstand nicht in ItemSparse). Für Quests und NPCs ist das dieselbe Lücke wie der Befund '
                        '„existiert – fehlt bei uns“ unter Quests bzw. NPCs: nur einmal bearbeiten. Objekte und '
                        'Gegenstände stehen nur hier.'},
    'fd.support': {'t': 'Welche Quelle bestätigt was', 'd': 'Pro Quelle: bei wie vielen Befunden ihr Wert den '
                   'erwarteten Wert stützt (bestätigt), ihm widerspricht oder fehlt (keine Daten). Erwartet ist bei '
                   '„fehlt bei uns“ / „weicht ab“ der Wert der Quellen, sonst unser Wert. Umschaltbar zwischen den '
                   'umsetzbaren und allen Befunden.'},
    'fd.combos': {'t': 'Belegt durch', 'd': 'Welche Quellen zusammen den Beleg eines umsetzbaren Befunds bilden '
                  '(evidence von check.py), z. B. „ForeverDB + Wowhead“. Der Client allein reicht auch.'},
    'fd.lookup': {'t': 'Nachschlage-Quellen', 'd': 'QuestieDB und WarcraftDB sind nur zum Nachschlagen: sie zählen nie '
                  'als Beleg, machen nichts umsetzbar und werden nie in SQL kopiert; ≈ heißt, sie passen zum '
                  'erwarteten Wert, ≠ sie passen nicht.'},
    'fd.badges': {'t': 'Quellen-Zeichen', 'd': '✓ bestätigt den erwarteten Wert, ✗ widerspricht, – hat keinen Wert, ≈ '
                  'bzw. ≠ Nachschlage-Quelle passt bzw. passt nicht. „kein Beleg“: der Wert ist da, zählt aber '
                  'nicht (z. B. der QuestV2-Eintrag des Clients bei „existiert“).'},
    'fd.expected': {'t': 'erwartet', 'd': 'Der Wert, den die Belegquellen nennen (bei „fehlt bei uns“, „weicht ab“ '
                    'und deutschen Texten); bei Loot der zusammengefasste gemessene Wert als Vorschlag.'},
    'fd.matches_ours': {'t': 'gleich unserem Wert', 'd': 'Diese Quelle nennt genau unseren Wert (z. B. eine '
                        'unvollständige ForeverDB-Liste der Questgeber), check.py zählt sie trotzdem als Beleg, weil '
                        'sie zur Liste der anderen Quelle passt. Der Befund beruht dann praktisch nur auf der anderen '
                        'Quelle: besonders gründlich prüfen.'},
    'fd.ev_flag': {'t': 'zählt als Beleg', 'd': 'Ob check.py den Wert dieser Quelle für die Beleglatte zählt. '
                   'QuestieDB/WarcraftDB nie, der Client bei „existiert“ nicht (er liefert auch unbenutzte Quests).'},
    'fd.layer': {'t': 'QuestieDB-Ebene', 'd': '„trace“ = von Spielern aufgezeichnet, „generated“ = aus Wowhead '
                 'erzeugt (zählt darum mit Wowhead als eine Gruppe).'},

    # ---------------------------------------------------------------------------------------------- verdicts
    'v.agree': {'t': 'stimmt überein', 'd': 'Unser Wert stimmt mit zwei oder mehr Quellen (oder dem Client) überein.'},
    'v.single_source': {'t': 'eine Quelle', 'd': 'Unser Wert stimmt mit der einzigen Quelle überein, die einen Wert '
                        'hat. Unter der Beleglatte: entspricht „ermittelt“.'},
    'v.missing_in_ours': {'t': 'fehlt bei uns', 'd': 'Die Quellen haben es, wir nicht (oder nicht als aktiven '
                          'Forever-Inhalt).'},
    'v.ours_differs': {'t': 'weicht ab', 'd': 'Die Quellen stimmen überein, unser Wert ist ein anderer. Bei Teillisten '
                       '(Questgeber, Ziele …) zählen nur die Quellen als Beleg, deren Wert nicht zu unserem passt. Bei '
                       '„existiert“: wir haben die ID aktiv, die Quellen sagen, es gibt sie in Forever nicht.'},
    'v.sources_disagree': {'t': 'Quellen uneins', 'd': 'Die Quellen widersprechen sich; unser Wert passt vielleicht zu '
                           'einer von ihnen (siehe Notiz). Nicht umsetzbar, bis eine weitere Quelle entscheidet.'},
    'v.only_in_ours': {'t': 'nur bei uns', 'd': 'Wir haben es, keine Quelle kennt es. Kann eigener Inhalt sein oder '
                       'etwas, das in Forever nicht existiert.'},
    'v.no_data': {'t': 'keine Daten', 'd': 'Keine Quelle hat einen Wert, oder er lässt sich nicht abbilden (siehe '
                  'Notiz).'},
    'v.low_samples': {'t': 'zu wenig Stichproben', 'd': 'Loot: keine Messung mit mindestens 50 Stichproben. Wird '
                      'nicht beurteilt.'},
    'v.ours_outside_interval': {'t': 'außerhalb des Intervalls', 'd': 'Loot: unsere Chance liegt außerhalb des '
                                '99-%-Wilson-Intervalls mindestens einer Forever-Messung mit 50 oder mehr '
                                'Stichproben. Umsetzbar erst, wenn beide Quellen so gemessen haben.'},
    'v.de_missing_in_ours': {'t': 'deutscher Text fehlt', 'd': 'de.wowhead (oder der Client) hat einen deutschen Text, '
                             'wir haben keinen.'},
    'v.de_differs': {'t': 'deutscher Text weicht ab', 'd': 'Unser deutscher Text unterscheidet sich (nach '
                     'Normalisierung) von de.wowhead.'},
    'v.de_no_source': {'t': 'kein deutscher Quelltext', 'd': 'Wir haben einen deutschen Text, aber es gibt keine '
                       'deutsche Quelle (keine de.wowhead-Seite oder leeres Feld).'},
    'v.de_objective_missing_in_ours': {'t': 'deutsches Questziel fehlt', 'd': 'de.wowhead hat für dieses Questziel '
                                       '(quest_objectives) einen deutschen Text, wir haben keine deDE-Zeile in '
                                       'quest_objectives_locale.'},
    'v.de_objective_differs': {'t': 'deutsches Questziel weicht ab', 'd': 'Unser deutscher Text eines Questziels '
                               '(quest_objectives_locale) unterscheidet sich (nach Normalisierung) von de.wowhead.'},
    'v.de_objective_no_source': {'t': 'deutsches Questziel fehlt, keine Quelle', 'd': 'Uns fehlt der deutsche Text '
                                 'eines Questziels, aber es gibt keine verwendbare Quelle: keine de.wowhead-Seite, '
                                 'oder ihre Zielzeilen lassen sich unseren Zielen nicht sicher zuordnen (siehe Notiz). '
                                 'Nicht umsetzbar; ein Vorschlag aus unserer eigenen DB (gleicher englischer Text) '
                                 'ist nur ein abgeleiteter Hinweis.'},

    # ---------------------------------------------------------------------------------------------- fields
    'f.exists': {'t': 'existiert', 'd': 'Gibt es die ID bei uns als aktiven Forever-Inhalt (Quest: Eintrag in '
                 'quest_template_classic_level, NPC: creature_template)? „fehlt bei uns“: die Quellen kennen sie, '
                 'wir nicht oder nicht aktiv. „weicht ab“: wir haben sie aktiv, die Quellen sagen „nicht in '
                 'Forever“. Der QuestV2-Eintrag des Clients ist nur ein Hinweis, kein Beleg.'},
    'f.starts': {'t': 'Questgeber', 'd': 'Wer die Quest vergibt: n<NPC>, o<Objekt>, i<Gegenstand>. ForeverDB listet, '
                 'was Spieler gesehen haben; eine Teilmenge zählt als passend.'},
    'f.ends': {'t': 'Questabgabe', 'd': 'Wo die Quest abgegeben wird: n<NPC>, o<Objekt>. Eine Teilmenge der '
               'ForeverDB-Liste zählt als passend.'},
    'f.objectives': {'t': 'Ziele', 'd': 'Was getötet, gesammelt oder benutzt werden muss (n/o/i + ID). '
                     'ForeverDB-Ziele (Questie) können unvollständig sein; eine Teilmenge zählt als passend.'},
    'f.objective_counts': {'t': 'Zielanzahl', 'd': 'Wie viele von jedem Ziel nötig sind, nur für die Ziele, die '
                           'beide Seiten kennen.'},
    'f.side': {'t': 'Fraktion', 'd': 'Allianz, Horde oder beide, aus der Rassenmaske. Nur die acht Classic-Rassen und '
               'die Forever-Seitenbits 32/33 zählen.'},
    'f.next': {'t': 'Folgequests', 'd': 'Quests, die nach dieser Quest freigeschaltet werden (Questkette).'},
    'f.prev': {'t': 'Vorquests', 'd': 'Quests, die vorher erledigt sein müssen (Questkette).'},
    'f.reward_items': {'t': 'Belohnungsgegenstände', 'd': 'Feste Belohnungen als Gegenstand:Anzahl, ohne die '
                       'Auswahlbelohnungen.'},
    'f.reward_choice': {'t': 'Auswahlbelohnungen', 'd': 'Gegenstände, von denen der Spieler einen wählt.'},
    'f.xp': {'t': 'Erfahrung', 'd': 'Unsere XP = QuestXP[Stufe] × Multiplikator, gegen ForeverDB/Wowhead; Toleranz 2 % '
             'oder 10 XP. Von Spielern gemessene ForeverDB-Werte mit 3 % Bonus werden zurückgerechnet.'},
    'f.title': {'t': 'Titel', 'd': 'Der englische Questname.'},
    'f.level': {'t': 'Stufe', 'd': 'Quest-Stufe (quest_template_classic_level.QuestLevel) bzw. Stufenbereich eines '
                'NPC (creature_classic_level).'},
    'f.min_level': {'t': 'Mindeststufe', 'd': 'Ab welcher Stufe die Quest angenommen werden kann '
                    '(quest_classic_level.MinLevel).'},
    'f.money': {'t': 'Geld', 'd': 'Geldbelohnung in Kupfer (quest_classic_money, ein negativer Wert sind Kosten); '
                'Toleranz 1 % oder 1 Kupfer. Ohne eigene Zeile: keine Daten.'},
    'f.rep': {'t': 'Ruf', 'd': 'check.py vergleicht keine Rufbelohnungen: es gibt keinen Befund mit diesem Feld. '
              'Rufwerte einer Quest lassen sich hier also weder bestätigen noch als Lücke finden.'},
    'f.classes': {'t': 'Klassen', 'd': 'Klassenbeschränkung der Quest als Classic-Klassenbits; „all“ = keine '
                  'Beschränkung.'},
    'f.zones': {'t': 'Zonen', 'd': 'In welchen Karten (uiMap) der NPC steht. Passend, wenn eine Liste die andere '
                'enthält, weil sich UiMap-Bereiche an Zonengrenzen überlappen.'},
    'f.spawn_coords': {'t': 'Spawn-Koordinaten', 'd': 'Anteil der Wowhead-Sichtungen mit einem unserer Spawns im '
                       'Umkreis von 3 Karten-%. Nur eine Quelle, daher unter der Beleglatte.'},
    'f.ends_quests': {'t': 'nimmt Quests an', 'd': 'Quests, die bei diesem NPC abgegeben werden.'},
    'f.starts_quests': {'t': 'vergibt Quests', 'd': 'Quests, die dieser NPC vergibt.'},
    'f.vendor_items': {'t': 'Händlerwaren', 'd': 'Was der NPC verkauft (Gegenstands-IDs); eine Teilmenge zählt als '
                       'passend.'},
    'f.name': {'t': 'Name', 'd': 'Der englische NPC-Name.'},
    'f.subname': {'t': 'Untertitel', 'd': 'Der Untertitel des NPC, z. B. „Waffenhändler“.'},
    'f.classification': {'t': 'Rang', 'd': 'Normal, Elite, Rar oder Boss.'},
    'f.faction': {'t': 'Fraktion (NPC)', 'd': 'Die Fraktion des NPC (über FactionTemplate des Clients) gegen Wowhead.'},
    'f.chance': {'t': 'Drop-Chance', 'd': 'Loot-Befunde haben das Feld item:<ID>: unsere Chance in % pro Kill '
                 '(creature_loot_template, Gruppen und Referenzen aufgelöst) gegen von Forever-Spielern gemessene '
                 'Raten (ForeverDB, Wowhead). Umsetzbar nur, wenn beide Quellen mindestens 50 Stichproben haben, '
                 'ihre 99-%-Intervalle überlappen und unsere Chance außerhalb liegt.'},
    'f.item': {'t': 'Drop-Chance (item:<ID>)', 'd': 'Loot: unsere Chance in % pro Kill für diesen Gegenstand '
               '(creature_loot_template, Gruppen und Referenzen aufgelöst) gegen von Forever-Spielern gemessene Raten. '
               'Umsetzbar nur, wenn beide Quellen mindestens 50 Stichproben haben, ihre 99-%-Intervalle überlappen '
               'und unsere Chance außerhalb liegt.'},
    'f.de:title': {'t': 'deutscher Titel', 'd': 'quest_template_locale.LogTitle (deDE) gegen de.wowhead.com/forever.'},
    'f.de:description': {'t': 'deutsche Beschreibung', 'd': 'quest_template_locale.QuestDescription (deDE), der '
                         'Questtext, gegen de.wowhead.com/forever.'},
    'f.de:objectives': {'t': 'deutsche Questziele', 'd': 'quest_objectives_locale.Description (deDE) je Questziel '
                        '(Feld de:objectives:<StorageIndex>) gegen die Zielzeilen von de.wowhead.com/forever; nur '
                        'zugeordnet, wenn die Seite genau so viele Zeilen hat wie wir Ziele mit englischem Text.'},
    'f.de:objective': {'t': 'deutsches Ziel', 'd': 'quest_template_locale.LogDescription (deDE), die Zielzeile im '
                       'Questlog, gegen de.wowhead.com/forever.'},
    'f.de:progress': {'t': 'deutscher Fortschrittstext', 'd': 'quest_request_items_locale.CompletionText (deDE), der '
                      'Text beim Abgeben vor dem Erfüllen, gegen de.wowhead.com/forever.'},
    'f.de:completion': {'t': 'deutscher Abschlusstext', 'd': 'quest_offer_reward_locale.RewardText (deDE), der Text '
                        'bei der Belohnung, gegen de.wowhead.com/forever.'},

    # ---------------------------------------------------------------------------------------------- sources
    'src.foreverdb': {'t': 'ForeverDB', 'd': 'ForeverDB.net: Client-Daten pro Build und von Spielern aufgezeichnete '
                      'Forever-Daten (Questraten, NPCs, Händler). Nur Werte mit Forever-Herkunft zählen, nicht die '
                      'als Classic/CMaNGOS markierten.'},
    'src.wowhead': {'t': 'Wowhead Forever', 'd': 'NPC-, Quest-, Objekt- und Item-Seiten mit Drop-Zahlen, Koordinaten '
                    'und deutschen Texten (de.wowhead.com/forever).'},
    'src.client': {'t': 'Client', 'd': 'Die DB2-Dateien des offiziellen Forever-Clients. Wo er etwas aussagt, belegt '
                   'er es allein.'},
    'src.ours': {'t': 'unser Kern', 'd': 'Der Wert aus unserer Welt- bzw. Hotfixes-DB.'},
    'src.questiedb': {'t': 'QuestieDB', 'd': 'Spieler-Traces und eine aus Wowhead generierte Basis. Nur zum '
                      'Nachschlagen: geht nie in Verdict oder „umsetzbar“ ein und wird nie in SQL kopiert.'},
    'src.warcraftdb': {'t': 'WarcraftDB', 'd': 'Quest-, NPC- und Objekt-Datensätze ohne angegebene Lizenz. Nur zum '
                       'Nachschlagen und Vergleichen, nie in SQL kopiert.'},
}
